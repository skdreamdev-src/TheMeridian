#include "Game/MeridianAutoplaySubsystem.h"
#include "Ability/MeridianAbilityComponent.h"
#include "Audio/MeridianAudioSubsystem.h"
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
	const FVector TargetLocation = Target->GetActorLocation();
	FVector Direction = (TargetLocation - Player->GetActorLocation()).GetSafeNormal2D();
	if (Direction.IsNearlyZero())
	{
		Direction = FVector::ForwardVector;
	}
	FVector Stand = TargetLocation - Direction * 170.0f;

	// Put the feet on the floor below the stand point.
	FCollisionQueryParams Params(SCENE_QUERY_STAT(MeridianAutoplayFloor), false, Player);
	Params.AddIgnoredActor(Target);
	FHitResult Hit;
	if (GetGameWorld()->LineTraceSingleByChannel(Hit, Stand + FVector(0, 0, 400), Stand - FVector(0, 0, 2000), ECC_Visibility, Params))
	{
		Stand.Z = Hit.ImpactPoint.Z + 100.0f;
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
		FStep Wait;
		Wait.Name = TEXT("Wait out the Memory Vision cooldown");
		Wait.Run = [](double Elapsed, FString&) { return Elapsed > 2.3 ? EStatus::Passed : EStatus::Running; };
		Steps.Add(Wait);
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
