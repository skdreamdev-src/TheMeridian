#include "Game/MeridianAutoplaySubsystem.h"
#include "Ability/MeridianAbilityComponent.h"
#include "Audio/MeridianAudioSubsystem.h"
#include "Dive/MeridianDiveActors.h"
#include "Train/MeridianTrainTypes.h"
#include "Ecology/MeridianEcologyTypes.h"
#include "Ecology/MeridianWildlifeActors.h"
#include "House/MeridianHouseActors.h"
#include "Stealth/MeridianNetworkActors.h"
#include "Stealth/MeridianSecurityDetector.h"
#include "Stealth/MeridianStealthSubsystem.h"
#include "World/MeridianWorldStateSubsystem.h"
#include "Core/MeridianGameplayTags.h"
#include "Core/MeridianProfileAccess.h"
#include "Dom/JsonObject.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Game/MeridianCharacter.h"
#include "Game/MeridianDialogueSubsystem.h"
#include "Game/MeridianFeedbackSubsystem.h"
#include "Game/MeridianFrontEndSubsystem.h"
#include "Kismet/GameplayStatics.h"
#include "UI/MeridianMenuSubsystem.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformTime.h"
#include "Interaction/MeridianInteractionComponent.h"
#include "Meridian.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Quest/MeridianQuestSubsystem.h"
#include "Save/MeridianSaveCodec.h"
#include "Save/MeridianSaveSubsystem.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"
#include "World/MeridianTravelSubsystem.h"

namespace
{
	constexpr double AutoplayRunTimeout = 420.0;
	constexpr double AutoplaySettleSeconds = 0.35; // let the camera follow a teleport before interacting
}

bool UMeridianAutoplaySubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
#if UE_BUILD_SHIPPING
	return false;
#else
	return FParse::Param(FCommandLine::Get(), TEXT("MeridianAutoplay"));
#endif
}

void UMeridianAutoplaySubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	BuildSteps();
	RunStart = FPlatformTime::Seconds();
	StepStart = RunStart;
	TickHandle = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateUObject(this, &UMeridianAutoplaySubsystem::Tick));
	UE_LOG(LogMeridian, Display, TEXT("Autoplay: %d steps queued."), Steps.Num());
}

void UMeridianAutoplaySubsystem::Deinitialize()
{
	FTSTicker::GetCoreTicker().RemoveTicker(TickHandle);
	Super::Deinitialize();
}

// ---------------------------------------------------------------------------------------------
// Helpers

UWorld* UMeridianAutoplaySubsystem::GetGameWorld() const
{
	return GetGameInstance() ? GetGameInstance()->GetWorld() : nullptr;
}

AMeridianCharacter* UMeridianAutoplaySubsystem::GetPlayer() const
{
	const UWorld* World = GetGameWorld();
	const APlayerController* Controller = World ? World->GetFirstPlayerController() : nullptr;
	return Controller ? Cast<AMeridianCharacter>(Controller->GetPawn()) : nullptr;
}

AActor* UMeridianAutoplaySubsystem::FindTagged(const TCHAR* Tag) const
{
	if (UWorld* World = GetGameWorld())
	{
		for (TActorIterator<AActor> It(World); It; ++It)
		{
			if (It->ActorHasTag(FName(Tag)))
			{
				return *It;
			}
		}
	}
	return nullptr;
}

bool UMeridianAutoplaySubsystem::IsMapLoaded(const TCHAR* ShortMapName) const
{
	const UWorld* World = GetGameWorld();
	return World && FPackageName::GetShortName(UWorld::RemovePIEPrefix(World->GetOutermost()->GetName())) == ShortMapName;
}

bool UMeridianAutoplaySubsystem::StandFacing(const TCHAR* Tag, FString& Note)
{
	AMeridianCharacter* Player = GetPlayer();
	AActor* Target = FindTagged(Tag);
	if (!Player || !Target)
	{
		Note = FString::Printf(TEXT("missing %s"), Player ? Tag : TEXT("player"));
		return false;
	}
	UWorld* World = GetGameWorld();
	const FVector TargetLocation = Target->GetActorLocation();
	FVector Preferred = (TargetLocation - Player->GetActorLocation()).GetSafeNormal2D();
	if (Preferred.IsNearlyZero())
	{
		Preferred = FVector::ForwardVector;
	}
	FCollisionQueryParams Params(SCENE_QUERY_STAT(MeridianAutoplayStand), false, Player);
	Params.AddIgnoredActor(Target);

	// Try the approach direction first, then alternate around the target, until there is room to stand and a
	// clear line of sight (a stand point inside a wall or rock would leave nothing in focus).
	FVector Stand = TargetLocation - Preferred * 170.0f;
	for (int32 Attempt = 0; Attempt < 8; ++Attempt)
	{
		const float Angle = (Attempt % 2 == 0 ? 1.0f : -1.0f) * ((Attempt + 1) / 2) * 45.0f;
		const FVector Direction = Preferred.RotateAngleAxis(Angle, FVector::UpVector);
		FVector Candidate = TargetLocation - Direction * 170.0f;
		FHitResult Floor;
		if (World->LineTraceSingleByChannel(Floor, Candidate + FVector(0, 0, 400), Candidate - FVector(0, 0, 2000), ECC_Visibility, Params))
		{
			Candidate.Z = Floor.ImpactPoint.Z + 100.0f;
		}
		const bool bRoom = !World->OverlapBlockingTestByChannel(Candidate, FQuat::Identity, ECC_Pawn, FCollisionShape::MakeCapsule(40.0f, 90.0f), Params);
		FHitResult Sight;
		const bool bClear = !World->LineTraceSingleByChannel(Sight, Candidate + FVector(0, 0, 60), TargetLocation, ECC_Visibility, Params);
		if (bRoom && bClear)
		{
			Stand = Candidate;
			break;
		}
		if (Attempt == 0)
		{
			Stand = Candidate; // fallback if nothing better is found
		}
	}
	Player->GetCharacterMovement()->StopMovementImmediately();
	Player->SetActorLocation(Stand, false, nullptr, ETeleportType::TeleportPhysics);
	if (APlayerController* Controller = Cast<APlayerController>(Player->GetController()))
	{
		Controller->SetControlRotation((TargetLocation - (Stand + FVector(0, 0, 60))).Rotation());
	}
	return true;
}

bool UMeridianAutoplaySubsystem::TeleportInto(const TCHAR* Tag, FString& Note)
{
	AMeridianCharacter* Player = GetPlayer();
	AActor* Volume = FindTagged(Tag);
	if (!Player || !Volume)
	{
		Note = FString::Printf(TEXT("missing %s"), Player ? Tag : TEXT("player"));
		return false;
	}
	Player->GetCharacterMovement()->StopMovementImmediately();
	Player->SetActorLocation(Volume->GetActorLocation(), false, nullptr, ETeleportType::TeleportPhysics);
	return true;
}

bool UMeridianAutoplaySubsystem::ObjectiveDone(const TCHAR* QuestId, const TCHAR* ObjectiveId) const
{
	const EMeridianObjectiveState State = GetGameInstance()->GetSubsystem<UMeridianQuestSubsystem>()->GetObjectiveState(QuestId, ObjectiveId);
	return State == EMeridianObjectiveState::Completed || QuestDone(QuestId);
}

bool UMeridianAutoplaySubsystem::QuestDone(const TCHAR* QuestId) const
{
	return GetGameInstance()->GetSubsystem<UMeridianQuestSubsystem>()->GetQuestState(QuestId) == EMeridianQuestState::Completed;
}

bool UMeridianAutoplaySubsystem::SawMessage(const TCHAR* Fragment) const
{
	return GetGameInstance()->GetSubsystem<UMeridianFeedbackSubsystem>()->GetHistory().ContainsByPredicate(
		[Fragment](const FString& Message) { return Message.Contains(Fragment); });
}

// ---------------------------------------------------------------------------------------------
// The playthrough

void UMeridianAutoplaySubsystem::BuildSteps()
{
	using EStatus = EStepStatus;

	// Stand at Tag, then (after the camera settles) run Do, then wait for Check.
	auto Act = [this](const FString& Name, const TCHAR* Tag, TFunction<void(FString&)> Do, TFunction<bool()> Check, float Timeout = 15.0f)
	{
		TSharedRef<int32> Phase = MakeShared<int32>(0);
		FStep Step;
		Step.Name = Name;
		Step.TimeoutSeconds = Timeout;
		Step.Run = [this, Phase, Tag, Do, Check](double Elapsed, FString& Note) -> EStatus
		{
			if (*Phase == 0)
			{
				if (Tag && !StandFacing(Tag, Note))
				{
					return EStatus::Running; // the map may still be streaming in; retry until timeout
				}
				*Phase = 1;
				return EStatus::Running;
			}
			if (*Phase == 1)
			{
				if (Elapsed < AutoplaySettleSeconds)
				{
					return EStatus::Running;
				}
				Do(Note);
				*Phase = 2;
			}
			return Check() ? EStatus::Passed : EStatus::Running;
		};
		return Step;
	};

	auto Interact = [this](FString& Note)
	{
		if (AMeridianCharacter* Player = GetPlayer())
		{
			Player->Interaction->UpdateFocus();
			const AActor* Focus = Player->Interaction->GetFocusedActor();
			const FMeridianResult Result = Player->InteractOrAdvance();
			Note = FString::Printf(TEXT("focus=%s result=%s"), Focus ? *Focus->GetName() : TEXT("none"), *Result.ToString());
		}
	};

	auto UseAbility = [this](FString& Note)
	{
		if (AMeridianCharacter* Player = GetPlayer())
		{
			Note = Player->UseWorldAbility().ToString();
		}
	};

	auto Enter = [this](const FString& Name, const TCHAR* VolumeTag, TFunction<bool()> Check)
	{
		TSharedRef<bool> bMoved = MakeShared<bool>(false);
		FStep Step;
		Step.Name = Name;
		Step.Run = [this, bMoved, VolumeTag, Check](double, FString& Note) -> EStatus
		{
			if (!*bMoved)
			{
				*bMoved = TeleportInto(VolumeTag, Note);
				return EStatus::Running;
			}
			return Check() ? EStatus::Passed : EStatus::Running;
		};
		return Step;
	};

	auto ArriveIn = [this](const FString& Name, const TCHAR* MapName, FGameplayTag WorldId)
	{
		FStep Step;
		Step.Name = Name;
		Step.TimeoutSeconds = 90.0f;
		Step.Run = [this, MapName, WorldId](double, FString& Note) -> EStatus
		{
			const FMeridianSaveData* Profile = MeridianProfile::GetActive(GetGameInstance()->GetSubsystem<UMeridianSaveSubsystem>());
			const bool bTravelling = GetGameInstance()->GetSubsystem<UMeridianTravelSubsystem>()->IsTravelInProgress();
			Note = FString::Printf(TEXT("map=%s travelling=%d"), GetGameWorld() ? *GetGameWorld()->GetMapName() : TEXT("?"), bTravelling ? 1 : 0);
			return IsMapLoaded(MapName) && !bTravelling && GetPlayer() && Profile && Profile->Player.CurrentWorldId == WorldId
				? EStatus::Passed : EStatus::Running;
		};
		return Step;
	};

	auto Dialogue = [this]() { return GetGameInstance()->GetSubsystem<UMeridianDialogueSubsystem>(); };
	auto Profile = [this]() { return MeridianProfile::GetActive(GetGameInstance()->GetSubsystem<UMeridianSaveSubsystem>()); };
	auto Audio = [this]() { return GetGameInstance()->GetSubsystem<UMeridianAudioSubsystem>(); };
	// Waits until an ability's cooldown has really ended (game time, which can lag real time on a busy machine).
	auto WaitForCooldown = [this](const FString& Name, FGameplayTag AbilityId)
	{
		FStep Step;
		Step.Name = Name;
		Step.Run = [this, AbilityId](double, FString& Note) -> EStepStatus
		{
			const float Remaining = GetPlayer() ? GetPlayer()->Abilities->GetCooldownRemaining(AbilityId) : 1.0f;
			Note = FString::Printf(TEXT("%.2f s left"), Remaining);
			return Remaining <= 0.0f ? EStepStatus::Passed : EStepStatus::Running;
		};
		return Step;
	};
	auto FindLayer = [Audio](const TCHAR* LayerId, FMeridianAudioLayerStatus& Out)
	{
		for (const FMeridianAudioLayerStatus& Layer : Audio()->GetLayerStatus())
		{
			if (Layer.LayerId == FName(LayerId))
			{
				Out = Layer;
				return true;
			}
		}
		return false;
	};
	// A layer is "playing" when it is in the mix and, if the engine has an audio device, its component is playing.
	auto LayerPlaying = [Audio, FindLayer](const TCHAR* LayerId)
	{
		FMeridianAudioLayerStatus Layer;
		return FindLayer(LayerId, Layer) && Layer.Gain > 0.0f && (!Audio()->HasAudioDevice() || (Layer.bHasAudioComponent && Layer.bComponentPlaying));
	};
	auto PlayedCue = [Audio](const TCHAR* SoundName) { return Audio()->GetOneShotHistory().Contains(FName(SoundName)); };
	TSharedRef<int32> ThemeSerial = MakeShared<int32>(0);
	auto FrontEnd = [this]() { return GetGameInstance()->GetSubsystem<UMeridianFrontEndSubsystem>(); };
	auto Menu = [this]() { return GetGameInstance()->GetSubsystem<UMeridianMenuSubsystem>(); };
	auto Paused = [this]() { return GetGameWorld() && UGameplayStatics::IsGamePaused(GetGameWorld()); };

	// --- Main menu ---
	{
		FStep Step;
		Step.Name = TEXT("Main menu at launch; Continue offered for the existing save");
		Step.TimeoutSeconds = 60.0f;
		Step.Run = [this, FrontEnd, Menu](double, FString& Note) -> EStatus
		{
			if (!IsMapLoaded(TEXT("L_MainMenu")) || Menu()->GetScreen() != EMeridianMenuScreen::Main)
			{
				return EStatus::Running;
			}
			if (!FrontEnd()->HasSaveFiles())
			{
				FrontEnd()->PrepareNewGame(true); // first run on this machine: make the save the menu should offer
			}
			FText Summary;
			const bool bContinue = FrontEnd()->GetContinueInfo(Summary);
			Note = FString::Printf(TEXT("continue=%d '%s' widget=%d"), bContinue ? 1 : 0, *Summary.ToString(), Menu()->IsWidgetOnScreen() ? 1 : 0);
			return bContinue ? EStatus::Passed : EStatus::Failed;
		};
		Steps.Add(Step);
	}
	{
		FStep Step;
		Step.Name = TEXT("New Game asks before replacing the save, then starts");
		Step.Run = [Menu](double, FString& Note) -> EStatus
		{
			Menu()->ChooseNewGame(false);
			if (Menu()->GetScreen() != EMeridianMenuScreen::ConfirmNewGame)
			{
				Note = TEXT("no confirmation screen");
				return EStatus::Failed;
			}
			Menu()->ChooseNewGame(true);
			return EStatus::Passed;
		};
		Steps.Add(Step);
	}

	// --- The Meridian (prologue) ---
	Steps.Add(ArriveIn(TEXT("Hub loaded, player spawned at the arrival point"), TEXT("L_Meridian_Hub"), MeridianTags::World_W00_Meridian));
	{
		FStep Step;
		Step.Name = TEXT("Prologue quest started on arrival");
		Step.Run = [this](double, FString&) { return GetGameInstance()->GetSubsystem<UMeridianQuestSubsystem>()->GetQuestState(TEXT("Quest.W00.StationBetween")) == EMeridianQuestState::Active ? EStatus::Passed : EStatus::Running; };
		Steps.Add(Step);
	}
	{
		FStep Step;
		Step.Name = TEXT("Hub audio state plays: concourse bed + Meridian theme");
		Step.Run = [Audio, FindLayer, LayerPlaying, ThemeSerial](double, FString& Note) -> EStatus
		{
			FMeridianAudioLayerStatus Theme;
			Note = FString::Printf(TEXT("state=%s device=%d layers=%d"), *Audio()->GetCurrentStateId().ToString(), Audio()->HasAudioDevice() ? 1 : 0,
				Audio()->GetLayerStatus().Num());
			if (Audio()->GetCurrentStateId() != FName(TEXT("Audio.W00.Concourse")) || !LayerPlaying(TEXT("Bed")) || !LayerPlaying(TEXT("Theme"))
				|| !FindLayer(TEXT("Theme"), Theme))
			{
				return EStatus::Running;
			}
			*ThemeSerial = Theme.PlaybackSerial;
			return EStatus::Passed;
		};
		Steps.Add(Step);
	}
	{
		TSharedRef<int32> Phase = MakeShared<int32>(0);
		FStep Step;
		Step.Name = TEXT("Music slider at 50% halves the theme; restored afterwards");
		Step.Run = [Profile, FindLayer, Phase](double, FString& Note) -> EStatus
		{
			FMeridianAudioSettings& Settings = Profile()->Settings.Audio;
			if (*Phase == 0)
			{
				Settings.MusicVolume = 0.5f;
				*Phase = 1;
				return EStatus::Running; // applied on the next audio update
			}
			FMeridianAudioLayerStatus Theme;
			if (!FindLayer(TEXT("Theme"), Theme))
			{
				return EStatus::Running;
			}
			const float Expected = Theme.Gain * 0.5f * Settings.MasterVolume;
			Note = FString::Printf(TEXT("gain=%.3f applied=%.3f expected=%.3f"), Theme.Gain, Theme.AppliedVolume, Expected);
			if (FMath::Abs(Theme.AppliedVolume - Expected) > 0.01f)
			{
				return EStatus::Running;
			}
			Settings.MusicVolume = FMeridianAudioSettings().MusicVolume;
			return EStatus::Passed;
		};
		Steps.Add(Step);
	}
	Steps.Add(Enter(TEXT("Walk into the concourse"), TEXT("Hub_ConcourseCentre"), [this]() { return ObjectiveDone(TEXT("Quest.W00.StationBetween"), TEXT("ReachConcourse")); }));
	Steps.Add(Act(TEXT("Talk to the Station Keeper"), TEXT("StationKeeper"), Interact,
		[this, Dialogue]() { return ObjectiveDone(TEXT("Quest.W00.StationBetween"), TEXT("MeetStationKeeper")) && Dialogue()->IsRunning(); }));
	{
		FStep Step;
		Step.Name = TEXT("Dialogue: continue, ask about the gates (archive topic hidden), finish");
		Step.Run = [this, Dialogue, Profile](double, FString& Note) -> EStatus
		{
			UMeridianDialogueSubsystem* Talk = Dialogue();
			if (Talk->IsRunning() && Talk->GetAvailableChoices().Num() == 0)
			{
				Talk->Advance();
				return EStatus::Running;
			}
			if (Talk->IsRunning())
			{
				const TArray<FName> Choices = Talk->GetAvailableChoices();
				if (Choices.Contains(FName(TEXT("AskArchive"))))
				{
					Note = TEXT("archive topic offered too early");
					return EStatus::Failed;
				}
				Talk->Choose(TEXT("AskGates"));
				return EStatus::Running;
			}
			const FName* Topic = Profile()->Narrative.ChoiceFlags.Find(TEXT("Choice.W00.KeeperFirstTopic"));
			return Topic && *Topic == FName(TEXT("Gates")) ? EStatus::Passed : EStatus::Failed;
		};
		Steps.Add(Step);
	}
	Steps.Add(Act(TEXT("Dark Echoes gate refuses before the power is restored"), TEXT("EchoesGate"), Interact,
		[this]() { return SawMessage(TEXT("The gate is dark")) && !GetGameInstance()->GetSubsystem<UMeridianTravelSubsystem>()->IsTravelInProgress(); }));
	Steps.Add(Act(TEXT("Inspect the gate control panel"), TEXT("GatePanel"), Interact,
		[this]() { return ObjectiveDone(TEXT("Quest.W00.StationBetween"), TEXT("InspectBrokenGate")); }));
	Steps.Add(Act(TEXT("Restore the power coupling"), TEXT("PowerCoupling"), Interact,
		[this]() { return ObjectiveDone(TEXT("Quest.W00.StationBetween"), TEXT("RestorePowerPath")); }));
	{
		FStep Step;
		Step.Name = TEXT("Interface cues played: interact, refusal, objective");
		Step.Run = [PlayedCue](double, FString& Note) -> EStatus
		{
			Note = FString::Printf(TEXT("interact=%d refuse=%d positive=%d"), PlayedCue(TEXT("SW_UI_Interact")) ? 1 : 0,
				PlayedCue(TEXT("SW_UI_Refuse")) ? 1 : 0, PlayedCue(TEXT("SW_UI_Positive")) ? 1 : 0);
			return PlayedCue(TEXT("SW_UI_Interact")) && PlayedCue(TEXT("SW_UI_Refuse")) && PlayedCue(TEXT("SW_UI_Positive")) ? EStatus::Passed : EStatus::Failed;
		};
		Steps.Add(Step);
	}
	Steps.Add(Act(TEXT("Last Signal gate explains why it is locked"), TEXT("LastSignalGate"), Interact,
		[this]() { return SawMessage(TEXT("signal is too weak")) && !GetGameInstance()->GetSubsystem<UMeridianTravelSubsystem>()->IsTravelInProgress(); }));
	Steps.Add(Act(TEXT("Activate the Echoes gate"), TEXT("EchoesGate"), Interact,
		[this]() { return QuestDone(TEXT("Quest.W00.StationBetween")); }));

	// --- Echoes of the Forgotten ---
	Steps.Add(ArriveIn(TEXT("Portal travel: Echoes loaded, arrival completed"), TEXT("L_W01_Echoes"), MeridianTags::World_W01_Echoes));
	auto ThemeContinues = [Audio, FindLayer, LayerPlaying, PlayedCue, ThemeSerial](const TCHAR* StateId, const TCHAR* BedLayer)
	{
		return [Audio, FindLayer, LayerPlaying, PlayedCue, ThemeSerial, StateId, BedLayer](double, FString& Note) -> EStepStatus
		{
			FMeridianAudioLayerStatus Theme;
			const bool bTheme = FindLayer(TEXT("Theme"), Theme);
			Note = FString::Printf(TEXT("state=%s theme serial %d (hub %d) gate cue=%d"), *Audio()->GetCurrentStateId().ToString(),
				bTheme ? Theme.PlaybackSerial : -1, *ThemeSerial, PlayedCue(TEXT("SW_Gate_Travel")) ? 1 : 0);
			if (bTheme && Theme.PlaybackSerial != *ThemeSerial)
			{
				Note += TEXT(" - the theme restarted");
				return EStepStatus::Failed;
			}
			return Audio()->GetCurrentStateId() == FName(StateId) && LayerPlaying(BedLayer) && LayerPlaying(TEXT("Theme")) && PlayedCue(TEXT("SW_Gate_Travel"))
				? EStepStatus::Passed : EStepStatus::Running;
		};
	};
	{
		FStep Step;
		Step.Name = TEXT("Echoes audio: canopy bed fades in, the theme carries on without restarting");
		Step.Run = ThemeContinues(TEXT("Audio.W01.CanopyApproach"), TEXT("Canopy"));
		Steps.Add(Step);
	}
	{
		FStep Step;
		Step.Name = TEXT("Hub bed has faded out completely");
		Step.TimeoutSeconds = 12.0f;
		Step.Run = [FindLayer](double, FString&) -> EStatus
		{
			FMeridianAudioLayerStatus Bed;
			return FindLayer(TEXT("Bed"), Bed) ? EStatus::Running : EStatus::Passed;
		};
		Steps.Add(Step);
	}
	Steps.Add(Enter(TEXT("Reach the outer terrace"), TEXT("ReachOuterTerrace"), [this]() { return ObjectiveDone(TEXT("Quest.W01.RootsThroughStone"), TEXT("ReachOuterTerrace")); }));
	Steps.Add(Act(TEXT("Survey camp before 1.1 is done: 'not yet'"), TEXT("SurveyCamp"), Interact,
		[this]() { return SawMessage(TEXT("Not yet")) && !ObjectiveDone(TEXT("Quest.W01.MissingSurveyNotes"), TEXT("FindSurveyCamp")); }));
	Steps.Add(Act(TEXT("Find the outer entrance (Memory Vision unlocked)"), TEXT("OuterEntrance"), Interact,
		[this, Profile]() { return QuestDone(TEXT("Quest.W01.RootsThroughStone")) && Profile()->Player.UnlockedAbilities.HasTagExact(MeridianTags::Ability_MemoryVision); }));
	Steps.Add(Act(TEXT("Find the survey camp (side quest starts)"), TEXT("SurveyCamp"), Interact,
		[this]() { return ObjectiveDone(TEXT("Quest.W01.MissingSurveyNotes"), TEXT("FindSurveyCamp")); }));
	Steps.Add(Act(TEXT("Take the survey notes (side quest complete)"), TEXT("SurveyNotes"), Interact,
		[this, Profile]() { return QuestDone(TEXT("Quest.W01.MissingSurveyNotes")) && MeridianInventory::GetQuantity(Profile()->Player.Inventory.Carried, TEXT("Item.SurveyNotes.W01")) == 1; }));
	{
		TSharedRef<FString> Outcome = MakeShared<FString>();
		Steps.Add(Act(TEXT("Memory Vision at a plain wall: feedback, no charge spent"), TEXT("ArchiveSeal"),
			[this, Outcome](FString& Note) { if (AMeridianCharacter* Player = GetPlayer()) { *Outcome = Player->UseWorldAbility().ToString(); Note = *Outcome; } },
			[this, Outcome]() { return Outcome->Contains(TEXT("AbilityInvalidTarget")) && GetPlayer()->Abilities->GetCharges(MeridianTags::Ability_MemoryVision) == 2; }));
	}
	Steps.Add(Act(TEXT("Memory Vision at the sealing anchor (activation cue; the wall attempt played the fail cue)"), TEXT("MemoryAnchor_Sealing"), UseAbility,
		[this, PlayedCue]() { return ObjectiveDone(TEXT("Quest.W01.FloodedArchive"), TEXT("ObserveSealingMemory"))
			&& PlayedCue(TEXT("SW_MemoryVision_Activate")) && PlayedCue(TEXT("SW_Ability_Fail")); }));
	{
		FStep EndEarly;
		EndEarly.Name = TEXT("Press the ability again: the active vision ends early");
		EndEarly.Run = [this](double, FString& Note) -> EStatus
		{
			AMeridianCharacter* Player = GetPlayer();
			if (!Player->Abilities->IsAbilityActive(MeridianTags::Ability_MemoryVision))
			{
				Note = TEXT("vision was not active");
				return EStatus::Failed;
			}
			Note = Player->UseWorldAbility().ToString();
			return !Player->Abilities->IsAbilityActive(MeridianTags::Ability_MemoryVision) ? EStatus::Passed : EStatus::Failed;
		};
		Steps.Add(EndEarly);
		Steps.Add(WaitForCooldown(TEXT("Wait out the Memory Vision cooldown"), MeridianTags::Ability_MemoryVision));
	}
	Steps.Add(Act(TEXT("Memory Vision at the water-level anchor (last charge)"), TEXT("MemoryAnchor_WaterLevel"), UseAbility,
		[this]() { return ObjectiveDone(TEXT("Quest.W01.FloodedArchive"), TEXT("ObserveWaterLevelMemory")) && GetPlayer()->Abilities->GetCharges(MeridianTags::Ability_MemoryVision) == 0; }));
	Steps.Add(Act(TEXT("Open the archive seal (1.2 complete)"), TEXT("ArchiveSeal"), Interact,
		[this, Profile]() { return QuestDone(TEXT("Quest.W01.FloodedArchive")) && Profile()->Journal.EvidenceIds.Contains(FName(TEXT("Evidence.W01.ArchiveSequence"))); }));
	{
		TSharedRef<bool> bDropped = MakeShared<bool>(false);
		FStep Fall;
		Fall.Name = TEXT("Fall into the root-gallery pit and recover to safe ground");
		Fall.Run = [this, bDropped](double, FString& Note) -> EStatus
		{
			AMeridianCharacter* Player = GetPlayer();
			if (!*bDropped)
			{
				Player->SetActorLocation(FVector(6100.0f, -450.0f, 450.0f), false, nullptr, ETeleportType::TeleportPhysics);
				*bDropped = true;
				return EStatus::Running;
			}
			Note = FString::Printf(TEXT("z=%.0f"), Player->GetActorLocation().Z);
			return SawMessage(TEXT("recover your footing")) && Player->GetActorLocation().Z > 200.0f ? EStatus::Passed : EStatus::Running;
		};
		Steps.Add(Fall);
	}
	Steps.Add(Enter(TEXT("Cross the root galleries"), TEXT("CrossRootGalleries"), [this]() { return ObjectiveDone(TEXT("Quest.W01.ObservatoryBelow"), TEXT("CrossRootGalleries")); }));
	Steps.Add(Act(TEXT("Align the celestial instrument"), TEXT("CelestialInstrument"), Interact,
		[this]() { return ObjectiveDone(TEXT("Quest.W01.ObservatoryBelow"), TEXT("AlignInstrument")); }));
	Steps.Add(Act(TEXT("Recover the Anchor fragment (1.3 complete, charges restored)"), TEXT("AnchorFragment"), Interact,
		[this, Profile]() { return QuestDone(TEXT("Quest.W01.ObservatoryBelow")) && MeridianInventory::GetQuantity(Profile()->Player.Inventory.Carried, TEXT("Item.AnchorFragment.W01")) == 1
			&& GetPlayer()->Abilities->GetCharges(MeridianTags::Ability_MemoryVision) == 2; }));
	Steps.Add(Act(TEXT("Step through the return gate"), TEXT("ReturnGate"), Interact,
		[this]() { return ObjectiveDone(TEXT("Quest.W01.ReturnToMeridian"), TEXT("ReturnThroughGate")); }));

	// --- Back in The Meridian ---
	Steps.Add(ArriveIn(TEXT("Portal travel: back in the hub"), TEXT("L_Meridian_Hub"), MeridianTags::World_W00_Meridian));
	{
		FStep Step;
		Step.Name = TEXT("Hub audio returns; the theme still has not restarted");
		Step.Run = ThemeContinues(TEXT("Audio.W00.Concourse"), TEXT("Bed"));
		Steps.Add(Step);
	}
	Steps.Add(Act(TEXT("Archive wing still sealed before the Anchor is installed"), TEXT("ArchiveWingDoor"), Interact,
		[this]() { return SawMessage(TEXT("archive wing is sealed")); }));
	Steps.Add(Act(TEXT("Install the Anchor fragment (chapter 1 complete)"), TEXT("AnchorCradle"), Interact,
		[this, Profile]() { return QuestDone(TEXT("Quest.W01.ReturnToMeridian")) && Profile()->Hub.UnlockedRoomIds.Contains(FName(TEXT("Hub.ArchiveWing")))
			&& Profile()->WorldProgress.UnlockedWorldIds.HasTagExact(MeridianTags::World_W02_LastSignal); }));
	Steps.Add(Act(TEXT("Archive wing opens"), TEXT("ArchiveWingDoor"), Interact, [this]() { return SawMessage(TEXT("archive wing opens")); }));
	Steps.Add(Act(TEXT("Station Keeper now discusses the archive"), TEXT("StationKeeper"), Interact, [this, Dialogue]() { return Dialogue()->IsRunning(); }));
	{
		FStep Step;
		Step.Name = TEXT("Dialogue: the archive topic is offered and records evidence");
		Step.Run = [this, Dialogue, Profile](double, FString&) -> EStatus
		{
			UMeridianDialogueSubsystem* Talk = Dialogue();
			if (Talk->IsRunning() && Talk->GetAvailableChoices().Num() == 0)
			{
				Talk->Advance();
				return EStatus::Running;
			}
			if (Talk->IsRunning())
			{
				return Talk->Choose(TEXT("AskArchive")).IsOk() ? EStatus::Running : EStatus::Failed;
			}
			return Profile()->Journal.EvidenceIds.Contains(FName(TEXT("Evidence.W00.KeeperArchiveAccount"))) ? EStatus::Passed : EStatus::Failed;
		};
		Steps.Add(Step);
	}
	// --- Chapter 2: Last Signal ---
	auto Detector = [this](const TCHAR* Tag) { return Cast<AMeridianSecurityDetector>(FindTagged(Tag)); };
	auto Door = [this](const TCHAR* Tag) { return Cast<AMeridianDoor>(FindTagged(Tag)); };
	auto Hazard = [this](const TCHAR* Tag) { return Cast<AMeridianHazardVolume>(FindTagged(Tag)); };
	auto PlayerNear = [this](const FVector& Location, float Radius)
	{
		return GetPlayer() && FVector::Dist2D(GetPlayer()->GetActorLocation(), Location) < Radius;
	};
	// Interact and keep the result text for the check.
	auto InteractInto = [this](TSharedRef<FString> Out)
	{
		return [this, Out](FString& Note)
		{
			if (AMeridianCharacter* Player = GetPlayer())
			{
				Player->Interaction->UpdateFocus();
				*Out = Player->InteractOrAdvance().ToString();
				Note = *Out;
			}
		};
	};
	auto AbilityInto = [this](TSharedRef<FString> Out)
	{
		return [this, Out](FString& Note)
		{
			if (AMeridianCharacter* Player = GetPlayer())
			{
				*Out = Player->UseWorldAbility().ToString();
				Note = *Out;
			}
		};
	};
	auto WaitStep = [](const FString& Name, double Seconds)
	{
		FStep Step;
		Step.Name = Name;
		Step.Run = [Seconds](double Elapsed, FString&) { return Elapsed > Seconds ? EStatus::Passed : EStatus::Running; };
		return Step;
	};

	Steps.Add(Act(TEXT("Activate the Last Signal gate (2.1 starts)"), TEXT("LastSignalGate"), Interact,
		[this]() { return GetGameInstance()->GetSubsystem<UMeridianQuestSubsystem>()->GetQuestState(TEXT("Quest.W02.DistrictWithoutName")) == EMeridianQuestState::Active; }));
	Steps.Add(ArriveIn(TEXT("Portal travel: Last Signal loaded, arrival completed"), TEXT("L_W02_LastSignal"), MeridianTags::World_W02_LastSignal));
	{
		FStep Step;
		Step.Name = TEXT("Last Signal audio: rain fades in, the theme carries on without restarting");
		Step.Run = ThemeContinues(TEXT("Audio.W02.TransitUnderpass"), TEXT("Rain"));
		Steps.Add(Step);
	}
	Steps.Add(Act(TEXT("Read the patrol notice (optional objective)"), TEXT("PatrolNotice"), Interact,
		[this]() { return ObjectiveDone(TEXT("Quest.W02.DistrictWithoutName"), TEXT("ReadPatrolNotice")); }));
	Steps.Add(Enter(TEXT("Reach the market canyon"), TEXT("ReachMarketCanyon"),
		[this]() { return ObjectiveDone(TEXT("Quest.W02.DistrictWithoutName"), TEXT("ReachMarketCanyon")); }));
	{
		TSharedRef<FString> Result = MakeShared<FString>();
		Steps.Add(Act(TEXT("Survivor beacon before 2.1 is done: 'not yet'"), TEXT("SurvivorBeacon"), InteractInto(Result),
			[this, Result]() { return Result->Contains(TEXT("QuestPrerequisitesNotMet")) && !ObjectiveDone(TEXT("Quest.W02.SurvivorSignal"), TEXT("FindSurvivorBeacon")); }));
	}
	Steps.Add(Act(TEXT("Trace the repeating signal (2.1 complete, Signal Hijack unlocked)"), TEXT("SignalReceiver"), Interact,
		[this, Profile]() { return QuestDone(TEXT("Quest.W02.DistrictWithoutName")) && Profile()->Player.UnlockedAbilities.HasTagExact(MeridianTags::Ability_SignalHijack)
			&& GetGameInstance()->GetSubsystem<UMeridianQuestSubsystem>()->GetQuestState(TEXT("Quest.W02.BlindTheWatchers")) == EMeridianQuestState::Active; }));
	Steps.Add(Act(TEXT("Find the survivor beacon (side quest starts)"), TEXT("SurvivorBeacon"), Interact,
		[this]() { return ObjectiveDone(TEXT("Quest.W02.SurvivorSignal"), TEXT("FindSurvivorBeacon")); }));
	Steps.Add(Act(TEXT("Answer from the rooftop antenna (side quest complete)"), TEXT("RooftopAntenna"), Interact,
		[this, Profile]() { return QuestDone(TEXT("Quest.W02.SurvivorSignal")) && Profile()->Journal.EvidenceIds.Contains(FName(TEXT("Evidence.W02.SurvivorLog"))); }));
	{
		TSharedRef<int32> Phase = MakeShared<int32>(0);
		TSharedRef<bool> bAlertMix = MakeShared<bool>(false);
		FStep Step;
		Step.Name = TEXT("Walk into the checkpoint camera's view: readable warning, then detected, alert music, returned to safe ground");
		Step.TimeoutSeconds = 15.0f;
		Step.Run = [this, Phase, bAlertMix, Detector, PlayerNear, Audio](double, FString& Note) -> EStatus
		{
			AMeridianSecurityDetector* Camera = Detector(TEXT("CheckpointCamera"));
			AMeridianCharacter* Player = GetPlayer();
			if (!Camera || !Player)
			{
				return EStatus::Running;
			}
			if (*Phase == 0)
			{
				Player->GetCharacterMovement()->StopMovementImmediately();
				Player->SetActorLocation(FVector(3700, 200, 110), false, nullptr, ETeleportType::TeleportPhysics);
				*Phase = 1;
				return EStatus::Running;
			}
			*bAlertMix |= Audio()->GetCurrentStateId() == FName(TEXT("Audio.W02.Alert"));
			Note = FString::Printf(TEXT("suspicion=%.2f state=%d alerts=%d alertMix=%d"), Camera->GetDetectorState().Suspicion,
				static_cast<int32>(Camera->GetDetectorState().State), Camera->GetAlertCount(), *bAlertMix ? 1 : 0);
			return Camera->GetAlertCount() >= 1 && *bAlertMix && PlayerNear(FVector(3300, 1050, 0), 150.0f) && SawMessage(TEXT("Detected by the"))
				? EStatus::Passed : EStatus::Running;
		};
		Steps.Add(Step);
	}
	{
		FStep Step;
		Step.Name = TEXT("Out of sight: the alert fades and the calm mix returns");
		Step.TimeoutSeconds = 15.0f;
		Step.Run = [this, Audio](double, FString& Note) -> EStatus
		{
			float Suspicion = 0.0f;
			const EMeridianAlertState Alert = GetGameWorld()->GetSubsystem<UMeridianStealthSubsystem>()->GetHighestAlert(Suspicion);
			Note = FString::Printf(TEXT("alert=%d suspicion=%.2f audio=%s"), static_cast<int32>(Alert), Suspicion, *Audio()->GetCurrentStateId().ToString());
			return Alert != EMeridianAlertState::Alerted && Audio()->GetCurrentStateId() == FName(TEXT("Audio.W02.TransitUnderpass")) ? EStatus::Passed : EStatus::Running;
		};
		Steps.Add(Step);
	}
	Steps.Add(Act(TEXT("Signal Hijack the checkpoint node: camera loop"), TEXT("CheckpointNode"), UseAbility,
		[this, Detector, PlayedCue]() { return ObjectiveDone(TEXT("Quest.W02.BlindTheWatchers"), TEXT("HijackCamera")) && Detector(TEXT("CheckpointCamera"))->IsBlind()
			&& PlayedCue(TEXT("SW_SignalHijack")); }));
	{
		TSharedRef<int32> Phase = MakeShared<int32>(0);
		TSharedRef<int32> AlertsBefore = MakeShared<int32>(0);
		TSharedRef<float> SuspicionBefore = MakeShared<float>(0.0f);
		FStep Step;
		Step.Name = TEXT("Walk through the checkpoint while the camera loops: unseen; reach the service yard (2.2 complete)");
		Step.Run = [this, Phase, AlertsBefore, SuspicionBefore, Detector](double Elapsed, FString& Note) -> EStatus
		{
			AMeridianSecurityDetector* Camera = Detector(TEXT("CheckpointCamera"));
			AMeridianCharacter* Player = GetPlayer();
			if (*Phase == 0)
			{
				*AlertsBefore = Camera->GetAlertCount();
				*SuspicionBefore = Camera->GetDetectorState().Suspicion; // may still be draining from the earlier detection
				Player->GetCharacterMovement()->StopMovementImmediately();
				Player->SetActorLocation(FVector(3900, 200, 110), false, nullptr, ETeleportType::TeleportPhysics);
				*Phase = 1;
				return EStatus::Running;
			}
			Note = FString::Printf(TEXT("blind=%d suspicion=%.2f alerts=%d"), Camera->IsBlind() ? 1 : 0, Camera->GetDetectorState().Suspicion, Camera->GetAlertCount());
			if (Camera->GetDetectorState().Suspicion > *SuspicionBefore + 0.001f || Camera->GetAlertCount() != *AlertsBefore)
			{
				return EStatus::Failed; // suspicion rose: seen while looped
			}
			*SuspicionBefore = Camera->GetDetectorState().Suspicion;
			if (*Phase == 1 && Elapsed > 2.0)
			{
				TeleportInto(TEXT("ReachServiceYard"), Note);
				*Phase = 2;
			}
			return *Phase == 2 && QuestDone(TEXT("Quest.W02.BlindTheWatchers"))
				&& GetGameInstance()->GetSubsystem<UMeridianQuestSubsystem>()->GetQuestState(TEXT("Quest.W02.RelayTower")) == EMeridianQuestState::Active
				? EStatus::Passed : EStatus::Running;
		};
		Steps.Add(Step);
	}
	{
		TSharedRef<int32> Phase = MakeShared<int32>(0);
		FStep Step;
		Step.Name = TEXT("Tunnel route: live water sends you back; isolating the junction makes it safe (fallback without hacking)");
		Step.Run = [this, Phase, Hazard, PlayerNear](double Elapsed, FString& Note) -> EStatus
		{
			AMeridianHazardVolume* Water = Hazard(TEXT("LiveWater"));
			AMeridianCharacter* Player = GetPlayer();
			Note = FString::Printf(TEXT("phase=%d triggers=%d powered=%d"), *Phase, Water ? Water->GetTriggerCount() : -1, Water && Water->IsPowered() ? 1 : 0);
			switch (*Phase)
			{
			case 0:
				TeleportInto(TEXT("LiveWater"), Note);
				*Phase = 1;
				return EStatus::Running;
			case 1:
				if (Water->GetTriggerCount() == 1 && PlayerNear(FVector(3400, -1050, 0), 150.0f) && SawMessage(TEXT("The water is live")))
				{
					*Phase = 2;
				}
				return EStatus::Running;
			case 2:
				if (StandFacing(TEXT("TunnelJunction"), Note))
				{
					*Phase = 3;
				}
				return EStatus::Running;
			case 3:
				if (Elapsed < AutoplaySettleSeconds)
				{
					return EStatus::Running;
				}
				Player->Interaction->UpdateFocus();
				Note = Player->InteractOrAdvance().ToString();
				*Phase = 4;
				return EStatus::Running;
			case 4:
				if (Water->IsPowered())
				{
					return EStatus::Failed;
				}
				TeleportInto(TEXT("LiveWater"), Note);
				*Phase = 5;
				return EStatus::Running;
			default:
				// Unpowered: standing in the water is harmless.
				return Elapsed > 1.0 ? (Water->GetTriggerCount() == 1 && PlayerNear(Water->GetActorLocation(), 200.0f) ? EStatus::Passed : EStatus::Failed) : EStatus::Running;
			}
		};
		Steps.Add(Step);
	}
	{
		TSharedRef<FString> Result = MakeShared<FString>();
		Steps.Add(Act(TEXT("Sealed relay node: refuses with an explanation, ability not spent"), TEXT("SealedRelayNode"), AbilityInto(Result),
			[this, Result]() { return Result->Contains(TEXT("HijackNodeIsolated")) && SawMessage(TEXT("isolated network"))
				&& GetPlayer()->Abilities->GetCooldownRemaining(MeridianTags::Ability_SignalHijack) <= 0.0f; }));
	}
	Steps.Add(Act(TEXT("Cut the maintenance junction: the side door fails open (no-hack route)"), TEXT("TowerJunction"), Interact,
		[Door]() { return Door(TEXT("TowerMaintenanceDoor")) && Door(TEXT("TowerMaintenanceDoor"))->IsOpen(); }));
	Steps.Add(Act(TEXT("Signal Hijack the tower door node: the front door opens"), TEXT("TowerDoorNode"), UseAbility,
		[Door]() { return Door(TEXT("TowerFrontDoor")) && Door(TEXT("TowerFrontDoor"))->IsOpen(); }));
	Steps.Add(WaitForCooldown(TEXT("Wait out the Signal Hijack cooldown"), MeridianTags::Ability_SignalHijack));
	Steps.Add(Act(TEXT("Hijack the PA node: the tower camera turns toward the noise"), TEXT("TowerPANode"), UseAbility,
		[Detector]() { return Detector(TEXT("TowerCamera")) && Detector(TEXT("TowerCamera"))->IsDistracted(); }));
	Steps.Add(Enter(TEXT("Enter the relay tower while the camera looks away"), TEXT("EnterRelayTower"),
		[this]() { return ObjectiveDone(TEXT("Quest.W02.RelayTower"), TEXT("EnterRelayTower")); }));
	Steps.Add(Act(TEXT("Recover the message capsule (2.3 complete)"), TEXT("MessageCapsule"), Interact,
		[this, Profile]() { return QuestDone(TEXT("Quest.W02.RelayTower")) && Profile()->Journal.EvidenceIds.Contains(FName(TEXT("Evidence.W02.NetworkRecording"))); }));
	Steps.Add(Act(TEXT("Activate the transit relay (2.4)"), TEXT("TransitRelay"), Interact,
		[this]() { return ObjectiveDone(TEXT("Quest.W02.RouteThatShouldNotExist"), TEXT("ActivateTransitRelay")); }));
	Steps.Add(Act(TEXT("Step through the Last Signal return gate"), TEXT("W02ReturnGate"), Interact,
		[this]() { return ObjectiveDone(TEXT("Quest.W02.RouteThatShouldNotExist"), TEXT("ReturnThroughGate")); }));
	Steps.Add(ArriveIn(TEXT("Portal travel: back in the hub from Last Signal"), TEXT("L_Meridian_Hub"), MeridianTags::World_W00_Meridian));
	Steps.Add(Act(TEXT("Transit wing still dark before the console"), TEXT("TransitWingDoor"), Interact, [this]() { return SawMessage(TEXT("transit wing is dark")); }));
	Steps.Add(Act(TEXT("Restore the transit wing (chapter 2 complete)"), TEXT("TransitConsole"), Interact,
		[this, Profile]()
		{
			bool bRestored = false;
			GetGameInstance()->GetSubsystem<UMeridianWorldStateSubsystem>()->GetBool(TEXT("Anchor_LastSignal_Restored"), bRestored);
			return QuestDone(TEXT("Quest.W02.RouteThatShouldNotExist")) && bRestored && Profile()->Hub.UnlockedRoomIds.Contains(FName(TEXT("Hub.TransitWing")))
				&& Profile()->WorldProgress.UnlockedWorldIds.HasTagExact(MeridianTags::World_W03_House)
				&& Profile()->Journal.EvidenceIds.Contains(FName(TEXT("Evidence.W02.TrainRoute")));
		}));
	Steps.Add(Act(TEXT("Transit wing opens"), TEXT("TransitWingDoor"), Interact, [this]() { return SawMessage(TEXT("transit wing opens")); }));
	// --- Chapter 3: The House That Remembers (run with the reduced-intensity option on, then restored) ---
	auto Hidden = [this]() { return Cast<AMeridianHiddenPassage>(FindTagged(TEXT("HiddenDoorway"))); };
	auto SetReducedIntensity = [FrontEnd](bool bOn)
	{
		FMeridianSettingsData Settings = FrontEnd()->GetSettings();
		Settings.Accessibility.bHouseReducedIntensity = bOn;
		FrontEnd()->ApplySettings(Settings, true);
	};
	{
		FStep Step;
		Step.Name = TEXT("Turn on the House reduced-intensity option");
		Step.Run = [FrontEnd, SetReducedIntensity](double, FString&) -> EStatus
		{
			SetReducedIntensity(true);
			return FrontEnd()->GetSettings().Accessibility.bHouseReducedIntensity ? EStatus::Passed : EStatus::Failed;
		};
		Steps.Add(Step);
	}
	Steps.Add(Act(TEXT("Activate the House gate (3.1 starts)"), TEXT("HouseGate"), Interact,
		[this]() { return GetGameInstance()->GetSubsystem<UMeridianQuestSubsystem>()->GetQuestState(TEXT("Quest.W03.TheInheritance")) == EMeridianQuestState::Active; }));
	Steps.Add(ArriveIn(TEXT("Portal travel: the House loaded, arrival completed"), TEXT("L_W03_House"), MeridianTags::World_W03_House));
	{
		FStep Step;
		Step.Name = TEXT("House audio: room tone fades in, the theme carries on (barely there) without restarting");
		Step.Run = ThemeContinues(TEXT("Audio.W03.FrontHall"), TEXT("Room"));
		Steps.Add(Step);
	}
	Steps.Add(Enter(TEXT("Enter the front hall"), TEXT("EnterFrontHall"), [this]() { return ObjectiveDone(TEXT("Quest.W03.TheInheritance"), TEXT("EnterFrontHall")); }));
	Steps.Add(Act(TEXT("Study the floor plan: the clue goes straight into the journal"), TEXT("FloorPlan"), Interact,
		[this, Profile]() { return ObjectiveDone(TEXT("Quest.W03.TheInheritance"), TEXT("InspectFloorPlan"))
			&& Profile()->Journal.EvidenceIds.Contains(FName(TEXT("Evidence.W03.FloorPlan"))) && SawMessage(TEXT("Clue recorded")); }));
	Steps.Add(Act(TEXT("Look out of the hall window (3.1 complete, Spatial Echo unlocked)"), TEXT("HallWindow"), Interact,
		[this, Profile]() { return QuestDone(TEXT("Quest.W03.TheInheritance")) && Profile()->Player.UnlockedAbilities.HasTagExact(MeridianTags::Ability_SpatialEcho); }));
	Steps.Add(Act(TEXT("Play the drawing-room cylinder (side quest starts)"), TEXT("DrawingRoomCylinder"), Interact,
		[this]() { return ObjectiveDone(TEXT("Quest.W03.RecordedMessages"), TEXT("PlayDrawingRoomCylinder")); }));
	Steps.Add(Act(TEXT("Spatial Echo at the library wall before the clues: a hint, nothing revealed (no softlock)"), TEXT("HiddenDoorway"), UseAbility,
		[this, Hidden]() { return SawMessage(TEXT("The echo slides along the wall")) && Hidden() && !Hidden()->IsRevealed(); }));
	Steps.Add(Act(TEXT("Clue: the family portrait"), TEXT("DrawingRoomPortrait"), Interact, [this]() { return ObjectiveDone(TEXT("Quest.W03.ThreeRoomsOneDoor"), TEXT("ClueDrawingRoom")); }));
	Steps.Add(Act(TEXT("Clue: the laid table"), TEXT("DiningPlaceSetting"), Interact, [this]() { return ObjectiveDone(TEXT("Quest.W03.ThreeRoomsOneDoor"), TEXT("ClueDiningRoom")); }));
	Steps.Add(Act(TEXT("Clue: the household ledger"), TEXT("LibraryLedger"), Interact,
		[this, Profile]() { return ObjectiveDone(TEXT("Quest.W03.ThreeRoomsOneDoor"), TEXT("ClueLibrary")) && Profile()->Journal.EvidenceIds.Contains(FName(TEXT("Evidence.W03.LedgerPage"))); }));
	Steps.Add(WaitForCooldown(TEXT("Wait out the Spatial Echo cooldown"), MeridianTags::Ability_SpatialEcho));
	Steps.Add(Act(TEXT("Spatial Echo again: the hidden doorway shows its outline"), TEXT("HiddenDoorway"), UseAbility,
		[this, Hidden, PlayedCue]() { return Hidden()->IsRevealed() && ObjectiveDone(TEXT("Quest.W03.ThreeRoomsOneDoor"), TEXT("RevealHiddenDoor")) && PlayedCue(TEXT("SW_SpatialEcho")); }));
	Steps.Add(Act(TEXT("Step through by choice (3.2 complete)"), TEXT("HiddenDoorway"), Interact,
		[this, Hidden]() { return Hidden()->IsOpen() && QuestDone(TEXT("Quest.W03.ThreeRoomsOneDoor"))
			&& GetGameInstance()->GetSubsystem<UMeridianQuestSubsystem>()->GetQuestState(TEXT("Quest.W03.MissingOccupant")) == EMeridianQuestState::Active; }));
	{
		TSharedRef<int32> Phase = MakeShared<int32>(0);
		TSharedRef<bool> bPressureMix = MakeShared<bool>(false);
		FStep Step;
		Step.Name = TEXT("The presence (reduced intensity): a spoken warning, then caught, a heartbeat in the mix, back to the front hall");
		Step.TimeoutSeconds = 25.0f;
		Step.Run = [this, Phase, bPressureMix, Detector, PlayerNear, Audio](double, FString& Note) -> EStatus
		{
			AMeridianSecurityDetector* Presence = Detector(TEXT("Presence"));
			AMeridianCharacter* Player = GetPlayer();
			if (!Presence || !Player)
			{
				return EStatus::Running;
			}
			if (*Phase == 0)
			{
				if (!Presence->IsReducedIntensity())
				{
					Note = TEXT("reduced intensity not applied");
					return EStatus::Failed;
				}
				// Stand in its path, a few metres ahead of it.
				const FVector Ahead = Presence->GetActorLocation() + Presence->GetActorForwardVector() * 300.0f;
				Player->GetCharacterMovement()->StopMovementImmediately();
				Player->SetActorLocation(FVector(FMath::Clamp(Ahead.X, 3800.0f, 5300.0f), 0.0f, 110.0f), false, nullptr, ETeleportType::TeleportPhysics);
				*Phase = 1;
				return EStatus::Running;
			}
			*bPressureMix |= Audio()->GetCurrentStateId() == FName(TEXT("Audio.W03.Pressure"));
			Note = FString::Printf(TEXT("suspicion=%.2f alerts=%d warned=%d pressureMix=%d"), Presence->GetDetectorState().Suspicion, Presence->GetAlertCount(),
				SawMessage(TEXT("The footsteps stop")) ? 1 : 0, *bPressureMix ? 1 : 0);
			return Presence->GetAlertCount() >= 1 && SawMessage(TEXT("The footsteps stop")) && SawMessage(TEXT("Something passes through you"))
				&& *bPressureMix && PlayerNear(FVector(700, 0, 0), 150.0f) ? EStatus::Passed : EStatus::Running;
		};
		Steps.Add(Step);
	}
	{
		FStep Step;
		Step.Name = TEXT("Quiet again: the heartbeat leaves, the room tone returns (progress kept)");
		Step.TimeoutSeconds = 15.0f;
		Step.Run = [this, Audio](double, FString& Note) -> EStatus
		{
			Note = Audio()->GetCurrentStateId().ToString();
			return Audio()->GetCurrentStateId() == FName(TEXT("Audio.W03.FrontHall")) && QuestDone(TEXT("Quest.W03.ThreeRoomsOneDoor")) ? EStatus::Passed : EStatus::Running;
		};
		Steps.Add(Step);
	}
	Steps.Add(Act(TEXT("Stop the family clock"), TEXT("FamilyClock"), Interact, [this]() { return ObjectiveDone(TEXT("Quest.W03.MissingOccupant"), TEXT("StopTheClock")); }));
	Steps.Add(Act(TEXT("Study the nursery photograph"), TEXT("NurseryPhotograph"), Interact, [this]() { return ObjectiveDone(TEXT("Quest.W03.MissingOccupant"), TEXT("StudyPhotograph")); }));
	{
		auto AtticWall = [this]() { return Cast<AMeridianRoomStateActor>(FindTagged(TEXT("AtticStairWall"))); };
		Steps.Add(Act(TEXT("Open the music box (3.3 complete): the house changes, with its cue, and a stair appears"), TEXT("MusicBox"), Interact,
			[this, Profile, AtticWall, PlayedCue]() { return QuestDone(TEXT("Quest.W03.MissingOccupant")) && Profile()->Journal.EvidenceIds.Contains(FName(TEXT("Evidence.W03.OccupantRecord")))
				&& AtticWall() && AtticWall()->IsChanged() && PlayedCue(TEXT("SW_RoomShift")) && SawMessage(TEXT("a stair that was not there")); }));
	}
	Steps.Add(Act(TEXT("Play the nursery cylinder (side quest complete)"), TEXT("NurseryCylinder"), Interact,
		[this, Profile]() { return QuestDone(TEXT("Quest.W03.RecordedMessages")) && Profile()->Journal.EvidenceIds.Contains(FName(TEXT("Evidence.W03.RecordedVoices"))); }));
	Steps.Add(Act(TEXT("Align the hidden plan in the attic"), TEXT("AtticPlanTable"), Interact, [this]() { return ObjectiveDone(TEXT("Quest.W03.PlanBeneathThePlan"), TEXT("AlignHiddenPlan")); }));
	Steps.Add(Act(TEXT("Leave through the front-hall gate"), TEXT("W03ReturnGate"), Interact, [this]() { return ObjectiveDone(TEXT("Quest.W03.PlanBeneathThePlan"), TEXT("ReturnThroughGate")); }));
	Steps.Add(ArriveIn(TEXT("Portal travel: back in the hub from the House"), TEXT("L_Meridian_Hub"), MeridianTags::World_W00_Meridian));
	Steps.Add(Act(TEXT("Crew quarters still locked"), TEXT("CrewQuartersDoor"), Interact, [this]() { return SawMessage(TEXT("locked from the inside")); }));
	Steps.Add(Act(TEXT("File the coordinates (chapter 3 complete)"), TEXT("CartographyTable"), Interact,
		[this, Profile]()
		{
			FName Thread;
			GetGameInstance()->GetSubsystem<UMeridianWorldStateSubsystem>()->GetEnum(TEXT("House_MemoryThread_Resolved"), Thread);
			return QuestDone(TEXT("Quest.W03.PlanBeneathThePlan")) && Thread == FName(TEXT("Resolved")) && Profile()->Hub.UnlockedRoomIds.Contains(FName(TEXT("Hub.CrewQuarters")))
				&& Profile()->WorldProgress.UnlockedWorldIds.HasTagExact(MeridianTags::World_W04_WildEarth)
				&& Profile()->Journal.EvidenceIds.Contains(FName(TEXT("Evidence.W03.CoordinatePattern")));
		}));
	Steps.Add(Act(TEXT("Crew quarters open"), TEXT("CrewQuartersDoor"), Interact, [this]() { return SawMessage(TEXT("crew quarters open")); }));
	{
		FStep Step;
		Step.Name = TEXT("Reduced intensity turned back off");
		Step.Run = [FrontEnd, SetReducedIntensity](double, FString&) -> EStatus
		{
			SetReducedIntensity(false);
			return !FrontEnd()->GetSettings().Accessibility.bHouseReducedIntensity ? EStatus::Passed : EStatus::Failed;
		};
		Steps.Add(Step);
	}

	// --- Chapter 4: Wild Earth ---
	auto Animal = [this](const TCHAR* Tag) { return Cast<AMeridianWildlife>(FindTagged(Tag)); };
	auto HasSign = [Profile](const TCHAR* Species, EMeridianSignKind Kind)
	{
		return Profile()->Journal.EvidenceIds.Contains(MeridianEcology::SignEvidenceId(FName(Species), Kind));
	};
	// Teleport to Location facing Target, wait for the camera, then use the world ability.
	auto ObserveFrom = [this](const FString& Name, FVector Location, TFunction<FVector()> Target, TFunction<bool()> Check)
	{
		TSharedRef<int32> Phase = MakeShared<int32>(0);
		FStep Step;
		Step.Name = Name;
		Step.Run = [this, Phase, Location, Target, Check](double Elapsed, FString& Note) -> EStatus
		{
			AMeridianCharacter* Player = GetPlayer();
			if (!Player)
			{
				return EStatus::Running;
			}
			if (*Phase == 0)
			{
				Player->GetCharacterMovement()->StopMovementImmediately();
				Player->SetActorLocation(Location, false, nullptr, ETeleportType::TeleportPhysics);
				*Phase = 1;
				return EStatus::Running;
			}
			if (*Phase == 1)
			{
				if (APlayerController* Controller = Cast<APlayerController>(Player->GetController()))
				{
					Controller->SetControlRotation((Target() - (Player->GetActorLocation() + FVector(0, 0, 60))).Rotation());
				}
				if (Elapsed < AutoplaySettleSeconds)
				{
					return EStatus::Running;
				}
				Note = Player->UseWorldAbility().ToString();
				*Phase = 2;
			}
			return Check() ? EStatus::Passed : EStatus::Running;
		};
		return Step;
	};

	Steps.Add(Act(TEXT("Activate the Wild Earth gate (4.1 starts)"), TEXT("WildEarthGate"), Interact,
		[this]() { return GetGameInstance()->GetSubsystem<UMeridianQuestSubsystem>()->GetQuestState(TEXT("Quest.W04.BrokenCorridor")) == EMeridianQuestState::Active; }));
	Steps.Add(ArriveIn(TEXT("Portal travel: Wild Earth loaded, arrival completed"), TEXT("L_W04_WildEarth"), MeridianTags::World_W04_WildEarth));
	{
		FStep Step;
		Step.Name = TEXT("Wild Earth audio: the forest bed fades in, the theme carries on without restarting");
		Step.Run = ThemeContinues(TEXT("Audio.W04.ForestEdge"), TEXT("Forest"));
		Steps.Add(Step);
	}
	Steps.Add(Enter(TEXT("Reach the forest edge"), TEXT("ReachForestEdge"), [this]() { return ObjectiveDone(TEXT("Quest.W04.BrokenCorridor"), TEXT("ReachForestEdge")); }));
	Steps.Add(Act(TEXT("Read the hoof prints: recorded with honest confidence ('possible')"), TEXT("DeerTracks"), Interact,
		[this, HasSign]() { return ObjectiveDone(TEXT("Quest.W04.BrokenCorridor"), TEXT("ReadDeerTracks")) && HasSign(TEXT("RedDeer"), EMeridianSignKind::Track)
			&& SawMessage(TEXT("Red deer: possible")); }));
	Steps.Add(Act(TEXT("Inspect the blocked corridor (4.1 complete, Field Ecology unlocked)"), TEXT("InspectBlockage"), Interact,
		[this, Profile]() { return QuestDone(TEXT("Quest.W04.BrokenCorridor")) && Profile()->Player.UnlockedAbilities.HasTagExact(MeridianTags::Ability_FieldEcology); }));
	Steps.Add(ObserveFrom(TEXT("Watch the heron from a respectful distance: a sighting is noted"), FVector(2300, -1700, 110),
		[Animal]() { return Animal(TEXT("Heron"))->GetActorLocation(); },
		[this, HasSign, PlayedCue]() { return ObjectiveDone(TEXT("Quest.W04.QuietWater"), TEXT("ObserveHeron")) && HasSign(TEXT("Heron"), EMeridianSignKind::Sighting)
			&& PlayedCue(TEXT("SW_FieldEcology")); }));
	{
		TSharedRef<int32> Phase = MakeShared<int32>(0);
		FStep Step;
		Step.Name = TEXT("Crowd the moose: it warns, then bluff-charges you back; no harm, one disturbance");
		Step.TimeoutSeconds = 15.0f;
		Step.Run = [this, Phase, Animal](double, FString& Note) -> EStatus
		{
			AMeridianWildlife* Moose = Animal(TEXT("Moose"));
			AMeridianCharacter* Player = GetPlayer();
			if (*Phase == 0)
			{
				const FVector Near = Moose->GetActorLocation() + FVector(450, 0, 0);
				Player->GetCharacterMovement()->StopMovementImmediately();
				Player->SetActorLocation(FVector(Near.X, Near.Y, 110), false, nullptr, ETeleportType::TeleportPhysics);
				*Phase = 1;
				return EStatus::Running;
			}
			const float Distance = FVector::Dist2D(Player->GetActorLocation(), Moose->GetActorLocation());
			Note = FString::Printf(TEXT("state=%d disturbances=%d distance=%.0f"), static_cast<int32>(Moose->GetAwareness().State), Moose->GetAwareness().Disturbances, Distance);
			return SawMessage(TEXT("lowers its head")) && SawMessage(TEXT("bluff-charges")) && Moose->GetAwareness().Disturbances == 1 && Distance > 700.0f
				? EStatus::Passed : EStatus::Running;
		};
		Steps.Add(Step);
	}
	Steps.Add(Act(TEXT("Sample the marsh water"), TEXT("MarshWater"), Interact, [this]() { return ObjectiveDone(TEXT("Quest.W04.QuietWater"), TEXT("SampleWater")); }));
	Steps.Add(Act(TEXT("Close the outflow valve (4.2 complete)"), TEXT("OutflowValve"), Interact,
		[this, Profile]() { return QuestDone(TEXT("Quest.W04.QuietWater")) && Profile()->Journal.EvidenceIds.Contains(FName(TEXT("Evidence.W04.WaterReport"))); }));
	Steps.Add(Act(TEXT("Find the injured curlew (side quest starts)"), TEXT("InjuredCurlew"), Interact, [this]() { return ObjectiveDone(TEXT("Quest.W04.InjuredCurlew"), TEXT("FindInjuredBird")); }));
	Steps.Add(Act(TEXT("Restart the station generator"), TEXT("StationGenerator"), Interact, [this]() { return ObjectiveDone(TEXT("Quest.W04.FieldStation"), TEXT("RestoreStationPower")); }));
	Steps.Add(Act(TEXT("Read the lynx tracks"), TEXT("LynxTracks"), Interact, [HasSign]() { return HasSign(TEXT("Lynx"), EMeridianSignKind::Track); }));
	Steps.Add(Act(TEXT("Notebook before the evidence chain is complete: not confirmed yet"), TEXT("FieldNotebook"), Interact,
		[this]() { return SawMessage(TEXT("Not confirmed yet")) && !ObjectiveDone(TEXT("Quest.W04.FieldStation"), TEXT("ConfirmLynx")); }));
	Steps.Add(ObserveFrom(TEXT("Listen from inside the station: the lynx's call is noted, no sighting"), FVector(3700, -2650, 110),
		[]() { return FVector(3800, -1000, 90); },
		[HasSign]() { return HasSign(TEXT("Lynx"), EMeridianSignKind::Call) && !HasSign(TEXT("Lynx"), EMeridianSignKind::Sighting); }));
	Steps.Add(Act(TEXT("Place the camera trap"), TEXT("CameraTrapPost"), Interact,
		[this]() { const AMeridianCameraTrap* Trap = Cast<AMeridianCameraTrap>(FindTagged(TEXT("CameraTrapPost")));
			return Trap && Trap->IsPlaced() && ObjectiveDone(TEXT("Quest.W04.FieldStation"), TEXT("PlaceCameraTrap")); }));
	{
		TSharedRef<bool> bMoved = MakeShared<bool>(false);
		FStep Step;
		Step.Name = TEXT("Leave the area: the lynx returns along its route and the trap photographs it");
		Step.TimeoutSeconds = 60.0f;
		Step.Run = [this, bMoved, HasSign, Animal](double, FString& Note) -> EStatus
		{
			if (!*bMoved)
			{
				GetPlayer()->GetCharacterMovement()->StopMovementImmediately();
				GetPlayer()->SetActorLocation(FVector(1900, -2900, 110), false, nullptr, ETeleportType::TeleportPhysics);
				*bMoved = true;
				return EStatus::Running;
			}
			const AMeridianWildlife* Lynx = Animal(TEXT("Lynx"));
			Note = FString::Printf(TEXT("lynx at (%.0f, %.0f) state=%d"), Lynx->GetActorLocation().X, Lynx->GetActorLocation().Y, static_cast<int32>(Lynx->GetAwareness().State));
			return HasSign(TEXT("Lynx"), EMeridianSignKind::CameraTrap) ? EStatus::Passed : EStatus::Running;
		};
		Steps.Add(Step);
	}
	Steps.Add(Act(TEXT("Review the notebook: track + call + camera trap = confirmed (4.3 complete)"), TEXT("FieldNotebook"), Interact,
		[this, Profile]() { return QuestDone(TEXT("Quest.W04.FieldStation")) && SawMessage(TEXT("Eurasian lynx: confirmed"))
			&& Profile()->Journal.EvidenceIds.Contains(FName(TEXT("Evidence.W04.StationLog"))); }));
	Steps.Add(Act(TEXT("Splint the curlew's wing (side quest complete)"), TEXT("RescueCase"), Interact,
		[this, Profile]() { return QuestDone(TEXT("Quest.W04.InjuredCurlew")) && Profile()->Journal.EvidenceIds.Contains(FName(TEXT("Evidence.W04.RescueLog"))); }));
	Steps.Add(Act(TEXT("Clear the corridor: the debris is gone"), TEXT("CorridorWinch"), Interact,
		[this, Animal]() { const AMeridianRoomStateActor* Debris = Cast<AMeridianRoomStateActor>(FindTagged(TEXT("CorridorDebris")));
			return ObjectiveDone(TEXT("Quest.W04.PatternInTracks"), TEXT("ClearCorridor")) && Debris && Debris->IsChanged() && Animal(TEXT("DeerHerd"))->IsOnAlternateRoute(); }));
	{
		TSharedRef<bool> bMoved = MakeShared<bool>(false);
		FStep Step;
		Step.Name = TEXT("Watch from a distance: the herd walks through the reopened corridor (visible ecosystem response)");
		Step.TimeoutSeconds = 60.0f;
		Step.Run = [this, bMoved, Animal](double, FString& Note) -> EStatus
		{
			if (!*bMoved)
			{
				GetPlayer()->GetCharacterMovement()->StopMovementImmediately();
				GetPlayer()->SetActorLocation(FVector(800, 1600, 110), false, nullptr, ETeleportType::TeleportPhysics);
				*bMoved = true;
				return EStatus::Running;
			}
			const AMeridianWildlife* Herd = Animal(TEXT("DeerHerd"));
			Note = FString::Printf(TEXT("herd at (%.0f, %.0f) state=%d"), Herd->GetActorLocation().X, Herd->GetActorLocation().Y, static_cast<int32>(Herd->GetAwareness().State));
			return Herd->HasReachedAlternateEnd() && ObjectiveDone(TEXT("Quest.W04.PatternInTracks"), TEXT("HerdCrossesCorridor")) && SawMessage(TEXT("threads through"))
				? EStatus::Passed : EStatus::Running;
		};
		Steps.Add(Step);
	}
	Steps.Add(Act(TEXT("Compare the track casts: a three-toed print"), TEXT("TrackCastTable"), Interact,
		[this, Profile]() { return ObjectiveDone(TEXT("Quest.W04.PatternInTracks"), TEXT("CompareTrackCasts")) && Profile()->Journal.EvidenceIds.Contains(FName(TEXT("Evidence.W04.ThreeToedPrint"))); }));
	Steps.Add(Act(TEXT("Step through the Wild Earth return gate"), TEXT("W04ReturnGate"), Interact, [this]() { return ObjectiveDone(TEXT("Quest.W04.PatternInTracks"), TEXT("ReturnThroughGate")); }));
	Steps.Add(ArriveIn(TEXT("Portal travel: back in the hub from Wild Earth"), TEXT("L_Meridian_Hub"), MeridianTags::World_W00_Meridian));
	Steps.Add(Act(TEXT("Research lab still sealed"), TEXT("ResearchLabDoor"), Interact, [this]() { return SawMessage(TEXT("research lab is sealed")); }));
	Steps.Add(Act(TEXT("Report the findings (chapter 4 complete)"), TEXT("ResearchBench"), Interact,
		[this, Profile]()
		{
			FName Corridor;
			GetGameInstance()->GetSubsystem<UMeridianWorldStateSubsystem>()->GetEnum(TEXT("WildEarth_Corridor_Status"), Corridor);
			return QuestDone(TEXT("Quest.W04.PatternInTracks")) && Corridor == FName(TEXT("Restored")) && Profile()->Hub.UnlockedRoomIds.Contains(FName(TEXT("Hub.ResearchLab")))
				&& Profile()->WorldProgress.UnlockedWorldIds.HasTagExact(MeridianTags::World_W05_DeepBlue)
				&& Profile()->Journal.EvidenceIds.Contains(FName(TEXT("Evidence.W04.MigrationAnomaly")));
		}));
	Steps.Add(Act(TEXT("Research lab opens"), TEXT("ResearchLabDoor"), Interact, [this]() { return SawMessage(TEXT("research lab opens")); }));
	// --- Chapter 5: Project Deep Blue ---
	auto Dive = [this]() { return GetGameWorld()->GetSubsystem<UMeridianDiveSubsystem>(); };
	auto Sonar = [this](const TCHAR* Tag) { return Cast<AMeridianSonarTarget>(FindTagged(Tag)); };
	auto ActorAt = [this](const TCHAR* Tag) { return [this, Tag]() { AActor* Found = FindTagged(Tag); return Found ? Found->GetActorLocation() : FVector::ZeroVector; }; };
	auto WaitForCharge = [this](const FString& Name, FGameplayTag AbilityId)
	{
		FStep Step;
		Step.Name = Name;
		Step.TimeoutSeconds = 20.0f;
		Step.Run = [this, AbilityId](double, FString& Note) -> EStepStatus
		{
			AMeridianCharacter* Player = GetPlayer();
			const int32 Charges = Player ? Player->Abilities->GetCharges(AbilityId) : 0;
			const float Cooldown = Player ? Player->Abilities->GetCooldownRemaining(AbilityId) : 1.0f;
			Note = FString::Printf(TEXT("charges=%d cooldown=%.2f"), Charges, Cooldown);
			return Charges > 0 && Cooldown <= 0.0f ? EStepStatus::Passed : EStepStatus::Running;
		};
		return Step;
	};
	const FVector SettlementPost(4200, 0, -1400);

	Steps.Add(Act(TEXT("Activate the Deep Blue gate (5.1 starts)"), TEXT("DeepBlueGate"), Interact,
		[this]() { return GetGameInstance()->GetSubsystem<UMeridianQuestSubsystem>()->GetQuestState(TEXT("Quest.W05.DescentWindow")) == EMeridianQuestState::Active; }));
	Steps.Add(ArriveIn(TEXT("Portal travel: Deep Blue loaded, arrival completed"), TEXT("L_W05_DeepBlue"), MeridianTags::World_W05_DeepBlue));
	{
		FStep Step;
		Step.Name = TEXT("Dock audio: the dock bed fades in, the theme carries on without restarting");
		Step.Run = ThemeContinues(TEXT("Audio.W05.Dock"), TEXT("Dock"));
		Steps.Add(Step);
	}
	Steps.Add(Act(TEXT("Check the dive suit (rating and air explained before the dive)"), TEXT("SuitLocker"), Interact,
		[this]() { return ObjectiveDone(TEXT("Quest.W05.DescentWindow"), TEXT("CheckSuit")) && SawMessage(TEXT("Suit rated to 40 m")); }));
	{
		TSharedRef<bool> bMoved = MakeShared<bool>(false);
		FStep Step;
		Step.Name = TEXT("Walk down to the reef shelf: underwater mix, air draining, the theme still playing");
		Step.Run = [this, bMoved, Dive, Audio, FindLayer, ThemeSerial](double Elapsed, FString& Note) -> EStatus
		{
			if (!*bMoved)
			{
				*bMoved = TeleportInto(TEXT("ReachReefShelf"), Note);
				return EStatus::Running;
			}
			FMeridianAudioLayerStatus Theme;
			const bool bTheme = FindLayer(TEXT("Theme"), Theme);
			const FMeridianDiveState& State = Dive()->GetState();
			Note = FString::Printf(TEXT("underwater=%d depth=%.1f air=%.1f audio=%s"), State.bUnderwater ? 1 : 0, State.DepthMetres, State.OxygenSeconds,
				*Audio()->GetCurrentStateId().ToString());
			return Elapsed > 1.5 && ObjectiveDone(TEXT("Quest.W05.DescentWindow"), TEXT("ReachReefShelf")) && State.bUnderwater
				&& State.OxygenSeconds < Dive()->GetParams().MaxOxygenSeconds && Audio()->GetCurrentStateId() == FName(TEXT("Audio.W05.Underwater"))
				&& bTheme && Theme.PlaybackSerial == *ThemeSerial ? EStatus::Passed : EStatus::Running;
		};
		Steps.Add(Step);
	}
	{
		TSharedRef<int32> Phase = MakeShared<int32>(0);
		FStep Step;
		Step.Name = TEXT("Air warnings come early and clearly: half, then a quarter");
		Step.Run = [this, Phase, Dive](double, FString& Note) -> EStatus
		{
			const float Max = Dive()->GetParams().MaxOxygenSeconds;
			if (*Phase == 0)
			{
				Dive()->SetOxygenForTesting(Max * 0.5f + 0.3f);
				*Phase = 1;
				return EStatus::Running;
			}
			if (*Phase == 1 && SawMessage(TEXT("Air at half")))
			{
				Dive()->SetOxygenForTesting(Max * 0.25f + 0.3f);
				*Phase = 2;
				return EStatus::Running;
			}
			Note = FString::Printf(TEXT("phase=%d air=%.1f"), *Phase, Dive()->GetState().OxygenSeconds);
			return *Phase == 2 && SawMessage(TEXT("Air low")) ? EStatus::Passed : EStatus::Running;
		};
		Steps.Add(Step);
	}
	Steps.Add(Act(TEXT("Refill at the air bell (5.1 complete, Echo Pulse unlocked)"), TEXT("AirBell"), Interact,
		[this, Dive, Profile]() { return QuestDone(TEXT("Quest.W05.DescentWindow")) && Profile()->Player.UnlockedAbilities.HasTagExact(MeridianTags::Ability_EchoPulse)
			&& Dive()->GetState().OxygenSeconds >= Dive()->GetParams().MaxOxygenSeconds - 0.01f; }));
	{
		TSharedRef<int32> Before = MakeShared<int32>(-1);
		FStep Step;
		Step.Name = TEXT("Away from the air bell, run out of air: the tether brings you back to the dock, nothing lost");
		Step.Run = [this, Before, Dive, PlayerNear](double, FString& Note) -> EStatus
		{
			if (*Before < 0)
			{
				*Before = Dive()->GetRecoveries();
				TeleportInto(TEXT("ReachReefShelf"), Note); // the bell refills anyone standing at it
				Dive()->SetOxygenForTesting(0.3f);
				return EStatus::Running;
			}
			Note = FString::Printf(TEXT("recoveries=%d"), Dive()->GetRecoveries());
			return Dive()->GetRecoveries() == *Before + 1 && SawMessage(TEXT("reels you in")) && PlayerNear(FVector(300, 300, 0), 200.0f)
				&& QuestDone(TEXT("Quest.W05.DescentWindow")) ? EStatus::Passed : EStatus::Running;
		};
		Steps.Add(Step);
	}
	Steps.Add(ObserveFrom(TEXT("Echo Pulse at the north arch: a hard-structure return with distance"), SettlementPost, ActorAt(TEXT("NorthArch")),
		[this, PlayedCue]() { return ObjectiveDone(TEXT("Quest.W05.SilentCity"), TEXT("PingNorthArch")) && PlayedCue(TEXT("SW_EchoPulse")) && SawMessage(TEXT("Sonar: hard structure")); }));
	Steps.Add(WaitForCharge(TEXT("Pulse ready"), MeridianTags::Ability_EchoPulse));
	Steps.Add(ObserveFrom(TEXT("Echo Pulse at the sunken gate"), SettlementPost, ActorAt(TEXT("SunkenGate")),
		[this]() { return ObjectiveDone(TEXT("Quest.W05.SilentCity"), TEXT("PingSunkenGate")); }));
	Steps.Add(WaitForCharge(TEXT("Pulse ready"), MeridianTags::Ability_EchoPulse));
	Steps.Add(ObserveFrom(TEXT("Echo Pulse at the canyon mouth (third charge spent: the energy cost is visible)"), SettlementPost, ActorAt(TEXT("CanyonMouth")),
		[this]() { return ObjectiveDone(TEXT("Quest.W05.SilentCity"), TEXT("PingCanyonMouth")) && GetPlayer()->Abilities->GetCharges(MeridianTags::Ability_EchoPulse) == 0; }));
	Steps.Add(WaitForCharge(TEXT("A charge recharges over time"), MeridianTags::Ability_EchoPulse));
	{
		TSharedRef<int32> Phase = MakeShared<int32>(0);
		FStep Step;
		Step.Name = TEXT("Echo Pulse at a vault behind a wall: no return (a discovery aid, not a radar)");
		Step.Run = [this, Phase, Sonar, SettlementPost](double Elapsed, FString& Note) -> EStatus
		{
			AMeridianCharacter* Player = GetPlayer();
			if (*Phase == 0)
			{
				Player->GetCharacterMovement()->StopMovementImmediately();
				Player->SetActorLocation(SettlementPost, false, nullptr, ETeleportType::TeleportPhysics);
				*Phase = 1;
				return EStatus::Running;
			}
			if (*Phase == 1)
			{
				Cast<APlayerController>(Player->GetController())->SetControlRotation(
					(Sonar(TEXT("SealedVault"))->GetActorLocation() - (Player->GetActorLocation() + FVector(0, 0, 60))).Rotation());
				if (Elapsed < AutoplaySettleSeconds)
				{
					return EStatus::Running;
				}
				Note = Player->UseWorldAbility().ToString();
				*Phase = 2;
				return EStatus::Running;
			}
			if (Elapsed <= 1.0)
			{
				return EStatus::Running;
			}
			return !Sonar(TEXT("SealedVault"))->IsRevealed() ? EStatus::Passed : EStatus::Failed;
		};
		Steps.Add(Step);
	}
	Steps.Add(WaitForCharge(TEXT("Pulse ready"), MeridianTags::Ability_EchoPulse));
	Steps.Add(ObserveFrom(TEXT("Echo Pulse finds the lantern ray: a moving creature that ignores you (5.2 complete)"), SettlementPost, ActorAt(TEXT("LanternRay")),
		[this]() { return QuestDone(TEXT("Quest.W05.SilentCity")) && SawMessage(TEXT("Sonar: moving creature"))
			&& GetGameInstance()->GetSubsystem<UMeridianQuestSubsystem>()->GetQuestState(TEXT("Quest.W05.HullOfTheAncients")) == EMeridianQuestState::Active; }));
	Steps.Add(WaitForCharge(TEXT("Pulse ready"), MeridianTags::Ability_EchoPulse));
	Steps.Add(ObserveFrom(TEXT("Echo Pulse picks up clutter: the lost probe (side quest starts)"), SettlementPost, ActorAt(TEXT("LostProbeEcho")),
		[this]() { return ObjectiveDone(TEXT("Quest.W05.LostProbe"), TEXT("FindProbe")); }));
	Steps.Add(Act(TEXT("Recover the probe (side quest complete)"), TEXT("LostProbe"), Interact,
		[this, Profile]() { return QuestDone(TEXT("Quest.W05.LostProbe")) && Profile()->Journal.EvidenceIds.Contains(FName(TEXT("Evidence.W05.ProbeLog"))); }));
	{
		TSharedRef<int32> Before = MakeShared<int32>(-1);
		FStep Step;
		Step.Name = TEXT("Walk into the pressure canyon: a warning, then the suit forces an ascent (the canyon needs the submersible)");
		Step.TimeoutSeconds = 15.0f;
		Step.Run = [this, Before, Dive, PlayerNear](double, FString& Note) -> EStatus
		{
			if (*Before < 0)
			{
				*Before = Dive()->GetRecoveries();
				GetPlayer()->GetCharacterMovement()->StopMovementImmediately();
				GetPlayer()->SetActorLocation(FVector(6500, 0, -4400), false, nullptr, ETeleportType::TeleportPhysics);
				return EStatus::Running;
			}
			Note = FString::Printf(TEXT("depth=%.1f recoveries=%d"), Dive()->GetState().DepthMetres, Dive()->GetRecoveries());
			return SawMessage(TEXT("Pressure warning")) && SawMessage(TEXT("emergency ascent")) && Dive()->GetRecoveries() == *Before + 1
				&& PlayerNear(FVector(300, 300, 0), 200.0f) ? EStatus::Passed : EStatus::Running;
		};
		Steps.Add(Step);
	}
	Steps.Add(Act(TEXT("Board the submersible: down the canyon to the observatory (dry, the dock mix returns)"), TEXT("Submersible"), Interact,
		[this, Dive, Audio]() { return ObjectiveDone(TEXT("Quest.W05.HullOfTheAncients"), TEXT("RideTheSubmersible")) && GetPlayer()->GetActorLocation().X > 7100.0f
			&& !Dive()->GetState().bUnderwater && Audio()->GetCurrentStateId() == FName(TEXT("Audio.W05.Dock")); }));
	Steps.Add(Act(TEXT("Recover the pressure-rated power cell (5.3 complete)"), TEXT("PowerCell"), Interact,
		[this, Profile]() { return QuestDone(TEXT("Quest.W05.HullOfTheAncients"))
			&& MeridianInventory::GetQuantity(Profile()->Player.Inventory.Carried, TEXT("Item.PowerCell.W05")) == 1; }));
	Steps.Add(Act(TEXT("Trace the signal at the resonance console"), TEXT("ResonanceConsole"), Interact, [this]() { return ObjectiveDone(TEXT("Quest.W05.SignalBelow"), TEXT("TraceTheSignal")); }));
	Steps.Add(Act(TEXT("Ride the submersible back to the dock"), TEXT("SubmersibleReturn"), Interact, [PlayerNear]() { return PlayerNear(FVector(300, 300, 0), 200.0f); }));
	Steps.Add(Act(TEXT("Step through the Deep Blue return gate"), TEXT("W05ReturnGate"), Interact, [this]() { return ObjectiveDone(TEXT("Quest.W05.SignalBelow"), TEXT("ReturnThroughGate")); }));
	Steps.Add(ArriveIn(TEXT("Portal travel: back in the hub from Deep Blue"), TEXT("L_Meridian_Hub"), MeridianTags::World_W00_Meridian));
	Steps.Add(Act(TEXT("Observation ring still dark"), TEXT("ObservationRingDoor"), Interact, [this]() { return SawMessage(TEXT("observation ring is dark")); }));
	Steps.Add(Act(TEXT("Install the gate resonator (chapter 5 complete)"), TEXT("GateResonator"), Interact,
		[this, Profile]()
		{
			FName Station;
			GetGameInstance()->GetSubsystem<UMeridianWorldStateSubsystem>()->GetEnum(TEXT("DeepBlue_Station_Status"), Station);
			return QuestDone(TEXT("Quest.W05.SignalBelow")) && Station == FName(TEXT("Restored")) && Profile()->Hub.UnlockedRoomIds.Contains(FName(TEXT("Hub.ObservationRing")))
				&& Profile()->WorldProgress.UnlockedWorldIds.HasTagExact(MeridianTags::World_W06_LastTrain)
				&& Profile()->Journal.EvidenceIds.Contains(FName(TEXT("Evidence.W05.SignalPattern")));
		}));
	Steps.Add(Act(TEXT("Observation ring opens"), TEXT("ObservationRingDoor"), Interact, [this]() { return SawMessage(TEXT("observation ring opens")); }));
	// --- Chapter 6: The Last Train Home ---
	auto Preset = [Profile]() { return MeridianTrain::GetPreset(Profile()->Train); };
	// Presses Train Command [Q] (cooldown permitting) until the power plan is Target.
	auto SetPowerTo = [this, Preset](EMeridianPowerPreset Target)
	{
		FStep Step;
		Step.Name = FString::Printf(TEXT("Train Command [Q] until the power plan is %s"), *StaticEnum<EMeridianPowerPreset>()->GetNameStringByValue(static_cast<int64>(Target)));
		Step.Run = [this, Preset, Target](double, FString& Note) -> EStepStatus
		{
			if (Preset() == Target)
			{
				return EStepStatus::Passed;
			}
			AMeridianCharacter* Player = GetPlayer();
			if (Player && Player->Abilities->GetCooldownRemaining(MeridianTags::Ability_TrainCommand) <= 0.0f)
			{
				Note = Player->UseWorldAbility().ToString();
			}
			return EStepStatus::Running;
		};
		return Step;
	};
	auto InCarriage = [this]() { const FVector Where = GetPlayer()->GetActorLocation(); return Where.X > 5450.0f && Where.X < 7050.0f && FMath::Abs(Where.Y) < 320.0f; };
	auto TalkThrough = [this, Dialogue](const FString& Name, FName ChoiceId, TFunction<bool()> Check)
	{
		FStep Step;
		Step.Name = Name;
		Step.Run = [Dialogue, ChoiceId, Check](double, FString& Note) -> EStepStatus
		{
			UMeridianDialogueSubsystem* Talk = Dialogue();
			if (Talk->IsRunning() && Talk->GetAvailableChoices().Num() == 0)
			{
				Talk->Advance();
				return EStepStatus::Running;
			}
			if (Talk->IsRunning())
			{
				Note = Talk->Choose(ChoiceId).ToString();
				return EStepStatus::Running;
			}
			return Check() ? EStepStatus::Passed : EStepStatus::Failed;
		};
		return Step;
	};

	Steps.Add(Act(TEXT("Activate the Last Train gate (6.1 starts)"), TEXT("TrainGate"), Interact,
		[this]() { return GetGameInstance()->GetSubsystem<UMeridianQuestSubsystem>()->GetQuestState(TEXT("Quest.W06.TheYard")) == EMeridianQuestState::Active; }));
	Steps.Add(ArriveIn(TEXT("Portal travel: the rail yard loaded, arrival completed"), TEXT("L_W06_LastTrain"), MeridianTags::World_W06_LastTrain));
	{
		FStep Step;
		Step.Name = TEXT("Rail-yard audio: snow and wind fade in, the theme carries on without restarting");
		Step.Run = ThemeContinues(TEXT("Audio.W06.RailYard"), TEXT("Yard"));
		Steps.Add(Step);
	}
	Steps.Add(Enter(TEXT("Enter the rail yard"), TEXT("EnterRailYard"), [this]() { return ObjectiveDone(TEXT("Quest.W06.TheYard"), TEXT("EnterRailYard")); }));
	Steps.Add(Act(TEXT("Inspect the locomotive"), TEXT("InspectLocomotive"), Interact, [this]() { return ObjectiveDone(TEXT("Quest.W06.TheYard"), TEXT("InspectLocomotive")); }));
	Steps.Add(Act(TEXT("Restore the power core (6.1 complete, Train Command unlocked, the train runs)"), TEXT("PowerCore"), Interact,
		[this, Profile]() { return QuestDone(TEXT("Quest.W06.TheYard")) && Profile()->Player.UnlockedAbilities.HasTagExact(MeridianTags::Ability_TrainCommand)
			&& Profile()->Train.bUnlocked && Profile()->Train.InstalledCarriageIds.Contains(FName(TEXT("Carriage.Engine"))); }));
	Steps.Add(Act(TEXT("Board the carriage"), TEXT("BoardTrain"), Interact, [InCarriage]() { return InCarriage(); }));
	Steps.Add(SetPowerTo(EMeridianPowerPreset::Survey));
	Steps.Add(Act(TEXT("Depart with too little heat: refused, and told why and how to fix it"), TEXT("DepartForStation"), Interact,
		[this, PlayedCue]() { return SawMessage(TEXT("The snow pass needs 2 heat")) && !ObjectiveDone(TEXT("Quest.W06.Passengers"), TEXT("DepartYard")) && PlayedCue(TEXT("SW_TrainCommand")); }));
	Steps.Add(SetPowerTo(EMeridianPowerPreset::Cold));
	Steps.Add(Act(TEXT("Depart on the Cold plan: through the snow pass to the ruined station"), TEXT("DepartForStation"), Interact,
		[this, PlayerNear, PlayedCue]() { return ObjectiveDone(TEXT("Quest.W06.Passengers"), TEXT("DepartYard")) && PlayerNear(FVector(8500, 0, 0), 200.0f) && PlayedCue(TEXT("SW_TrainDepart")); }));
	Steps.Add(Enter(TEXT("Find the survivors"), TEXT("FindSurvivors"), [this]() { return ObjectiveDone(TEXT("Quest.W06.Passengers"), TEXT("FindSurvivors")); }));
	Steps.Add(Act(TEXT("Talk to Mara"), TEXT("Mara"), Interact, [this, Dialogue]() { return ObjectiveDone(TEXT("Quest.W06.Passengers"), TEXT("TalkToMara")) && Dialogue()->IsRunning(); }));
	Steps.Add(TalkThrough(TEXT("Offer the heated carriage: the crew's trust rises (shown in her answer)"), TEXT("OfferWarmth"),
		[this]() { int32 Trust = 0; GetGameInstance()->GetSubsystem<UMeridianWorldStateSubsystem>()->GetInt(TEXT("Train_Crew_Trust"), Trust); return Trust == 6; }));
	Steps.Add(Act(TEXT("Bring the survivors aboard"), TEXT("Survivors"), Interact,
		[this, Profile]() { const FName* Mara = Profile()->Train.PassengerStates.Find(TEXT("Passenger.Mara"));
			return ObjectiveDone(TEXT("Quest.W06.Passengers"), TEXT("BringSurvivorsAboard")) && Mara && *Mara == FName(TEXT("Aboard")) && QuestDone(TEXT("Quest.W06.Passengers")); }));
	Steps.Add(Act(TEXT("Read the station notice (side quest starts)"), TEXT("StationNotice"), Interact, [this]() { return ObjectiveDone(TEXT("Quest.W06.StationCache"), TEXT("FindStationCache")); }));
	Steps.Add(Act(TEXT("Open the supply crate (side quest complete)"), TEXT("SupplyCrate"), Interact,
		[this, Profile]() { return QuestDone(TEXT("Quest.W06.StationCache")) && Profile()->Journal.EvidenceIds.Contains(FName(TEXT("Evidence.W06.CacheManifest"))); }));
	Steps.Add(Act(TEXT("Board at the station"), TEXT("BoardFromStation"), Interact, [InCarriage]() { return InCarriage(); }));
	Steps.Add(Act(TEXT("Depart into the tunnel on the Cold plan: refused, too dark"), TEXT("DepartForJunction"), Interact,
		[this]() { return SawMessage(TEXT("The long tunnel needs 2 light")) && !ObjectiveDone(TEXT("Quest.W06.BrokenInterchange"), TEXT("ReachJunction")); }));
	Steps.Add(SetPowerTo(EMeridianPowerPreset::Survey));
	Steps.Add(Act(TEXT("Depart on the Survey plan: through the tunnel to the junction"), TEXT("DepartForJunction"), Interact,
		[this, PlayerNear]() { return ObjectiveDone(TEXT("Quest.W06.BrokenInterchange"), TEXT("ReachJunction")) && PlayerNear(FVector(11500, 0, 0), 200.0f); }));
	Steps.Add(Act(TEXT("Repair the junction with House and Last Signal evidence"), TEXT("JunctionPoints"), Interact,
		[this]() { return ObjectiveDone(TEXT("Quest.W06.BrokenInterchange"), TEXT("RepairJunction")); }));
	Steps.Add(Act(TEXT("Throw the signal lever (6.3 complete)"), TEXT("SignalLever"), Interact,
		[this, Profile]() { return QuestDone(TEXT("Quest.W06.BrokenInterchange")) && Profile()->Journal.EvidenceIds.Contains(FName(TEXT("Evidence.W06.JunctionLog"))); }));
	Steps.Add(Act(TEXT("Board at the junction"), TEXT("BoardFromJunction"), Interact, [InCarriage]() { return InCarriage(); }));
	Steps.Add(Act(TEXT("Couple the field lab without workshop power: refused"), TEXT("FieldLabBench"), Interact,
		[this]() { return SawMessage(TEXT("Coupling the field lab needs 2 workshop power")) && !ObjectiveDone(TEXT("Quest.W06.MovingSanctuary"), TEXT("InstallFieldLab")); }));
	Steps.Add(SetPowerTo(EMeridianPowerPreset::Workshop));
	Steps.Add(Act(TEXT("Couple the field lab on the Workshop plan (the upgrade)"), TEXT("FieldLabBench"), Interact,
		[this, Profile]() { return ObjectiveDone(TEXT("Quest.W06.MovingSanctuary"), TEXT("InstallFieldLab")) && Profile()->Train.InstalledCarriageIds.Contains(FName(TEXT("Carriage.FieldLab"))); }));
	Steps.Add(Act(TEXT("Plan the next route at the map"), TEXT("RouteMap"), Interact, [this, Dialogue]() { return ObjectiveDone(TEXT("Quest.W06.MovingSanctuary"), TEXT("CommitRoute")) && Dialogue()->IsRunning(); }));
	Steps.Add(TalkThrough(TEXT("Commit to following the signal (a choice the next expedition remembers)"), TEXT("FollowSignal"),
		[Profile]() { const FName* Route = Profile()->Narrative.ChoiceFlags.Find(TEXT("Choice.W06.NextRoute")); return Route && *Route == FName(TEXT("Signal")); }));
	Steps.Add(Act(TEXT("Step down into the yard"), TEXT("DoorToYard"), Interact, [PlayerNear]() { return PlayerNear(FVector(2000, -600, 0), 200.0f); }));
	Steps.Add(Act(TEXT("Step through the Last Train return gate"), TEXT("W06ReturnGate"), Interact, [this]() { return ObjectiveDone(TEXT("Quest.W06.MovingSanctuary"), TEXT("ReturnThroughGate")); }));
	Steps.Add(ArriveIn(TEXT("Portal travel: back in the hub from the Last Train"), TEXT("L_Meridian_Hub"), MeridianTags::World_W00_Meridian));
	Steps.Add(Act(TEXT("Rail platform still shuttered"), TEXT("RailPlatformDoor"), Interact, [this]() { return SawMessage(TEXT("rail platform is shuttered")); }));
	Steps.Add(Act(TEXT("Dock the train (chapter 6 complete)"), TEXT("RailPlatformConsole"), Interact,
		[this, Profile]() { return QuestDone(TEXT("Quest.W06.MovingSanctuary")) && Profile()->Hub.UnlockedRoomIds.Contains(FName(TEXT("Hub.RailPlatform")))
			&& Profile()->WorldProgress.UnlockedWorldIds.HasTagExact(MeridianTags::World_W07_Dreamwalker)
			&& Profile()->Journal.EvidenceIds.Contains(FName(TEXT("Evidence.W06.RouteLedger"))); }));
	Steps.Add(Act(TEXT("Rail platform opens"), TEXT("RailPlatformDoor"), Interact, [this]() { return SawMessage(TEXT("rail platform opens")); }));
	{
		TSharedRef<FString> Result = MakeShared<FString>();
		Steps.Add(Act(TEXT("Dreamwalker gate: unlocked, but chapter 7's map is not built: refused safely, player stays in the hub"), TEXT("DreamwalkerGate"), InteractInto(Result),
			[this, Result, Profile]() { return Result->Contains(TEXT("MapUnavailable")) && SawMessage(TEXT("nothing answers on the other side"))
				&& !GetGameInstance()->GetSubsystem<UMeridianTravelSubsystem>()->IsTravelInProgress()
				&& Profile()->Player.CurrentWorldId == MeridianTags::World_W00_Meridian && IsMapLoaded(TEXT("L_Meridian_Hub")); }));
	}
	Steps.Add(WaitStep(TEXT("Still in the hub a moment later (no engine travel fallback)"), 1.5));
	{
		FStep Step;
		Step.Name = TEXT("Still in the hub, not sent to the main menu");
		Step.Run = [this](double, FString&) { return IsMapLoaded(TEXT("L_Meridian_Hub")) && GetPlayer() ? EStatus::Passed : EStatus::Failed; };
		Steps.Add(Step);
	}

	{
		FStep Step;
		Step.Name = TEXT("Pause menu pauses the game");
		Step.Run = [Menu, Paused](double, FString& Note) -> EStatus
		{
			Menu()->TogglePauseMenu();
			Note = FString::Printf(TEXT("screen=%d paused=%d widget=%d"), static_cast<int32>(Menu()->GetScreen()), Paused() ? 1 : 0, Menu()->IsWidgetOnScreen() ? 1 : 0);
			return Menu()->GetScreen() == EMeridianMenuScreen::Pause && Paused() ? EStatus::Passed : EStatus::Failed;
		};
		Steps.Add(Step);
	}
	{
		TSharedRef<int32> Phase = MakeShared<int32>(0);
		FStep Step;
		Step.Name = TEXT("Settings from pause: larger subtitles and text, music 60%, applied live");
		Step.Run = [Menu, FrontEnd, FindLayer, Phase](double, FString& Note) -> EStatus
		{
			if (*Phase == 0)
			{
				Menu()->ShowSettings();
				FMeridianSettingsData Settings = FrontEnd()->GetSettings();
				Settings.Accessibility.SubtitleSize = EMeridianSubtitleSize::Large;
				Settings.Accessibility.TextScale = 1.25f;
				Settings.Audio.MusicVolume = 0.6f;
				FrontEnd()->ApplySettings(Settings, false);
				*Phase = 1;
				return Menu()->GetScreen() == EMeridianMenuScreen::Settings ? EStatus::Running : EStatus::Failed;
			}
			FMeridianAudioLayerStatus Theme;
			if (!FindLayer(TEXT("Theme"), Theme))
			{
				return EStatus::Running;
			}
			const FMeridianSettingsData Live = FrontEnd()->GetSettings();
			const float Expected = Theme.Gain * 0.6f * Live.Audio.MasterVolume;
			Note = FString::Printf(TEXT("text=%.2f size=%d theme applied=%.3f expected=%.3f"), Live.Accessibility.TextScale,
				static_cast<int32>(Live.Accessibility.SubtitleSize), Theme.AppliedVolume, Expected);
			return FMath::IsNearlyEqual(Live.Accessibility.TextScale, 1.25f) && Live.Accessibility.SubtitleSize == EMeridianSubtitleSize::Large
				&& FMath::Abs(Theme.AppliedVolume - Expected) < 0.01f ? EStatus::Passed : EStatus::Running;
		};
		Steps.Add(Step);
	}
	{
		FStep Step;
		Step.Name = TEXT("Back saves the settings to disk; Resume unpauses");
		Step.Run = [Menu, FrontEnd, Paused](double, FString& Note) -> EStatus
		{
			Menu()->GoBack();
			const bool bBackToPause = Menu()->GetScreen() == EMeridianMenuScreen::Pause;
			Menu()->CloseMenus();
			FMeridianSaveData FromDisk;
			bool bBackup = false;
			const FMeridianResult Read = UMeridianSaveSubsystem::ReadProfileFromSlots(FrontEnd()->GetProfileId(), FromDisk, bBackup);
			Note = FString::Printf(TEXT("backToPause=%d read=%s diskText=%.2f paused=%d"), bBackToPause ? 1 : 0, *Read.ToString(),
				FromDisk.Settings.Accessibility.TextScale, Paused() ? 1 : 0);
			return bBackToPause && Read.IsOk() && FMath::IsNearlyEqual(FromDisk.Settings.Accessibility.TextScale, 1.25f)
				&& Menu()->GetScreen() == EMeridianMenuScreen::None && !Paused() ? EStatus::Passed : EStatus::Failed;
		};
		Steps.Add(Step);
	}
	{
		FStep Step;
		Step.Name = TEXT("Save, then read the slot back: identical to the live profile");
		Step.Run = [this, Profile](double, FString& Note) -> EStatus
		{
			const FMeridianResult Saved = GetGameInstance()->GetSubsystem<UMeridianSaveSubsystem>()->SaveActiveProfile();
			FMeridianSaveData FromDisk;
			bool bBackup = false;
			const FMeridianResult Read = UMeridianSaveSubsystem::ReadProfileFromSlots(Profile()->ProfileId, FromDisk, bBackup);
			Note = FString::Printf(TEXT("save=%s read=%s backup=%d"), *Saved.ToString(), *Read.ToString(), bBackup ? 1 : 0);
			return Saved.IsOk() && Read.IsOk() && !bBackup && MeridianSave::AreEquivalent(*Profile(), FromDisk) ? EStatus::Passed : EStatus::Failed;
		};
		Steps.Add(Step);
	}
	{
		TSharedRef<bool> bAsked = MakeShared<bool>(false);
		FStep Step;
		Step.Name = TEXT("Return to the main menu (confirmed; progress saved first)");
		Step.TimeoutSeconds = 60.0f;
		Step.Run = [this, Menu, FrontEnd, bAsked](double, FString& Note) -> EStatus
		{
			if (!*bAsked)
			{
				Menu()->TogglePauseMenu();
				Menu()->ChooseReturnToMenu(false);
				if (Menu()->GetScreen() != EMeridianMenuScreen::ConfirmReturnToMenu)
				{
					Note = TEXT("no confirmation screen");
					return EStatus::Failed;
				}
				Menu()->ChooseReturnToMenu(true);
				*bAsked = true;
				return EStatus::Running;
			}
			FText Summary;
			const bool bContinue = FrontEnd()->GetContinueInfo(Summary);
			Note = FString::Printf(TEXT("continue='%s'"), *Summary.ToString());
			return IsMapLoaded(TEXT("L_MainMenu")) && Menu()->GetScreen() == EMeridianMenuScreen::Main && bContinue ? EStatus::Passed : EStatus::Running;
		};
		Steps.Add(Step);
	}
	{
		FStep Step;
		Step.Name = TEXT("Continue");
		Step.Run = [Menu](double, FString&) -> EStatus
		{
			Menu()->ChooseContinue();
			return EStatus::Passed;
		};
		Steps.Add(Step);
	}
	Steps.Add(ArriveIn(TEXT("Continue: back in The Meridian at the saved arrival point"), TEXT("L_Meridian_Hub"), MeridianTags::World_W00_Meridian));
	{
		FStep Step;
		Step.Name = TEXT("Progress and settings survived the menu round trip; the theme never restarted");
		Step.Run = [this, Profile, FrontEnd, FindLayer, ThemeSerial](double, FString& Note) -> EStatus
		{
			FMeridianAudioLayerStatus Theme;
			const bool bTheme = FindLayer(TEXT("Theme"), Theme);
			Note = FString::Printf(TEXT("text=%.2f theme serial %d (start %d)"), FrontEnd()->GetSettings().Accessibility.TextScale,
				bTheme ? Theme.PlaybackSerial : -1, *ThemeSerial);
			return QuestDone(TEXT("Quest.W01.ReturnToMeridian")) && Profile()->Hub.UnlockedRoomIds.Contains(FName(TEXT("Hub.ArchiveWing")))
				&& FMath::IsNearlyEqual(FrontEnd()->GetSettings().Accessibility.TextScale, 1.25f) && bTheme && Theme.PlaybackSerial == *ThemeSerial
				? EStatus::Passed : EStatus::Failed;
		};
		Steps.Add(Step);
	}
}

// ---------------------------------------------------------------------------------------------
// Runner

bool UMeridianAutoplaySubsystem::Tick(float DeltaTime)
{
	if (bFinished)
	{
		return false;
	}
	const double Now = FPlatformTime::Seconds();
	if (Now - RunStart > AutoplayRunTimeout)
	{
		Finish(false, TEXT("whole run timed out"));
		return false;
	}
	if (!Steps.IsValidIndex(StepIndex))
	{
		Finish(true, TEXT("all steps passed"));
		return false;
	}

	FStep& Step = Steps[StepIndex];
	FString Note;
	const double Elapsed = Now - StepStart;
	EStepStatus Status = Step.Run(Elapsed, Note);
	if (!Note.IsEmpty())
	{
		LastNote = Note;
	}
	Note = LastNote;
	if (Status == EStepStatus::Running && Elapsed > Step.TimeoutSeconds)
	{
		Status = EStepStatus::Failed;
		Note = TEXT("timed out; ") + Note;
	}
	if (Status == EStepStatus::Running)
	{
		return true;
	}

	Results.Add({ Step.Name, Status == EStepStatus::Passed, Elapsed, Note });
	UE_LOG(LogMeridian, Display, TEXT("Autoplay [%s] %s (%.1fs) %s"), Status == EStepStatus::Passed ? TEXT("PASS") : TEXT("FAIL"), *Step.Name, Elapsed, *Note);
	if (Status == EStepStatus::Failed)
	{
		Finish(false, FString::Printf(TEXT("step failed: %s"), *Step.Name));
		return false;
	}
	++StepIndex;
	StepStart = Now;
	LastNote.Reset();
	return true;
}

void UMeridianAutoplaySubsystem::Finish(bool bPassed, const FString& Reason)
{
	bFinished = true;
	const int32 PassedCount = Results.FilterByPredicate([](const FStepResult& Result) { return Result.bPassed; }).Num();

	TSharedRef<FJsonObject> Report = MakeShared<FJsonObject>();
	Report->SetBoolField(TEXT("passed"), bPassed);
	Report->SetStringField(TEXT("reason"), Reason);
	Report->SetNumberField(TEXT("stepsPassed"), PassedCount);
	Report->SetNumberField(TEXT("stepsTotal"), Steps.Num());
	Report->SetNumberField(TEXT("seconds"), FPlatformTime::Seconds() - RunStart);
	TArray<TSharedPtr<FJsonValue>> StepValues;
	for (const FStepResult& Result : Results)
	{
		TSharedRef<FJsonObject> Entry = MakeShared<FJsonObject>();
		Entry->SetStringField(TEXT("name"), Result.Name);
		Entry->SetBoolField(TEXT("passed"), Result.bPassed);
		Entry->SetNumberField(TEXT("seconds"), Result.Seconds);
		Entry->SetStringField(TEXT("note"), Result.Note);
		StepValues.Add(MakeShared<FJsonValueObject>(Entry));
	}
	Report->SetArrayField(TEXT("steps"), StepValues);
	TArray<TSharedPtr<FJsonValue>> Messages;
	for (const FString& Message : GetGameInstance()->GetSubsystem<UMeridianFeedbackSubsystem>()->GetHistory())
	{
		Messages.Add(MakeShared<FJsonValueString>(Message));
	}
	Report->SetArrayField(TEXT("feedbackMessages"), Messages);

	const UMeridianAudioSubsystem* AudioSystem = GetGameInstance()->GetSubsystem<UMeridianAudioSubsystem>();
	TSharedRef<FJsonObject> AudioReport = MakeShared<FJsonObject>();
	AudioReport->SetBoolField(TEXT("audioDevice"), AudioSystem->HasAudioDevice());
	AudioReport->SetStringField(TEXT("state"), AudioSystem->GetCurrentStateId().ToString());
	TArray<TSharedPtr<FJsonValue>> Layers;
	for (const FMeridianAudioLayerStatus& Layer : AudioSystem->GetLayerStatus())
	{
		Layers.Add(MakeShared<FJsonValueString>(FString::Printf(TEXT("%s gain=%.3f applied=%.3f serial=%d component=%d playing=%d"),
			*Layer.LayerId.ToString(), Layer.Gain, Layer.AppliedVolume, Layer.PlaybackSerial, Layer.bHasAudioComponent ? 1 : 0, Layer.bComponentPlaying ? 1 : 0)));
	}
	AudioReport->SetArrayField(TEXT("layers"), Layers);
	TArray<TSharedPtr<FJsonValue>> Cues;
	for (const FName& Cue : AudioSystem->GetOneShotHistory())
	{
		Cues.Add(MakeShared<FJsonValueString>(Cue.ToString()));
	}
	AudioReport->SetArrayField(TEXT("oneShots"), Cues);
	Report->SetObjectField(TEXT("audio"), AudioReport);

	FString Json;
	const TSharedRef<TJsonWriter<>> Writer = TJsonWriterFactory<>::Create(&Json);
	FJsonSerializer::Serialize(Report, Writer);
	FString ReportPath = FPaths::ProjectSavedDir() / TEXT("Autoplay/report.json");
	FParse::Value(FCommandLine::Get(), TEXT("MeridianAutoplayReport="), ReportPath);
	FFileHelper::SaveStringToFile(Json, *ReportPath, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);

	UE_LOG(LogMeridian, Display, TEXT("Autoplay %s: %d/%d steps passed (%s). Report: %s"), bPassed ? TEXT("PASSED") : TEXT("FAILED"),
		PassedCount, Steps.Num(), *Reason, *ReportPath);
	FPlatformMisc::RequestExitWithStatus(false, bPassed ? 0 : 1);
}
