#include "Game/MeridianAutoplaySubsystem.h"
#include "Ability/MeridianAbilityComponent.h"
#include "Audio/MeridianAudioSubsystem.h"
#include "Dive/MeridianDiveActors.h"
#include "Dream/MeridianDreamActors.h"
#include "Dream/MeridianGravityRoom.h"
#include "Game/MeridianControls.h"
#include "Game/MeridianInputConfig.h"
#include "Ability/MeridianAbilityDefinition.h"
#include "Components/CapsuleComponent.h"
#include "Train/MeridianTrainTypes.h"
#include "Vehicle/MeridianVehicle.h"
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
#include "Game/MeridianPlayerController.h"
#include "Game/MeridianDialogueSubsystem.h"
#include "Game/MeridianFeedbackSubsystem.h"
#include "Game/MeridianFrontEndSubsystem.h"
#include "Kismet/GameplayStatics.h"
#include "UI/MeridianMenuSubsystem.h"
#include "UI/MeridianCredits.h"
#include "UnrealClient.h"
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
	constexpr double AutoplayRunTimeout = 3600.0; // real seconds: only a safety net (step timeouts count game time)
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
	FParse::Value(FCommandLine::Get(), TEXT("MeridianCapture="), CaptureDir);
	if (IsCapturing())
	{
		CaptureDir = FPaths::ConvertRelativePathToFull(CaptureDir);
		UE_LOG(LogMeridian, Display, TEXT("Autoplay: capturing evidence to %s"), *CaptureDir);
	}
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
// Evidence capture

namespace
{
	/** Steps whose passing moment is kept as a still (a fragment of the step name). */
	const TCHAR* const CaptureStills[] = {
		TEXT("Main menu at launch"), TEXT("Portal travel: Echoes loaded"), TEXT("Memory Vision at the sealing anchor"), TEXT("The archive wing's exhibit"),
		TEXT("Portal travel: Last Signal loaded"), TEXT("Signal Hijack the tower door node"), TEXT("Portal travel: the House loaded"),
		TEXT("Spatial Echo again"), TEXT("Portal travel: Wild Earth loaded"), TEXT("Inspect the blocked corridor"), TEXT("Portal travel: Deep Blue loaded"),
		TEXT("Swim up and in through the chamber doorway"), TEXT("Read the carved mural"), TEXT("wakes the canyon hunter"), TEXT("Light: pull the lure lever"),
		TEXT("Board the submersible"), TEXT("throttle into the canyon's north wall"), TEXT("Vehicle assist on: the submersible"),
		TEXT("Portal travel: the rail yard loaded"), TEXT("lever puts you in the locomotive cab"), TEXT("full power into the curve"),
		TEXT("Drive on carefully"), TEXT("Portal travel: the floating archipelago loaded"), TEXT("Turn gravity in the ring"), TEXT("Step onto the floor plate"),
		TEXT("Walk the ceiling upside down"), TEXT("Run the trial"), TEXT("walk toward the buried anchor"), TEXT("Turn time at the vault lens"),
		TEXT("Portal travel: the fern floodplain loaded"), TEXT("Field Study on the Brachiosaurus"), TEXT("Walk up close to the Stegosaurus"),
		TEXT("Field Study on the Spinosaurus"), TEXT("Field Study on the small dromaeosaur"), TEXT("The chase: seen far off"),
		TEXT("The pursuit: seen in the family wing"), TEXT("The epilogue reflects this playthrough"),
		TEXT("Field Book: the Tab / View key opens the journal"), TEXT("Field Book map:"), TEXT("Field Book hub console:"),
		TEXT("Field Book inventory in Echoes"), TEXT("The navigation table opens the Field Book"), TEXT("Field Book train page aboard"),
		TEXT("Memory Vision on the tablet"), TEXT("Play the hidden broadcast"), TEXT("Touch the sideboard"), TEXT("Walk up to a plover nest"),
		TEXT("File the specimen log"), TEXT("Bring it back to Ilya"), TEXT("The third sketch, in the Mirror City"), TEXT("Compare the layers"),
		TEXT("The last expedition cache"), TEXT("Build the repeater on the platform"), TEXT("Wind the gallery clock"), TEXT("Log the restoration"),
		TEXT("Fit the spare dive plane"), TEXT("Thaw on the Balanced plan"), TEXT("Read the ash drift"),
	};

	/** Sequences recorded as video: a step-name fragment and the clip it belongs to. */
	const TPair<const TCHAR*, const TCHAR*> CaptureClips[] = {
		{ TEXT("Kick off the settlement floor"), TEXT("01_swimming") },
		{ TEXT("Swim up and in through the chamber doorway"), TEXT("01_swimming") },
		{ TEXT("Vehicle assist on: the submersible"), TEXT("02_submersible") },
		{ TEXT("full power into the curve"), TEXT("03_train") },
		{ TEXT("Step onto the floor plate"), TEXT("04_real_gravity") },
		{ TEXT("Walk the ceiling upside down"), TEXT("04_real_gravity") },
		{ TEXT("The pursuit: seen in the family wing"), TEXT("05_house_pursuit") },
		{ TEXT("The chase: seen far off"), TEXT("06_guardian_chase") },
	};

	FString CaptureSlug(const FString& Text)
	{
		FString Slug;
		for (const TCHAR Ch : Text.Left(48))
		{
			Slug.AppendChar(FChar::IsAlnum(Ch) ? FChar::ToLower(Ch) : TEXT('_'));
		}
		while (Slug.ReplaceInline(TEXT("__"), TEXT("_")) > 0) {}
		return Slug;
	}
}

void UMeridianAutoplaySubsystem::CaptureNow(const FString& Name)
{
	if (!IsCapturing())
	{
		return;
	}
	const FString File = CaptureDir / TEXT("stills") / FString::Printf(TEXT("%03d_%s.png"), StepIndex, *CaptureSlug(Name));
	FScreenshotRequest::RequestScreenshot(File, /*bShowUI*/ true, /*bAddFilenameSuffix*/ false);
	Captions.Emplace(File, Name);
}

void UMeridianAutoplaySubsystem::TickCapture(const FStep& Step, float GameDelta, bool bPassed)
{
	if (!IsCapturing())
	{
		return;
	}
	CaptureClock += GameDelta;
	for (const TPair<const TCHAR*, const TCHAR*>& Clip : CaptureClips)
	{
		if (Step.Name.Contains(Clip.Key) && CaptureClock - LastCaptureFrame >= 0.125)
		{
			LastCaptureFrame = CaptureClock;
			int32& Frame = CaptureFrames.FindOrAdd(Clip.Value);
			const FString File = CaptureDir / TEXT("video") / Clip.Value / FString::Printf(TEXT("frame_%05d.png"), Frame++);
			FScreenshotRequest::RequestScreenshot(File, /*bShowUI*/ true, /*bAddFilenameSuffix*/ false);
			break;
		}
	}
	if (bPassed)
	{
		for (const TCHAR* Fragment : CaptureStills)
		{
			if (Step.Name.Contains(Fragment))
			{
				CaptureNow(Step.Name);
				break;
			}
		}
	}
}

// ---------------------------------------------------------------------------------------------
// The playthrough

void UMeridianAutoplaySubsystem::BuildSteps()
{
	using EStatus = EStepStatus;

	// Stand at Tag, then (after the camera settles) run Do, then wait for Check. If Do found nothing in focus (an animal
	// walking between the player and the target, found on a rendered run at the river crossing), stand again and retry,
	// as a player would: a press with nothing in focus does nothing, so a retry never doubles an action.
	auto Act = [this](const FString& Name, const TCHAR* Tag, TFunction<void(FString&)> Do, TFunction<bool()> Check, float Timeout = 15.0f)
	{
		TSharedRef<int32> Phase = MakeShared<int32>(0);
		TSharedRef<double> PhaseStart = MakeShared<double>(0.0);
		TSharedRef<int32> Retries = MakeShared<int32>(0);
		TSharedRef<bool> bNothingInFocus = MakeShared<bool>(false);
		FStep Step;
		Step.Name = Name;
		Step.TimeoutSeconds = Timeout;
		Step.Run = [this, Phase, PhaseStart, Retries, bNothingInFocus, Tag, Do, Check](double Elapsed, FString& Note) -> EStatus
		{
			if (*Phase == 0)
			{
				if (Tag && !StandFacing(Tag, Note))
				{
					return EStatus::Running; // the map may still be streaming in; retry until timeout
				}
				*Phase = 1;
				*PhaseStart = Elapsed;
				return EStatus::Running;
			}
			if (*Phase == 1)
			{
				if (Elapsed - *PhaseStart < AutoplaySettleSeconds)
				{
					return EStatus::Running;
				}
				Do(Note);
				*bNothingInFocus = Note.Contains(TEXT("NoInteractionTarget"));
				*Phase = 2;
				*PhaseStart = Elapsed;
			}
			if (Check())
			{
				return EStatus::Passed;
			}
			if (*bNothingInFocus && *Retries < 5 && Elapsed - *PhaseStart > 1.0)
			{
				++*Retries;
				*Phase = 0;
				Note += FString::Printf(TEXT(" (nothing in focus: standing again, retry %d)"), *Retries);
			}
			return EStatus::Running;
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
	// Talks through the running dialogue, picking ChoiceId at its question, then checks the outcome.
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
	// A room-state piece is shown (its changed state is visible).
	auto Shown = [this](const TCHAR* Tag) { const AMeridianRoomStateActor* Piece = Cast<AMeridianRoomStateActor>(FindTagged(Tag)); return Piece && Piece->Mesh && Piece->Mesh->IsVisible(); };
	// Walks the real character (movement input, real collision) through Waypoints; fails at once if it drops below MinZ.
	auto WalkTo = [this](const FString& Name, TArray<FVector> Waypoints, float MinZ, TFunction<bool()> Check)
	{
		TSharedRef<int32> Next = MakeShared<int32>(0);
		FStep Step;
		Step.Name = Name;
		Step.TimeoutSeconds = 30.0f;
		Step.Run = [this, Waypoints, MinZ, Check, Next](double, FString& Note) -> EStepStatus
		{
			AMeridianCharacter* Player = GetPlayer();
			if (!Player)
			{
				return EStepStatus::Running;
			}
			const FVector Where = Player->GetActorLocation();
			Note = FString::Printf(TEXT("at (%.0f, %.0f, %.0f), waypoint %d of %d"), Where.X, Where.Y, Where.Z, *Next, Waypoints.Num());
			if (Where.Z < MinZ)
			{
				Note += TEXT(" - fell");
				return EStepStatus::Failed;
			}
			if (*Next < Waypoints.Num())
			{
				const FVector Target = Waypoints[*Next];
				if (FVector::Dist2D(Where, Target) < 50.0f)
				{
					++*Next;
					return EStepStatus::Running;
				}
				Player->AddMovementInput((Target - Where).GetSafeNormal2D(), 1.0f);
				return EStepStatus::Running;
			}
			Player->GetCharacterMovement()->StopMovementImmediately();
			return Check() ? EStepStatus::Passed : EStepStatus::Running;
		};
		return Step;
	};
	auto ChoiceFlag = [Profile](const TCHAR* Key) { const FName* Value = Profile()->Narrative.ChoiceFlags.Find(Key); return Value ? *Value : NAME_None; };
	// Talks to the Station Keeper: Expected must be offered and Forbidden must not; picks Expected and finishes.
	auto AskKeeper = [this, Dialogue](const FString& Name, FName Expected, TArray<FName> Forbidden, TFunction<bool()> Check)
	{
		FStep Step;
		Step.Name = Name;
		Step.Run = [Dialogue, Expected, Forbidden, Check](double, FString& Note) -> EStepStatus
		{
			UMeridianDialogueSubsystem* Talk = Dialogue();
			const TArray<FName> Choices = Talk->IsRunning() ? Talk->GetAvailableChoices() : TArray<FName>();
			if (Talk->IsRunning() && Choices.Num() == 0)
			{
				Talk->Advance();
				return EStepStatus::Running;
			}
			if (Talk->IsRunning())
			{
				for (const FName& Hidden : Forbidden)
				{
					if (Choices.Contains(Hidden))
					{
						Note = FString::Printf(TEXT("%s should not be offered"), *Hidden.ToString());
						return EStepStatus::Failed;
					}
				}
				Note = Talk->Choose(Expected).ToString();
				return Choices.Contains(Expected) ? EStepStatus::Running : EStepStatus::Failed;
			}
			return Check() ? EStepStatus::Passed : EStepStatus::Failed;
		};
		return Step;
	};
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
	auto Book = [this]() { return GetGameInstance()->GetSubsystem<UMeridianFieldBookSubsystem>(); };
	// A Field Book step (decision 0021): Do runs once; then the page must hold for three frames (laid out for a still) and pass Check.
	auto BookStep = [](const FString& Name, TFunction<void(FString&)> Do, TFunction<bool(FString&)> Check)
	{
		TSharedRef<int32> Frames = MakeShared<int32>(-1);
		FStep Step;
		Step.Name = Name;
		Step.Run = [Frames, Do, Check](double, FString& Note) -> EStepStatus
		{
			if (*Frames < 0)
			{
				Do(Note);
				*Frames = 0;
				return EStepStatus::Running;
			}
			return Check(Note) && ++*Frames >= 3 ? EStepStatus::Passed : EStepStatus::Running;
		};
		return Step;
	};
	auto BookOpenOn = [Menu, Paused](EMeridianFieldBookTab Tab) { return Menu()->GetScreen() == EMeridianMenuScreen::FieldBook && Menu()->GetFieldBookTab() == Tab && Paused(); };

	// --- Main menu ---
	{
		FStep Step;
		Step.Name = TEXT("Main menu at launch, in the latest save's settings; Continue offered for the save in slot 1");
		Step.TimeoutSeconds = 60.0f;
		Step.Run = [this, FrontEnd, Menu](double, FString& Note) -> EStatus
		{
			if (!IsMapLoaded(TEXT("L_MainMenu")) || Menu()->GetScreen() != EMeridianMenuScreen::Main)
			{
				return EStatus::Running;
			}
			// The menu took the most recent save's settings (a previous run's text size and music level).
			const int32 Latest = FrontEnd()->FindLatestSlot();
			FMeridianSaveData LatestSave;
			bool bBackup = false;
			const bool bAdopted = Latest == INDEX_NONE
				|| (UMeridianSaveSubsystem::ReadProfileFromSlots(FrontEnd()->GetSlotProfileId(Latest), LatestSave, bBackup).IsOk()
					&& FMath::IsNearlyEqual(LatestSave.Settings.Accessibility.TextScale, FrontEnd()->GetSettings().Accessibility.TextScale)
					&& FMath::IsNearlyEqual(LatestSave.Settings.Audio.MusicVolume, FrontEnd()->GetSettings().Audio.MusicVolume));
			// The run plays in slot 1; slots 2 and 3 start empty (a run that stopped early may have left them).
			for (int32 Index = 1; Index < UMeridianFrontEndSubsystem::SlotCount; ++Index)
			{
				FrontEnd()->DeleteSlot(Index, /*bConfirmed*/ true);
			}
			FrontEnd()->SelectSlot(0);
			if (!FrontEnd()->HasSaveFiles())
			{
				FrontEnd()->PrepareNewGame(true); // first run on this machine: make the save the menu should offer
			}
			FText Summary;
			const bool bContinue = FrontEnd()->GetContinueInfo(Summary);
			Note = FString::Printf(TEXT("continue=%d '%s' widget=%d launch text=%.2f music=%.2f (latest slot %d)"), bContinue ? 1 : 0, *Summary.ToString(),
				Menu()->IsWidgetOnScreen() ? 1 : 0, FrontEnd()->GetSettings().Accessibility.TextScale, FrontEnd()->GetSettings().Audio.MusicVolume, Latest + 1);
			return bContinue && bAdopted && Summary.ToString().StartsWith(TEXT("Slot 1")) ? EStatus::Passed : EStatus::Failed;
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

	// --- The Field Book (decision 0021): opened with its key, every page, closed with its key ---
	Steps.Add(BookStep(TEXT("Field Book: the Tab / View key opens the journal and pauses; reading it does the optional journal review"),
		[Menu](FString&) { Menu()->ToggleFieldBook(); },
		[this, Book, BookOpenOn](FString& Note)
		{
			const TArray<FKey> Keys = UMeridianInputConfig::Get()->KeysFor(UMeridianInputConfig::Get()->FieldBook);
			const FMeridianJournalView Journal = Book()->GetJournal();
			const FMeridianJournalQuest* Prologue = Journal.Active.FindByPredicate([](const FMeridianJournalQuest& Quest) { return Quest.QuestId == FName(TEXT("Quest.W00.StationBetween")); });
			Note = FString::Printf(TEXT("keys=%d open=%d active=%d objectives=%d review=%d"), Keys.Num(), BookOpenOn(EMeridianFieldBookTab::Journal) ? 1 : 0,
				Journal.Active.Num(), Prologue ? Prologue->Objectives.Num() : -1, ObjectiveDone(TEXT("Quest.W00.StationBetween"), TEXT("ReviewJournal")) ? 1 : 0);
			return Keys.Contains(EKeys::Tab) && Keys.Contains(EKeys::Gamepad_Special_Left) && BookOpenOn(EMeridianFieldBookTab::Journal)
				&& ObjectiveDone(TEXT("Quest.W00.StationBetween"), TEXT("ReviewJournal")) && Prologue && Prologue->bTracked && !Prologue->Summary.IsEmpty()
				&& Prologue->Objectives.Num() == 3;
		}));
	Steps.Add(BookStep(TEXT("Field Book map: north-up sketch, nearby landmarks found, the open objective marked with a direction"),
		[Menu](FString&) { Menu()->HandleFieldBookKey(EKeys::Three); },
		[Book, BookOpenOn](FString& Note)
		{
			const FMeridianMapView Map = Book()->GetMap();
			const int32 Objectives = Map.Markers.FilterByPredicate([](const FMeridianMapMarker& Marker) { return Marker.Kind == EMeridianMapMarkerKind::Objective; }).Num();
			const FString First = Map.Directions.Num() > 0 ? Map.Directions[0].ToString() : FString();
			Note = FString::Printf(TEXT("markers=%d objectives=%d found=%d of %d first='%s'"), Map.Markers.Num(), Objectives, Map.Discovered, Map.Landmarks, *First);
			return BookOpenOn(EMeridianFieldBookTab::Map) && Objectives >= 1 && First.StartsWith(TEXT("Restore Power Path: ")) && First.Contains(TEXT(" m "))
				&& Map.Discovered >= 1 && Map.Discovered <= Map.Landmarks;
		}));
	Steps.Add(BookStep(TEXT("Field Book train page before there is a train: it says where the train waits"),
		[Menu](FString&) { Menu()->HandleFieldBookKey(EKeys::Gamepad_RightShoulder); },
		[Book, BookOpenOn](FString&) { return BookOpenOn(EMeridianFieldBookTab::Train) && !Book()->GetTrain().bUnlocked; }));
	Steps.Add(BookStep(TEXT("Field Book hub console: every route with its state, the station log"),
		[Menu](FString&) { Menu()->HandleFieldBookKey(EKeys::Gamepad_RightShoulder); },
		[Book, BookOpenOn](FString& Note)
		{
			const FMeridianConsoleView Console = Book()->GetConsole();
			Note = FString::Printf(TEXT("routes=%d leads=%d status=%d"), Console.Routes.Num(), Console.Leads.Num(), Console.Status.Num());
			return BookOpenOn(EMeridianFieldBookTab::Console) && Console.Routes.Num() == 9 && Console.Routes[0].bHere && Console.Routes[1].bOpen
				&& !Console.Routes[2].bOpen && Console.Routes[2].Status.ToString().StartsWith(TEXT("Locked.")) && Console.Status.Num() == 9;
		}));
	Steps.Add(BookStep(TEXT("Field Book pages turn both ways (LB wraps back, 2 jumps to the inventory)"),
		[Menu](FString&) { Menu()->HandleFieldBookKey(EKeys::Gamepad_RightShoulder); Menu()->HandleFieldBookKey(EKeys::Gamepad_LeftShoulder); Menu()->HandleFieldBookKey(EKeys::Two); },
		[Book, BookOpenOn](FString& Note)
		{
			const FMeridianInventoryView Items = Book()->GetInventory(FMeridianInventoryFilter());
			Note = FString::Printf(TEXT("items=%d at storage=%d"), Items.UnfilteredCount, Items.bAtStorage ? 1 : 0);
			return BookOpenOn(EMeridianFieldBookTab::Inventory) && Items.UnfilteredCount == 0 && Items.bAtStorage;
		}));
	Steps.Add(BookStep(TEXT("Field Book: its key closes it and the game resumes"),
		[Menu](FString&) { Menu()->HandleFieldBookKey(EKeys::Tab); },
		[Menu, Paused](FString&) { return Menu()->GetScreen() == EMeridianMenuScreen::None && !Paused(); }));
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
	{
		FStep Step;
		Step.Name = TEXT("Prompts name the player's own keys: Memory Vision's hint says [Q]; on a gamepad the prompts say Y and View");
		Step.Run = [this](double, FString& Note) -> EStatus
		{
			AMeridianPlayerController* Controller = GetGameWorld() ? Cast<AMeridianPlayerController>(GetGameWorld()->GetFirstPlayerController()) : nullptr;
			if (!Controller)
			{
				return EStatus::Running;
			}
			const bool bKeyboard = SawMessage(TEXT("Use it at a memory anchor [Q].")) && !SawMessage(TEXT("[Ability]"));
			Controller->SetUsingGamepad(true);
			const FString Pad = MeridianControls::PromptFor(Controller, TEXT("Ability")).ToString();
			const FString PadBook = MeridianControls::PromptFor(Controller, TEXT("FieldBook")).ToString();
			Controller->SetUsingGamepad(false);
			const FString Keys = MeridianControls::PromptFor(Controller, TEXT("Ability")).ToString();
			Note = FString::Printf(TEXT("hint=%d pad='%s' padBook='%s' keys='%s'"), bKeyboard ? 1 : 0, *Pad, *PadBook, *Keys);
			return bKeyboard && Pad == TEXT("Y") && PadBook == TEXT("View") && Keys == TEXT("Q") ? EStatus::Passed : EStatus::Failed;
		};
		Steps.Add(Step);
	}
	Steps.Add(Act(TEXT("Find the survey camp (side quest starts)"), TEXT("SurveyCamp"), Interact,
		[this]() { return ObjectiveDone(TEXT("Quest.W01.MissingSurveyNotes"), TEXT("FindSurveyCamp")); }));
	Steps.Add(Act(TEXT("Take the survey notes (side quest complete)"), TEXT("SurveyNotes"), Interact,
		[this, Profile]() { return QuestDone(TEXT("Quest.W01.MissingSurveyNotes")) && MeridianInventory::GetQuantity(Profile()->Player.Inventory.Carried, TEXT("Item.SurveyNotes.W01")) == 1; }));
	Steps.Add(BookStep(TEXT("Field Book inventory in Echoes: the survey notes in words; category filter and search; places walked past are on the map"),
		[Menu](FString&) { Menu()->ShowFieldBook(EMeridianFieldBookTab::Inventory); },
		[Book, BookOpenOn, Profile](FString& Note)
		{
			const FMeridianInventoryView All = Book()->GetInventory(FMeridianInventoryFilter());
			FMeridianInventoryFilter Evidence;
			Evidence.Category = EMeridianItemCategory::QuestEvidence;
			FMeridianInventoryFilter KeyItems;
			KeyItems.Category = EMeridianItemCategory::KeyCredential;
			FMeridianInventoryFilter Search;
			Search.Search = TEXT("survey");
			const bool bNotes = All.Carried.ContainsByPredicate([](const FMeridianInventoryRow& Row) { return Row.Name.ToString() == TEXT("Survey Notes") && !Row.Description.IsEmpty(); });
			const bool bFound = Profile()->WorldProgress.DiscoveredPointIds.Contains(FName(TEXT("W01.OuterEntrance")));
			Note = FString::Printf(TEXT("notes=%d storage=%d evidence=%d keys=%d search=%d found=%d"), bNotes ? 1 : 0, All.bAtStorage ? 1 : 0,
				Book()->GetInventory(Evidence).Carried.Num(), Book()->GetInventory(KeyItems).Carried.Num(), Book()->GetInventory(Search).Carried.Num(), bFound ? 1 : 0);
			return BookOpenOn(EMeridianFieldBookTab::Inventory) && bNotes && !All.bAtStorage && Book()->GetInventory(Evidence).Carried.Num() == 1
				&& Book()->GetInventory(KeyItems).Carried.Num() == 0 && Book()->GetInventory(Search).Carried.Num() == 1 && bFound;
		}));
	Steps.Add(BookStep(TEXT("Storing away from the Meridian is refused, in words (nothing moves)"),
		[Menu](FString&) { Menu()->FieldBookMoveItem(TEXT("Item.SurveyNotes.W01"), /*bStore*/ true); },
		[Menu, Profile](FString& Note)
		{
			Note = Menu()->GetStatusText().ToString();
			return Note.Contains(TEXT("in the Meridian")) && MeridianInventory::GetQuantity(Profile()->Player.Inventory.Carried, TEXT("Item.SurveyNotes.W01")) == 1
				&& MeridianInventory::GetQuantity(Profile()->Player.Inventory.Stored, TEXT("Item.SurveyNotes.W01")) == 0;
		}));
	Steps.Add(BookStep(TEXT("Tracking a finished quest is refused; the tracked quest stays"),
		[Menu](FString&) { Menu()->FieldBookTrack(TEXT("Quest.W01.MissingSurveyNotes")); },
		[Menu, Profile](FString& Note)
		{
			Note = Menu()->GetStatusText().ToString();
			return Note.Contains(TEXT("Only an active quest")) && Profile()->WorldProgress.TrackedQuestId == FName(TEXT("Quest.W01.FloodedArchive"));
		}));
	Steps.Add(BookStep(TEXT("Field Book: Escape closes it and the game resumes"),
		[Menu](FString&) { Menu()->GoBack(); },
		[Menu, Paused](FString&) { return Menu()->GetScreen() == EMeridianMenuScreen::None && !Paused(); }));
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
	Steps.Add(TalkThrough(TEXT("The archive floods again: protect the star plate (the chapter's outcome choice)"), TEXT("ExtractArtifact"),
		[ChoiceFlag]() { return ChoiceFlag(TEXT("Choice.W01.ArchivePriority")) == FName(TEXT("Extracted")); }));
	// Side mission (decision 0022): Artifact Provenance. The plinth refuses until the tablet's past is read.
	Steps.Add(Act(TEXT("A carved tablet out of place on the terrace (Artifact Provenance starts)"), TEXT("ProvenanceTablet"), Interact,
		[this]() { return ObjectiveDone(TEXT("Quest.W01.ArtifactProvenance"), TEXT("FindTheTablet")); }));
	Steps.Add(Act(TEXT("The empty plinth: not yet, nothing known about the tablet"), TEXT("ProvenancePlinth"), Interact,
		[this]() { return SawMessage(TEXT("tablet-shaped mark")) && !ObjectiveDone(TEXT("Quest.W01.ArtifactProvenance"), TEXT("ReturnItToItsPlinth")); }));
	Steps.Add(WaitForCooldown(TEXT("Wait out the Memory Vision cooldown (provenance)"), MeridianTags::Ability_MemoryVision));
	{
		// Pressing the ability while a vision is still running ends that vision instead of starting a new one.
		FStep Step;
		Step.Name = TEXT("The earlier memory has ended (a press now starts a new vision rather than ending the old one)");
		Step.TimeoutSeconds = 30.0f;
		Step.Run = [this](double, FString&) -> EStatus
		{
			return GetPlayer() && !GetPlayer()->Abilities->IsAbilityActive(MeridianTags::Ability_MemoryVision) ? EStatus::Passed : EStatus::Running;
		};
		Steps.Add(Step);
	}
	Steps.Add(Act(TEXT("Memory Vision on the tablet: carried up out of the archive as the water rose"), TEXT("ProvenanceTablet"), UseAbility,
		[this]() { return ObjectiveDone(TEXT("Quest.W01.ArtifactProvenance"), TEXT("ReadItsPast")) && SawMessage(TEXT("goes back down for the others")); }));
	Steps.Add(Act(TEXT("Return the tablet to its plinth (Artifact Provenance complete)"), TEXT("ProvenancePlinth"), Interact,
		[this, Profile]() { return QuestDone(TEXT("Quest.W01.ArtifactProvenance")) && Profile()->Journal.EvidenceIds.Contains(FName(TEXT("Evidence.W01.TabletProvenance"))); }));
	// Side mission (decision 0024): Expedition Caches, the absent team's story.
	Steps.Add(Act(TEXT("The last expedition cache, under the instrument (Expedition Caches start)"), TEXT("CacheObservatory"), Interact,
		[this]() { return ObjectiveDone(TEXT("Quest.W01.ExpeditionCaches"), TEXT("FindTheLastCache")); }));
	Steps.Add(Act(TEXT("The cache on the survey ledge"), TEXT("CacheLedge"), Interact,
		[this]() { return ObjectiveDone(TEXT("Quest.W01.ExpeditionCaches"), TEXT("FindTheSecondCache")); }));
	Steps.Add(Act(TEXT("The first cache, by the canopy approach (Expedition Caches complete)"), TEXT("CacheCanopy"), Interact,
		[this, Profile]() { return QuestDone(TEXT("Quest.W01.ExpeditionCaches")) && Profile()->Journal.EvidenceIds.Contains(FName(TEXT("Evidence.W01.AbsentTeam"))); }));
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
	Steps.Add(Act(TEXT("The navigation table opens the Field Book on the hub console: Last Signal is open and leads to its first mission"), TEXT("MapTable"), Interact,
		[Book, BookOpenOn]()
		{
			const FMeridianConsoleView Console = Book()->GetConsole();
			return BookOpenOn(EMeridianFieldBookTab::Console) && Console.Routes.Num() == 9 && Console.Routes[2].bOpen
				&& Console.Routes[1].Status.ToString().Contains(TEXT("4 of 4"))
				&& Console.Leads.ContainsByPredicate([](const FMeridianJournalLine& Lead) { return Lead.Detail.ToString().StartsWith(TEXT("Last Signal")); })
				&& Console.Rooms.ContainsByPredicate([](const FText& Room) { return Room.ToString() == TEXT("Archive Wing"); });
		}));
	Steps.Add(BookStep(TEXT("Field Book inventory in the Meridian: store the survey notes"),
		[Menu](FString&) { Menu()->SetFieldBookTab(EMeridianFieldBookTab::Inventory); Menu()->FieldBookMoveItem(TEXT("Item.SurveyNotes.W01"), /*bStore*/ true); },
		[Menu, Profile, BookOpenOn](FString& Note)
		{
			Note = Menu()->GetStatusText().ToString();
			return BookOpenOn(EMeridianFieldBookTab::Inventory) && Note.Contains(TEXT("Stored"))
				&& MeridianInventory::GetQuantity(Profile()->Player.Inventory.Carried, TEXT("Item.SurveyNotes.W01")) == 0
				&& MeridianInventory::GetQuantity(Profile()->Player.Inventory.Stored, TEXT("Item.SurveyNotes.W01")) == 1;
		}));
	Steps.Add(BookStep(TEXT("Field Book inventory in the Meridian: take the survey notes back"),
		[Menu](FString&) { Menu()->FieldBookMoveItem(TEXT("Item.SurveyNotes.W01"), /*bStore*/ false); },
		[Menu, Profile](FString& Note)
		{
			Note = Menu()->GetStatusText().ToString();
			return Note.Contains(TEXT("Taken")) && MeridianInventory::GetQuantity(Profile()->Player.Inventory.Carried, TEXT("Item.SurveyNotes.W01")) == 1
				&& MeridianInventory::GetQuantity(Profile()->Player.Inventory.Stored, TEXT("Item.SurveyNotes.W01")) == 0;
		}));
	Steps.Add(BookStep(TEXT("Field Book: View closes it and the game resumes"),
		[Menu](FString&) { Menu()->HandleFieldBookKey(EKeys::Gamepad_Special_Left); },
		[Menu, Paused](FString&) { return Menu()->GetScreen() == EMeridianMenuScreen::None && !Paused(); }));
	Steps.Add(Enter(TEXT("The archive wing's exhibit is the star plate (the other two outcomes are not shown)"), TEXT("ArchiveExhibitNoteExtracted"),
		[this, Shown]() { return SawMessage(TEXT("the star plate from the deep observatory")) && Shown(TEXT("ArchiveExhibitExtracted"))
			&& !Shown(TEXT("ArchiveExhibitPreserved")) && !Shown(TEXT("ArchiveExhibitStabilized")); }));
	Steps.Add(Act(TEXT("Station Keeper now discusses the archive"), TEXT("StationKeeper"), Interact, [this, Dialogue]() { return Dialogue()->IsRunning(); }));
	{
		FStep Step;
		Step.Name = TEXT("Dialogue: the Keeper's archive topic follows the star plate choice and records evidence");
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
				Note = FString::Printf(TEXT("%d choices"), Choices.Num());
				if (Choices.Contains(FName(TEXT("AskArchive"))) || Choices.Contains(FName(TEXT("AskArchivePreserved"))))
				{
					return EStatus::Failed;
				}
				return Talk->Choose(TEXT("AskArchiveExtracted")).IsOk() ? EStatus::Running : EStatus::Failed;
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
		Step.Name = TEXT("Walk into the checkpoint camera's view: readable warning, then detected, the alarm sting and alert music, returned to safe ground");
		Step.TimeoutSeconds = 15.0f;
		Step.Run = [this, Phase, bAlertMix, Detector, PlayerNear, Audio, PlayedCue](double, FString& Note) -> EStatus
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
				&& PlayedCue(TEXT("SW_Detected"))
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
	Steps.Add(TalkThrough(TEXT("The Signal Engineer asks where the power goes: light the market (lamps appear, no conduit)"), TEXT("PowerDistrict"),
		[ChoiceFlag, Shown]() { return ChoiceFlag(TEXT("Choice.W02.DistrictPower")) == FName(TEXT("Survivors")) && Shown(TEXT("MarketLampsNorth"))
			&& Shown(TEXT("MarketLampsSouth")) && Shown(TEXT("PlatformLamps")) && !Shown(TEXT("GateConduit")); }));
	// Side mission (decision 0022): Hidden Broadcast.
	Steps.Add(Act(TEXT("A code cache on the market roof, before there is a reason to open it"), TEXT("CodeCache"), Interact,
		[this]() { return SawMessage(TEXT("junctions you have not found")) && !ObjectiveDone(TEXT("Quest.W02.HiddenBroadcast"), TEXT("FindTheCodeCache")); }));
	Steps.Add(Act(TEXT("An old broadcast junction in the yard (Hidden Broadcast starts)"), TEXT("BroadcastJunction"), Interact,
		[this]() { return ObjectiveDone(TEXT("Quest.W02.HiddenBroadcast"), TEXT("FindTheJunction")); }));
	Steps.Add(Act(TEXT("The playback wants a code"), TEXT("BroadcastPlayback"), Interact,
		[this]() { return SawMessage(TEXT("The playback wants a code")) && !ObjectiveDone(TEXT("Quest.W02.HiddenBroadcast"), TEXT("PlayTheBroadcast")); }));
	Steps.Add(Act(TEXT("Take the junction's code from the roof cache"), TEXT("CodeCache"), Interact,
		[this]() { return ObjectiveDone(TEXT("Quest.W02.HiddenBroadcast"), TEXT("FindTheCodeCache")); }));
	Steps.Add(Act(TEXT("Play the hidden broadcast (Hidden Broadcast complete)"), TEXT("BroadcastPlayback"), Interact,
		[this, Profile]() { return QuestDone(TEXT("Quest.W02.HiddenBroadcast")) && Profile()->Journal.EvidenceIds.Contains(FName(TEXT("Evidence.W02.HiddenBroadcast"))); }));
	// Side mission (decision 0024): Drone Salvage.
	Steps.Add(Act(TEXT("Build a repeater with nothing salvaged: refused, and told what it needs"), TEXT("RepeaterBench"), Interact,
		[this]() { return SawMessage(TEXT("two drones' worth")) && !ObjectiveDone(TEXT("Quest.W02.DroneSalvage"), TEXT("BuildTheRepeater")); }));
	Steps.Add(Act(TEXT("Salvage the downed drone in the market (Drone Salvage starts)"), TEXT("DownedDroneMarket"), Interact,
		[this]() { return ObjectiveDone(TEXT("Quest.W02.DroneSalvage"), TEXT("SalvageTheMarketDrone")); }));
	Steps.Add(Act(TEXT("Salvage the downed drone in the yard"), TEXT("DownedDroneYard"), Interact,
		[this]() { return ObjectiveDone(TEXT("Quest.W02.DroneSalvage"), TEXT("SalvageTheYardDrone")); }));
	Steps.Add(Act(TEXT("Build the repeater on the platform (Drone Salvage complete)"), TEXT("RepeaterBench"), Interact,
		[this, Profile]() { return QuestDone(TEXT("Quest.W02.DroneSalvage")) && Profile()->Journal.EvidenceIds.Contains(FName(TEXT("Evidence.W02.DroneSalvage"))); }));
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
	Steps.Add(Enter(TEXT("The survivors' radio plays by the transit wing (no stabiliser over the gate)"), TEXT("SurvivorChannel"),
		[this, Shown]() { return SawMessage(TEXT("tonight's lamp rota")) && Shown(TEXT("SurvivorRadio")) && !Shown(TEXT("LastSignalGateStabiliser")); }));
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
	{
		// The pursuit (decision 0018 P2; reduced intensity is still on): seen in the family wing it gives chase, slower than
		// you walk; the way out is back through the hidden doorway into the library, which it never enters.
		TSharedRef<int32> Phase = MakeShared<int32>(0);
		TSharedRef<int32> AlertsBefore = MakeShared<int32>(0);
		TSharedRef<int32> EscapesBefore = MakeShared<int32>(0);
		FStep Step;
		Step.Name = TEXT("The pursuit: seen in the family wing it gives chase (reduced intensity: slower); run back through the hidden doorway into the library, where it never follows");
		Step.TimeoutSeconds = 75.0f;
		Step.Run = [this, Phase, AlertsBefore, EscapesBefore, Detector, PlayedCue](double, FString& Note) -> EStatus
		{
			AMeridianSecurityDetector* Presence = Detector(TEXT("Presence"));
			AMeridianCharacter* Player = GetPlayer();
			if (!Presence || !Player)
			{
				return EStatus::Running;
			}
			const FVector Where = Presence->GetActorLocation();
			Note = FString::Printf(TEXT("phase %d presence x %.0f state %d pursuing %d escapes %d alerts %d player x %.0f"), *Phase, Where.X,
				static_cast<int32>(Presence->GetDetectorState().State), Presence->IsPursuing() ? 1 : 0, Presence->GetEscapes(), Presence->GetAlertCount(),
				Player->GetActorLocation().X);
			if (*Phase == 0)
			{
				// Wait until it walks west through the middle of the wing, unaware; then stand a few metres ahead of it.
				if (Presence->GetActorForwardVector().X > -0.9f || Where.X < 4400.0f || Where.X > 4600.0f
					|| Presence->GetDetectorState().State != EMeridianAlertState::Unaware || Presence->IsPursuing())
				{
					return EStatus::Running;
				}
				*AlertsBefore = Presence->GetAlertCount();
				*EscapesBefore = Presence->GetEscapes();
				Player->GetCharacterMovement()->StopMovementImmediately();
				Player->SetActorLocation(FVector(Where.X - 560.0f, 0.0f, 110.0f), false, nullptr, ETeleportType::TeleportPhysics);
				*Phase = 1;
				return EStatus::Running;
			}
			if (*Phase == 1)
			{
				if (Presence->IsPursuing())
				{
					*Phase = 2;
				}
				return Presence->GetAlertCount() > *AlertsBefore ? EStatus::Failed : EStatus::Running; // caught before any chase: wrong
			}
			if (*Phase == 2)
			{
				const FVector Goal(3200.0f, 0.0f, 0.0f);
				if (Presence->IsPursuing() && FVector::Dist2D(Player->GetActorLocation(), Goal) > 50.0f)
				{
					Player->AddMovementInput((Goal - Player->GetActorLocation()).GetSafeNormal2D(), 1.0f); // real movement
					return EStatus::Running;
				}
				*Phase = 3;
			}
			return !Presence->IsPursuing() && Presence->GetEscapes() == *EscapesBefore + 1 && Presence->GetAlertCount() == *AlertsBefore
				&& SawMessage(TEXT("The footsteps start again, faster")) && SawMessage(TEXT("The footsteps stop at the library door"))
				&& PlayedCue(TEXT("SW_PresenceRush")) && Player->GetActorLocation().X < 3580.0f ? EStatus::Passed : EStatus::Running;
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
	Steps.Add(TalkThrough(TEXT("The occupant asks to be let go: release them (the House's outcome)"), TEXT("ReleaseOccupant"),
		[ChoiceFlag]() { return ChoiceFlag(TEXT("Choice.W03.MemoryThread")) == FName(TEXT("Released")); }));
	// Side mission (decision 0022): Object Histories.
	Steps.Add(Act(TEXT("Touch the coat stand: tickets for a train that left without it (Object Histories starts)"), TEXT("CoatStand"), Interact,
		[this]() { return ObjectiveDone(TEXT("Quest.W03.ObjectHistories"), TEXT("TouchTheCoatStand")); }));
	Steps.Add(Act(TEXT("Touch the reading lamp: a letter never finished"), TEXT("ReadingLamp"), Interact,
		[this]() { return ObjectiveDone(TEXT("Quest.W03.ObjectHistories"), TEXT("TouchTheReadingLamp")); }));
	Steps.Add(Act(TEXT("Touch the sideboard: the same evening (Object Histories complete)"), TEXT("Sideboard"), Interact,
		[this, Profile]() { return QuestDone(TEXT("Quest.W03.ObjectHistories")) && Profile()->Journal.EvidenceIds.Contains(FName(TEXT("Evidence.W03.ObjectHistories"))); }));
	// Side mission (decision 0024): the Clock Mechanism.
	Steps.Add(Act(TEXT("The gallery clock without its key: refused (the key is missing from its hook)"), TEXT("GalleryClock"), Interact,
		[this]() { return SawMessage(TEXT("winding key is missing")) && !ObjectiveDone(TEXT("Quest.W03.ClockMechanism"), TEXT("WindTheGalleryClock")); }));
	Steps.Add(Act(TEXT("Take the winding key from the library"), TEXT("WindingKey"), Interact,
		[this]() { return ObjectiveDone(TEXT("Quest.W03.ClockMechanism"), TEXT("FindTheWindingKey")); }));
	Steps.Add(Act(TEXT("Wind the gallery clock: it strikes five (the Clock Mechanism complete)"), TEXT("GalleryClock"), Interact,
		[this, Profile]() { return QuestDone(TEXT("Quest.W03.ClockMechanism")) && Profile()->Journal.EvidenceIds.Contains(FName(TEXT("Evidence.W03.ClockMechanism"))); }));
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
	Steps.Add(Act(TEXT("Talk to the Station Keeper after the House"), TEXT("StationKeeper"), Interact, [Dialogue]() { return Dialogue()->IsRunning(); }));
	Steps.Add(AskKeeper(TEXT("The Keeper asks about the House, and knows it was released"), TEXT("AskHouseReleased"), { TEXT("AskHousePreserved") },
		[Dialogue]() { return !Dialogue()->IsRunning(); }));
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
	// Ready (optional): wait for it before using the ability, as a player waits for a moving target to come into view.
	auto ObserveFrom = [this](const FString& Name, FVector Location, TFunction<FVector()> Target, TFunction<bool()> Check, TFunction<bool()> Ready = nullptr)
	{
		TSharedRef<int32> Phase = MakeShared<int32>(0);
		FStep Step;
		Step.Name = Name;
		Step.Run = [this, Phase, Location, Target, Check, Ready](double Elapsed, FString& Note) -> EStatus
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
				if (Elapsed < AutoplaySettleSeconds || (Ready && !Ready()))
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
	// Side mission (decision 0022): Nest Survey. Too close flushes the bird; the stakes are the respectful distance.
	Steps.Add(Enter(TEXT("Walk up to a plover nest: too close, the bird flushes (and the survey says why)"), TEXT("PloverNestTooClose"),
		[this]() { return SawMessage(TEXT("Too close: the plover flushes")); }));
	Steps.Add(Act(TEXT("File the survey with no counts: refused"), TEXT("NestSurveyBoard"), Interact,
		[this]() { return SawMessage(TEXT("needs both counts")) && !ObjectiveDone(TEXT("Quest.W04.NestSurvey"), TEXT("FileTheSurvey")); }));
	Steps.Add(Act(TEXT("Count from the first survey stake (Nest Survey starts)"), TEXT("SurveyStakeA"), Interact,
		[this]() { return ObjectiveDone(TEXT("Quest.W04.NestSurvey"), TEXT("CountFromFirstStake")); }));
	Steps.Add(Act(TEXT("Count from the second survey stake"), TEXT("SurveyStakeB"), Interact,
		[this]() { return ObjectiveDone(TEXT("Quest.W04.NestSurvey"), TEXT("CountFromSecondStake")); }));
	Steps.Add(Act(TEXT("File the nest survey (Nest Survey complete)"), TEXT("NestSurveyBoard"), Interact,
		[this, Profile]() { return QuestDone(TEXT("Quest.W04.NestSurvey")) && Profile()->Journal.EvidenceIds.Contains(FName(TEXT("Evidence.W04.NestSurvey"))); }));
	// Side mission (decision 0024): Habitat Restoration.
	Steps.Add(Act(TEXT("Plant a sapling on the west bank (Habitat Restoration starts)"), TEXT("PlantingSpotWest"), Interact,
		[this]() { return ObjectiveDone(TEXT("Quest.W04.HabitatRestoration"), TEXT("PlantTheFirstSapling")); }));
	Steps.Add(Act(TEXT("Log with one bank planted: refused"), TEXT("RestorationLog"), Interact,
		[this]() { return SawMessage(TEXT("needs both banks planted")) && !ObjectiveDone(TEXT("Quest.W04.HabitatRestoration"), TEXT("LogTheRestoration")); }));
	Steps.Add(Act(TEXT("Plant a sapling on the east bank"), TEXT("PlantingSpotEast"), Interact,
		[this]() { return ObjectiveDone(TEXT("Quest.W04.HabitatRestoration"), TEXT("PlantTheSecondSapling")); }));
	Steps.Add(Act(TEXT("Log the restoration at the station (Habitat Restoration complete)"), TEXT("RestorationLog"), Interact,
		[this, Profile]() { return QuestDone(TEXT("Quest.W04.HabitatRestoration")) && Profile()->Journal.EvidenceIds.Contains(FName(TEXT("Evidence.W04.HabitatRestoration"))); }));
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
	// Side mission (decision 0022): Specimen Log, on the reef by the air bell.
	Steps.Add(Act(TEXT("Log the coral fan (Specimen Log starts)"), TEXT("CoralFan"), Interact,
		[this]() { return ObjectiveDone(TEXT("Quest.W05.SpecimenLog"), TEXT("LogTheCoralFan")); }));
	Steps.Add(Act(TEXT("The reef slate wants both specimens"), TEXT("ReefSlate"), Interact,
		[this]() { return SawMessage(TEXT("room for two specimens")) && !ObjectiveDone(TEXT("Quest.W05.SpecimenLog"), TEXT("FileTheSpecimenLog")); }));
	Steps.Add(Act(TEXT("Log the tube-worm colony"), TEXT("TubeWorms"), Interact,
		[this]() { return ObjectiveDone(TEXT("Quest.W05.SpecimenLog"), TEXT("LogTheTubeWorms")); }));
	Steps.Add(Act(TEXT("File the specimen log at the reef slate (Specimen Log complete)"), TEXT("ReefSlate"), Interact,
		[this, Profile]() { return QuestDone(TEXT("Quest.W05.SpecimenLog")) && Profile()->Journal.EvidenceIds.Contains(FName(TEXT("Evidence.W05.SpecimenLog"))); }));
	Steps.Add(Act(TEXT("Top up at the air bell again"), TEXT("AirBell"), Interact,
		[Dive]() { return Dive()->GetState().OxygenSeconds >= Dive()->GetParams().MaxOxygenSeconds - 0.01f; }));
	// Side mission (decision 0024): Submersible Repair.
	Steps.Add(Act(TEXT("The submersible's bent dive plane, with no spare yet: refused"), TEXT("DivePlaneBracket"), Interact,
		[this]() { return SawMessage(TEXT("There is no spare here")) && !ObjectiveDone(TEXT("Quest.W05.SubmersibleRepair"), TEXT("FitTheDivePlane")); }));
	Steps.Add(Act(TEXT("Take the spare dive plane from the settlement stores"), TEXT("SpareDivePlane"), Interact,
		[this]() { return ObjectiveDone(TEXT("Quest.W05.SubmersibleRepair"), TEXT("FindTheSpareDivePlane")); }));
	Steps.Add(Act(TEXT("Fit the spare dive plane (Submersible Repair complete)"), TEXT("DivePlaneBracket"), Interact,
		[this, Profile]() { return QuestDone(TEXT("Quest.W05.SubmersibleRepair")) && Profile()->Journal.EvidenceIds.Contains(FName(TEXT("Evidence.W05.SubmersibleRepair"))); }));
	Steps.Add(Act(TEXT("Top up at the air bell after the repair"), TEXT("AirBell"), Interact,
		[Dive]() { return Dive()->GetState().OxygenSeconds >= Dive()->GetParams().MaxOxygenSeconds - 0.01f; }));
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

	// --- Swimming (decision 0018): kick off from the seabed, swim up into a chamber no diver in boots can reach, read it,
	// rise to the surface to breathe, and haul out at the dock edge. Real movement input throughout.
	auto SwimTo = [this](const FString& Name, TArray<FVector> Waypoints, TFunction<bool()> Check)
	{
		TSharedRef<int32> Next = MakeShared<int32>(0);
		FStep Step;
		Step.Name = Name;
		Step.TimeoutSeconds = 45.0f;
		Step.Run = [this, Waypoints, Check, Next](double, FString& Note) -> EStepStatus
		{
			AMeridianCharacter* Player = GetPlayer();
			if (!Player)
			{
				return EStepStatus::Running;
			}
			const FVector Where = Player->GetActorLocation();
			Note = FString::Printf(TEXT("at (%.0f, %.0f, %.0f) swimming=%d waypoint %d of %d"), Where.X, Where.Y, Where.Z, Player->IsSwimming() ? 1 : 0, *Next, Waypoints.Num());
			if (*Next < Waypoints.Num())
			{
				if (!Player->IsSwimming())
				{
					return Check() ? EStepStatus::Passed : EStepStatus::Failed; // left the water early: only fine if the goal is met
				}
				const FVector Target = Waypoints[*Next];
				if (FVector::Dist(Where, Target) < 60.0f)
				{
					++*Next;
					return EStepStatus::Running;
				}
				Player->AddMovementInput((Target - Where).GetSafeNormal(), 1.0f);
				return EStepStatus::Running;
			}
			return Check() ? EStepStatus::Passed : EStepStatus::Running;
		};
		return Step;
	};
	{
		TSharedRef<int32> Phase = MakeShared<int32>(0);
		TSharedRef<float> StartZ = MakeShared<float>(0.0f);
		FStep Step;
		Step.Name = TEXT("Kick off the settlement floor (Jump) and swim: the boots come off and the diver rises");
		Step.Run = [this, Phase, StartZ](double Elapsed, FString& Note) -> EStatus
		{
			AMeridianCharacter* Player = GetPlayer();
			if (!Player)
			{
				return EStatus::Running;
			}
			if (*Phase == 0)
			{
				Player->GetCharacterMovement()->StopMovementImmediately();
				Player->SetActorLocation(FVector(4400.0f, 1300.0f, -1400.0f), false, nullptr, ETeleportType::TeleportPhysics);
				*Phase = 1;
				return EStatus::Running;
			}
			if (*Phase == 1)
			{
				if (Elapsed < 0.5 || !Player->GetCharacterMovement()->IsMovingOnGround())
				{
					return EStatus::Running;
				}
				*StartZ = Player->GetActorLocation().Z;
				Note = Player->TryStartSwimming() ? TEXT("swimming") : TEXT("did not start");
				Player->SetVerticalInput(1.0f); // Jump held: rise
				*Phase = 2;
				return EStatus::Running;
			}
			const float Risen = Player->GetActorLocation().Z - *StartZ;
			Note = FString::Printf(TEXT("swimming=%d mode=%d risen=%.0f"), Player->IsSwimming() ? 1 : 0, static_cast<int32>(Player->GetCharacterMovement()->MovementMode), Risen);
			if (Player->IsSwimming() && Player->GetCharacterMovement()->MovementMode == MOVE_Flying && Risen > 150.0f && SawMessage(TEXT("You kick off and swim")))
			{
				Player->SetVerticalInput(0.0f);
				return EStatus::Passed;
			}
			return EStatus::Running;
		};
		Steps.Add(Step);
	}
	Steps.Add(SwimTo(TEXT("Swim up and in through the chamber doorway (real movement): the side quest starts"), { FVector(4400, 1450, -760), FVector(4400, 2000, -760) },
		[this]() { return ObjectiveDone(TEXT("Quest.W05.RuinChamber"), TEXT("ReachUpperChamber")) && SawMessage(TEXT("A chamber no diver in boots could reach")); }));
	{
		FStep Step;
		Step.Name = TEXT("Sink onto the chamber floor (Descend): the boots go down, walking again");
		Step.TimeoutSeconds = 15.0f;
		Step.Run = [this](double, FString& Note) -> EStatus
		{
			AMeridianCharacter* Player = GetPlayer();
			if (!Player)
			{
				return EStatus::Running;
			}
			if (Player->IsSwimming())
			{
				Player->SetVerticalInput(-1.0f);
			}
			const FVector Where = Player->GetActorLocation();
			Note = FString::Printf(TEXT("swimming=%d ground=%d z=%.0f"), Player->IsSwimming() ? 1 : 0, Player->GetCharacterMovement()->IsMovingOnGround() ? 1 : 0, Where.Z);
			return !Player->IsSwimming() && Player->GetCharacterMovement()->IsMovingOnGround() && Where.Z > -850.0f ? EStatus::Passed : EStatus::Running;
		};
		Steps.Add(Step);
	}
	Steps.Add(Act(TEXT("Read the carved mural (side quest complete)"), TEXT("ChamberMural"), Interact,
		[this, Profile]() { return QuestDone(TEXT("Quest.W05.RuinChamber")) && Profile()->Journal.EvidenceIds.Contains(FName(TEXT("Evidence.W05.ChamberMural"))); }));
	{
		TSharedRef<int32> Phase = MakeShared<int32>(0);
		FStep Step;
		Step.Name = TEXT("Low on air, rise to the surface: the head comes out, the suit breathes and refills");
		Step.TimeoutSeconds = 20.0f;
		Step.Run = [this, Phase, Dive](double, FString& Note) -> EStatus
		{
			AMeridianCharacter* Player = GetPlayer();
			if (!Player)
			{
				return EStatus::Running;
			}
			if (*Phase == 0)
			{
				Dive()->SetOxygenForTesting(40.0f);
				Note = Player->TryStartSwimming() ? TEXT("swimming") : TEXT("did not start");
				Player->SetVerticalInput(1.0f);
				*Phase = 1;
				return EStatus::Running;
			}
			const FMeridianDiveState& State = Dive()->GetState();
			Note = FString::Printf(TEXT("z=%.0f underwater=%d air=%.1f"), Player->GetActorLocation().Z, State.bUnderwater ? 1 : 0, State.OxygenSeconds);
			if (Player->IsSwimming() && Player->GetActorLocation().Z > -70.0f && !State.bUnderwater && State.OxygenSeconds > 45.0f)
			{
				Player->SetVerticalInput(0.0f);
				return EStatus::Passed;
			}
			return EStatus::Running;
		};
		Steps.Add(Step);
	}
	Steps.Add(SwimTo(TEXT("Swim to the dock along the surface and haul out at its edge (real movement)"), { FVector(1250, 450, -60), FVector(900, 450, -60) },
		[this]() { AMeridianCharacter* Player = GetPlayer(); return Player && !Player->IsSwimming() && Player->GetActorLocation().Z > 50.0f
			&& SawMessage(TEXT("You haul yourself out")); }));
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
	{
		// The ray's route runs behind the vault wall as seen from the post: pulse when it is in view (the sonar never sees
		// through walls), as a player would wait. Before, this passed only when the timing happened to be right.
		auto RayInView = [this]()
		{
			const AActor* Ray = FindTagged(TEXT("LanternRay"));
			const AMeridianCharacter* Player = GetPlayer();
			if (!Ray || !Player)
			{
				return false;
			}
			FCollisionQueryParams Query(SCENE_QUERY_STAT(MeridianAutoplayRayInView), false, Player);
			FHitResult Hit;
			return !GetGameWorld()->LineTraceSingleByChannel(Hit, Player->GetActorLocation() + FVector(0, 0, 60), Ray->GetActorLocation(), ECC_Visibility, Query)
				|| Hit.GetActor() == Ray;
		};
		FStep RayStep = ObserveFrom(TEXT("Echo Pulse finds the lantern ray once it swims into view: a moving creature that ignores you (5.2 complete)"),
			SettlementPost, ActorAt(TEXT("LanternRay")),
			[this]() { return QuestDone(TEXT("Quest.W05.SilentCity")) && SawMessage(TEXT("Sonar: moving creature"))
				&& GetGameInstance()->GetSubsystem<UMeridianQuestSubsystem>()->GetQuestState(TEXT("Quest.W05.HullOfTheAncients")) == EMeridianQuestState::Active; },
			RayInView);
		RayStep.TimeoutSeconds = 40.0f;
		Steps.Add(RayStep);
	}
	auto Hunter = [this]() { return Cast<AMeridianSecurityDetector>(FindTagged(TEXT("CanyonHunter"))); };
	{
		FStep Step;
		Step.Name = TEXT("5.3 wakes the canyon hunter: it patrols the lip, heard before it is seen (dormant until now)");
		Step.TimeoutSeconds = 20.0f;
		Step.Run = [this, Hunter, PlayedCue](double, FString& Note) -> EStatus
		{
			const AMeridianSecurityDetector* Pale = Hunter();
			Note = Pale ? FString::Printf(TEXT("dormant=%d hidden=%d"), Pale->IsDormant() ? 1 : 0, Pale->IsHidden() ? 1 : 0) : TEXT("no hunter");
			return Pale && !Pale->IsDormant() && !Pale->IsHidden() && SawMessage(TEXT("It hunts by sound and light")) && PlayedCue(TEXT("SW_HunterGlide"))
				? EStatus::Passed : EStatus::Running;
		};
		Steps.Add(Step);
	}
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
	Steps.Add(WaitForCharge(TEXT("Pulse ready"), MeridianTags::Ability_EchoPulse));
	TSharedRef<int32> HunterAlerts = MakeShared<int32>(0);
	{
		// Noise: pulse just behind it (out of its view); it hears, turns toward the sound, finds you; you lose position, not life.
		TSharedRef<int32> Phase = MakeShared<int32>(0);
		FStep Step;
		Step.Name = TEXT("Pulse near the canyon lip, behind the hunter: it hears, turns, finds you; back to the settlement steps, unharmed");
		Step.TimeoutSeconds = 60.0f;
		Step.Run = [this, Phase, Hunter, HunterAlerts, PlayerNear, PlayedCue](double, FString& Note) -> EStatus
		{
			AMeridianSecurityDetector* Pale = Hunter();
			AMeridianCharacter* Player = GetPlayer();
			if (!Pale || !Player)
			{
				return EStatus::Running;
			}
			const FVector Where = Pale->GetActorLocation();
			Note = FString::Printf(TEXT("phase %d hunter at (%.0f, %.0f) suspicion %.2f alerts %d"), *Phase, Where.X, Where.Y, Pale->GetDetectorState().Suspicion, Pale->GetAlertCount());
			if (*Phase == 0)
			{
				// Wait until it swims north through the middle of its patrol, so the spot behind it is on the settlement floor.
				if (Pale->GetActorForwardVector().Y < 0.9f || Where.Y < -700.0f || Where.Y > -300.0f || Pale->GetDetectorState().State != EMeridianAlertState::Unaware)
				{
					return EStatus::Running;
				}
				*HunterAlerts = Pale->GetAlertCount();
				Player->GetCharacterMovement()->StopMovementImmediately();
				Player->SetActorLocation(FVector(5450.0f, Where.Y - 600.0f, -1400.0f), false, nullptr, ETeleportType::TeleportPhysics);
				*Phase = 1;
				return EStatus::Running;
			}
			if (*Phase == 1)
			{
				Note += TEXT(" pulse: ") + Player->UseWorldAbility().ToString();
				*Phase = 2;
				return EStatus::Running;
			}
			return Pale->GetAlertCount() > *HunterAlerts && SawMessage(TEXT("turns toward the sound")) && SawMessage(TEXT("back to the settlement steps"))
				&& PlayerNear(FVector(4200, 0, 0), 150.0f) && PlayedCue(TEXT("SW_HunterTurn")) ? EStatus::Passed : EStatus::Running;
		};
		Steps.Add(Step);
	}
	{
		FStep Step;
		Step.Name = TEXT("Wait for the hunter to lose interest and take up its patrol again");
		Step.TimeoutSeconds = 30.0f;
		Step.Run = [Hunter, HunterAlerts](double, FString& Note) -> EStatus
		{
			const AMeridianSecurityDetector* Pale = Hunter();
			if (!Pale)
			{
				return EStatus::Running;
			}
			*HunterAlerts = Pale->GetAlertCount();
			Note = FString::Printf(TEXT("state=%d distracted=%d alerts %d"), static_cast<int32>(Pale->GetDetectorState().State), Pale->IsDistracted() ? 1 : 0, *HunterAlerts);
			return Pale->GetDetectorState().State == EMeridianAlertState::Unaware && !Pale->IsDistracted() ? EStatus::Passed : EStatus::Running;
		};
		Steps.Add(Step);
	}
	Steps.Add(Act(TEXT("Light: pull the lure lever, and the lamp out on the south rim draws the hunter away from the submersible"), TEXT("LureBeacon"), Interact,
		[this, Hunter, PlayedCue]() { const AMeridianSecurityDetector* Pale = Hunter();
			return Pale && Pale->IsDistracted() && SawMessage(TEXT("an old lamp flares")) && PlayedCue(TEXT("SW_LureBeacon")); }));
	Steps.Add(WalkTo(TEXT("Route: swim to the submersible while the hunter watches the lamp (real movement)"), { FVector(4900, -700, 0), FVector(5130, -650, 0) }, -1600.0f,
		[PlayerNear]() { return PlayerNear(FVector(5130, -650, 0), 120.0f); }));
	{
		FStep Step;
		Step.Name = TEXT("The hunter never saw the approach: no new alert");
		Step.Run = [Hunter, HunterAlerts](double, FString& Note) -> EStatus
		{
			const AMeridianSecurityDetector* Pale = Hunter();
			Note = Pale ? FString::Printf(TEXT("alerts %d (was %d)"), Pale->GetAlertCount(), *HunterAlerts) : TEXT("no hunter");
			return Pale && Pale->GetAlertCount() == *HunterAlerts ? EStatus::Passed : EStatus::Failed;
		};
		Steps.Add(Step);
	}
	// --- The piloted submersible (decision 0018): board, scrape a wall, reach the end of the tether, then let vehicle assist
	// fly the canyon route to the observatory airlock.
	auto Sub = [this]() { return Cast<AMeridianSubmersible>(FindTagged(TEXT("Submersible"))); };
	auto SetVehicleAssist = [FrontEnd](bool bOn)
	{
		FMeridianSettingsData Settings = FrontEnd()->GetSettings();
		Settings.Accessibility.bVehicleAssist = bOn;
		FrontEnd()->ApplySettings(Settings, true);
	};
	Steps.Add(Act(TEXT("Board the submersible: the pilot's seat, the view moves to the hull, the cabin is dry"), TEXT("Submersible"), Interact,
		[this, Sub, Dive]()
		{
			const AMeridianSubmersible* Hull = Sub();
			AMeridianCharacter* Player = GetPlayer();
			const APlayerController* Controller = Player ? Cast<APlayerController>(Player->GetController()) : nullptr;
			return Hull && Hull->IsOccupied() && Player->IsInVehicle() && Player->IsHidden() && !Dive()->GetState().bUnderwater
				&& SawMessage(TEXT("You take the pilot's seat")) && Controller && Controller->GetViewTarget() == Hull;
		}));
	{
		TSharedRef<int32> Phase = MakeShared<int32>(0);
		TSharedRef<int32> Before = MakeShared<int32>(0);
		FStep Step;
		Step.Name = TEXT("Pilot (real controls): throttle into the canyon's north wall; the hull scrapes, slows and holds");
		Step.Run = [this, Phase, Before, Sub, PlayedCue](double, FString& Note) -> EStatus
		{
			AMeridianSubmersible* Hull = Sub();
			if (!Hull)
			{
				return EStatus::Running;
			}
			if (*Phase == 0)
			{
				Hull->TeleportHull(FVector(6300.0f, 550.0f, -2200.0f), 90.0f);
				*Before = Hull->GetScrapeCount();
				*Phase = 1;
				return EStatus::Running;
			}
			Hull->SetPilotMove(FVector2D(0.0f, 1.0f));
			const FVector Where = Hull->GetActorLocation();
			Note = FString::Printf(TEXT("hull at (%.0f, %.0f, %.0f) speed %.0f scrapes %d"), Where.X, Where.Y, Where.Z, Hull->GetHandlingState().Speed, Hull->GetScrapeCount());
			if (Hull->GetScrapeCount() > *Before && SawMessage(TEXT("The hull scrapes rock")) && PlayedCue(TEXT("SW_HullScrape")) && Hull->IsOccupied() && Where.Y < 700.0f)
			{
				Hull->SetPilotMove(FVector2D::ZeroVector);
				return EStatus::Passed;
			}
			return EStatus::Running;
		};
		Steps.Add(Step);
	}
	{
		TSharedRef<int32> Phase = MakeShared<int32>(0);
		TSharedRef<int32> Before = MakeShared<int32>(0);
		FStep Step;
		Step.Name = TEXT("Pilot west under the settlement: the winch stops paying out cable at the end of the tether");
		Step.TimeoutSeconds = 25.0f;
		Step.Run = [this, Phase, Before, Sub](double, FString& Note) -> EStatus
		{
			AMeridianSubmersible* Hull = Sub();
			if (!Hull)
			{
				return EStatus::Running;
			}
			if (*Phase == 0)
			{
				Hull->TeleportHull(FVector(5400.0f, -650.0f, -2500.0f), 180.0f);
				*Before = Hull->GetTetherStops();
				*Phase = 1;
				return EStatus::Running;
			}
			Hull->SetPilotMove(FVector2D(0.0f, 1.0f));
			const float Paid = FVector::Dist(Hull->GetActorLocation(), Hull->TetherAnchor);
			Note = FString::Printf(TEXT("tether paid out %.0f of %.0f, stops %d"), Paid, Hull->Handling.TetherLengthCm, Hull->GetTetherStops());
			if (Hull->GetTetherStops() > *Before && SawMessage(TEXT("The tether is at full length")) && Paid <= Hull->Handling.TetherLengthCm + 1.0f)
			{
				Hull->SetPilotMove(FVector2D::ZeroVector);
				return EStatus::Passed;
			}
			return EStatus::Running;
		};
		Steps.Add(Step);
	}
	{
		TSharedRef<int32> Phase = MakeShared<int32>(0);
		TSharedRef<int32> ScrapesBefore = MakeShared<int32>(0);
		FStep Step;
		Step.Name = TEXT("Vehicle assist on: the submersible flies the canyon route by itself without touching rock and docks at the observatory airlock (dry, the dock mix)");
		Step.TimeoutSeconds = 75.0f;
		Step.Run = [this, Phase, ScrapesBefore, Sub, SetVehicleAssist, Dive, Audio, FrontEnd](double, FString& Note) -> EStatus
		{
			AMeridianSubmersible* Hull = Sub();
			AMeridianCharacter* Player = GetPlayer();
			if (!Hull || !Player)
			{
				return EStatus::Running;
			}
			if (*Phase == 0)
			{
				Hull->TeleportHull(FVector(5400.0f, -650.0f, -1390.0f), 0.0f);
				*ScrapesBefore = Hull->GetScrapeCount();
				SetVehicleAssist(true);
				*Phase = 1;
				return EStatus::Running;
			}
			const FVector Where = Hull->GetActorLocation();
			Note = FString::Printf(TEXT("hull at (%.0f, %.0f, %.0f) scrapes %d dockings %d player x %.0f"), Where.X, Where.Y, Where.Z, Hull->GetScrapeCount(),
				Hull->GetDockings(), Player->GetActorLocation().X);
			if (Hull->GetDockings() > 0 && !Player->IsInVehicle() && Player->GetActorLocation().X > 7100.0f
				&& ObjectiveDone(TEXT("Quest.W05.HullOfTheAncients"), TEXT("RideTheSubmersible")) && !Dive()->GetState().bUnderwater
				&& Audio()->GetCurrentStateId() == FName(TEXT("Audio.W05.Dock")) && SawMessage(TEXT("locks onto the observatory airlock")))
			{
				SetVehicleAssist(false);
				return !FrontEnd()->GetSettings().Accessibility.bVehicleAssist && Hull->GetScrapeCount() == *ScrapesBefore ? EStatus::Passed : EStatus::Failed;
			}
			return EStatus::Running;
		};
		Steps.Add(Step);
	}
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
	{
		TSharedRef<EMeridianPowerPreset> Before = MakeShared<EMeridianPowerPreset>(EMeridianPowerPreset::Balanced);
		Steps.Add(BookStep(TEXT("Field Book train page aboard: the engine coupled, the crew's trust, the power plan set from the book"),
			[Menu, Profile, Before](FString&)
			{
				*Before = MeridianTrain::GetPreset(Profile()->Train);
				Menu()->ShowFieldBook(EMeridianFieldBookTab::Train);
				Menu()->FieldBookSetPower(EMeridianPowerPreset::Cold);
			},
			[Book, BookOpenOn, Profile](FString& Note)
			{
				const FMeridianTrainView Train = Book()->GetTrain();
				Note = FString::Printf(TEXT("unlocked=%d command=%d coupled=%d trust=%d preset=%d"), Train.bUnlocked ? 1 : 0, Train.bCanCommand ? 1 : 0,
					Train.CoupledCount, Train.CrewTrust, static_cast<int32>(Train.Preset));
				return BookOpenOn(EMeridianFieldBookTab::Train) && Train.bUnlocked && Train.bCanCommand && Train.CoupledCount >= 1
					&& MeridianTrain::GetPreset(Profile()->Train) == EMeridianPowerPreset::Cold && Train.PresetText.ToString().Contains(TEXT("Power: Cold"));
			}));
		Steps.Add(BookStep(TEXT("The power plan goes back to what it was, and the book closes"),
			[Menu, Before](FString&) { Menu()->FieldBookSetPower(*Before); Menu()->ToggleFieldBook(); },
			[Menu, Paused, Profile, Before](FString&) { return MeridianTrain::GetPreset(Profile()->Train) == *Before && Menu()->GetScreen() == EMeridianMenuScreen::None && !Paused(); }));
	}
	Steps.Add(SetPowerTo(EMeridianPowerPreset::Survey));
	Steps.Add(Act(TEXT("Depart with too little heat: refused, and told why and how to fix it"), TEXT("DepartForStation"), Interact,
		[this, PlayedCue]() { return SawMessage(TEXT("The snow pass needs 2 heat")) && !ObjectiveDone(TEXT("Quest.W06.Passengers"), TEXT("DepartYard")) && PlayedCue(TEXT("SW_TrainCommand")); }));
	Steps.Add(SetPowerTo(EMeridianPowerPreset::Cold));
	// The Snow Pass, driven (decision 0018 T1): the lever puts you in the cab; full power into the icy curve slips the
	// wheels (the emergency brake stops the train, nothing worse); then drive on with real controls and stop at the platform.
	auto Cab = [this]() { return Cast<AMeridianTrainCab>(FindTagged(TEXT("SnowPassCab"))); };
	Steps.Add(Act(TEXT("Depart on the Cold plan: the lever puts you in the locomotive cab for the snow pass"), TEXT("DepartForStation"), Interact,
		[this, Cab, PlayedCue]()
		{
			const AMeridianTrainCab* Loco = Cab();
			return Loco && Loco->IsOccupied() && GetPlayer()->IsInVehicle() && SawMessage(TEXT("You take the cab")) && PlayedCue(TEXT("SW_TrainDepart"))
				&& !ObjectiveDone(TEXT("Quest.W06.Passengers"), TEXT("DepartYard"));
		}));
	{
		FStep Step;
		Step.Name = TEXT("Drive (real controls): full power into the curve over the ice; the wheels slip and the emergency brake stops the train, nothing worse");
		Step.TimeoutSeconds = 60.0f;
		Step.Run = [this, Cab, PlayedCue](double, FString& Note) -> EStatus
		{
			AMeridianTrainCab* Loco = Cab();
			if (!Loco)
			{
				return EStatus::Running;
			}
			const FMeridianTrainDriveState& Drive = Loco->GetDriveState();
			Note = FString::Printf(TEXT("at %.0f m, %.1f km/h, slips %d, emergency %d"), Drive.PositionMetres, Drive.SpeedKmh, Drive.WheelSlips, Drive.bEmergencyBrake ? 1 : 0);
			if (Drive.WheelSlips == 0 || Drive.bEmergencyBrake || Drive.SpeedKmh > 1.0f)
			{
				Loco->SetPilotMove(FVector2D(0.0f, 1.0f)); // full power (ignored while the emergency brake holds)
				return EStatus::Running;
			}
			Loco->SetPilotMove(FVector2D::ZeroVector);
			return SawMessage(TEXT("Curve over the ice ahead")) && SawMessage(TEXT("The wheels slip on the ice")) && PlayedCue(TEXT("SW_TrainBrake"))
				&& Loco->IsOccupied() ? EStatus::Passed : EStatus::Failed;
		};
		Steps.Add(Step);
	}
	{
		FStep Step;
		Step.Name = TEXT("Drive on carefully (power and brake): under the limit on the ice, stop with the cab at the platform, step down at the station");
		Step.TimeoutSeconds = 90.0f;
		Step.Run = [this, Cab, PlayerNear](double, FString& Note) -> EStatus
		{
			AMeridianTrainCab* Loco = Cab();
			AMeridianCharacter* Player = GetPlayer();
			if (!Loco || !Player)
			{
				return EStatus::Running;
			}
			const FMeridianTrainDriveState& Drive = Loco->GetDriveState();
			Note = FString::Printf(TEXT("at %.0f m, %.1f km/h, slips %d, arrived %d"), Drive.PositionMetres, Drive.SpeedKmh, Drive.WheelSlips, Drive.bArrived ? 1 : 0);
			if (Loco->IsOccupied())
			{
				// What a careful driver does with the stick: the assist model's throttle/brake, through the real controls.
				float Throttle = 0.0f;
				float Brake = 0.0f;
				MeridianTrainDrive::Assist(Drive, Loco->Drive, Throttle, Brake);
				Loco->SetPilotMove(FVector2D(0.0f, Throttle > 0.0f ? Throttle : -Brake));
				return EStatus::Running;
			}
			return ObjectiveDone(TEXT("Quest.W06.Passengers"), TEXT("DepartYard")) && Drive.WheelSlips == 1 && !Player->IsInVehicle()
				&& PlayerNear(FVector(8500, 0, 0), 200.0f) && SawMessage(TEXT("The train draws up at the ruined station")) ? EStatus::Passed : EStatus::Running;
		};
		Steps.Add(Step);
	}
	Steps.Add(Enter(TEXT("Find the survivors"), TEXT("FindSurvivors"), [this]() { return ObjectiveDone(TEXT("Quest.W06.Passengers"), TEXT("FindSurvivors")); }));
	Steps.Add(Act(TEXT("Talk to Mara"), TEXT("Mara"), Interact, [this, Dialogue]() { return ObjectiveDone(TEXT("Quest.W06.Passengers"), TEXT("TalkToMara")) && Dialogue()->IsRunning(); }));
	Steps.Add(TalkThrough(TEXT("Offer the heated carriage: the crew's trust rises (shown in her answer)"), TEXT("OfferWarmth"),
		[this]() { int32 Trust = 0; GetGameInstance()->GetSubsystem<UMeridianWorldStateSubsystem>()->GetInt(TEXT("Train_Crew_Trust"), Trust); return Trust == 6; }));
	Steps.Add(Act(TEXT("Bring the survivors aboard"), TEXT("Survivors"), Interact,
		[this, Profile]() { const FName* Mara = Profile()->Train.PassengerStates.Find(TEXT("Passenger.Mara"));
			return ObjectiveDone(TEXT("Quest.W06.Passengers"), TEXT("BringSurvivorsAboard")) && Mara && *Mara == FName(TEXT("Aboard")) && QuestDone(TEXT("Quest.W06.Passengers")); }));
	// Side mission (decision 0022): the Driver's Logbook, Ilya's story.
	Steps.Add(Act(TEXT("The logbook in the yard office is not yours to take yet"), TEXT("YardLogbook"), Interact,
		[this]() { return SawMessage(TEXT("It is not yours to take")) && !ObjectiveDone(TEXT("Quest.W06.DriversLog"), TEXT("FindTheLogbook")); }));
	Steps.Add(Act(TEXT("Talk to Ilya by the heater (the Driver's Logbook starts)"), TEXT("IlyaBunk"), Interact,
		[this]() { return ObjectiveDone(TEXT("Quest.W06.DriversLog"), TEXT("TalkToIlya")); }));
	Steps.Add(Act(TEXT("Take the driver's logbook from the yard office"), TEXT("YardLogbook"), Interact,
		[this]() { return ObjectiveDone(TEXT("Quest.W06.DriversLog"), TEXT("FindTheLogbook")); }));
	Steps.Add(Enter(TEXT("Bring it back to Ilya (the Driver's Logbook complete)"), TEXT("IlyaHandOver"),
		[this, Profile]() { return QuestDone(TEXT("Quest.W06.DriversLog")) && Profile()->Journal.EvidenceIds.Contains(FName(TEXT("Evidence.W06.DriversLog"))) && SawMessage(TEXT("Do not trust the points")); }));
	// Side mission (decision 0024): the Maintenance Log. The brake-line heater needs 3 heat: the Cold plan.
	{
		TSharedRef<EMeridianPowerPreset> PresetBefore = MakeShared<EMeridianPowerPreset>(EMeridianPowerPreset::Balanced);
		Steps.Add(Act(TEXT("Inspect the frozen brake line in the yard (the Maintenance Log starts)"), TEXT("BrakeLine"), Interact,
			[this]() { return ObjectiveDone(TEXT("Quest.W06.MaintenanceLog"), TEXT("InspectTheBrakeLine")); }));
		{
			FStep Step;
			Step.Name = TEXT("Choose the Balanced plan (heat 2) from the Field Book");
			Step.Run = [Menu, Profile, PresetBefore](double, FString& Note) -> EStepStatus
			{
				*PresetBefore = MeridianTrain::GetPreset(Profile()->Train);
				Menu()->FieldBookSetPower(EMeridianPowerPreset::Balanced);
				Note = Menu()->GetStatusText().ToString();
				return MeridianTrain::GetPreset(Profile()->Train) == EMeridianPowerPreset::Balanced ? EStepStatus::Passed : EStepStatus::Failed;
			};
			Steps.Add(Step);
		}
		Steps.Add(Act(TEXT("Thaw on the Balanced plan: refused, it needs 3 heat, and says how to change the plan"), TEXT("BrakeHeater"), Interact,
			[this]() { return SawMessage(TEXT("Thawing the brake line needs 3 heat")) && !ObjectiveDone(TEXT("Quest.W06.MaintenanceLog"), TEXT("ThawTheBrakeLine")); }));
		{
			FStep Step;
			Step.Name = TEXT("Choose the Cold plan (heat 3) from the Field Book");
			Step.Run = [Menu, Profile](double, FString& Note) -> EStepStatus
			{
				Menu()->FieldBookSetPower(EMeridianPowerPreset::Cold);
				Note = Menu()->GetStatusText().ToString();
				return MeridianTrain::GetPreset(Profile()->Train) == EMeridianPowerPreset::Cold ? EStepStatus::Passed : EStepStatus::Failed;
			};
			Steps.Add(Step);
		}
		Steps.Add(Act(TEXT("Thaw on the Cold plan (the Maintenance Log complete)"), TEXT("BrakeHeater"), Interact,
			[this, Profile]() { return QuestDone(TEXT("Quest.W06.MaintenanceLog")) && Profile()->Journal.EvidenceIds.Contains(FName(TEXT("Evidence.W06.MaintenanceLog"))); }));
		{
			FStep Step;
			Step.Name = TEXT("Put the power plan back as it was");
			Step.Run = [Menu, Profile, PresetBefore](double, FString&) -> EStepStatus
			{
				Menu()->FieldBookSetPower(*PresetBefore);
				return MeridianTrain::GetPreset(Profile()->Train) == *PresetBefore ? EStepStatus::Passed : EStepStatus::Failed;
			};
			Steps.Add(Step);
		}
	}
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
	Steps.Add(Act(TEXT("A crew that trusts you (6) offers support at the platform: kit checked, progress saved"), TEXT("TrainCrew"), Interact,
		[this]() { return SawMessage(TEXT("Mara's crew checks your kit")) && !SawMessage(TEXT("No one answers from the crew carriage")); }));

	// --- Chapter 7: Dreamwalker ---
	auto Dream = [this]() { return GetGameWorld() ? GetGameWorld()->GetSubsystem<UMeridianDreamSubsystem>() : nullptr; };
	auto FieldIs = [Dream](const TCHAR* FieldId, EMeridianDreamGravity Gravity, EMeridianDreamTime Time)
	{
		const UMeridianDreamSubsystem* Subsystem = Dream();
		const FMeridianDreamFieldState* Field = Subsystem ? Subsystem->GetField(FieldId) : nullptr;
		return Field && Field->Gravity == Gravity && Field->Time == Time;
	};
	auto FieldAtRest = [Dream](const TCHAR* FieldId)
	{
		const FMeridianDreamFieldState* Field = Dream() ? Dream()->GetField(FieldId) : nullptr;
		return Field && Field->bStabilized;
	};
	auto MatterSolid = [this](const TCHAR* Tag) { const AActor* Piece = FindTagged(Tag); return Piece && !Piece->IsHidden() && Piece->GetActorEnableCollision(); };
	auto MatterAt = [this](const TCHAR* Tag, const FVector& Where) { const AActor* Piece = FindTagged(Tag); return Piece && Piece->GetActorLocation().Equals(Where, 1.0f); };
	auto PlayerAbove = [this](float Z) { return GetPlayer() && GetPlayer()->GetActorLocation().Z > Z; };
	auto QuestActive = [this](const TCHAR* QuestId) { return GetGameInstance()->GetSubsystem<UMeridianQuestSubsystem>()->GetQuestState(QuestId) == EMeridianQuestState::Active; };
	// Stands on an anchor or lens (on top of it, not beside it), waits for the cooldown, then presses Dream Rules [Q].
	auto TurnAt = [this](const FString& Name, const TCHAR* Tag, TFunction<bool(const FString&)> Check)
	{
		TSharedRef<int32> Phase = MakeShared<int32>(0);
		TSharedRef<double> PhaseStart = MakeShared<double>(0.0);
		TSharedRef<FString> Result = MakeShared<FString>();
		FStep Step;
		Step.Name = Name;
		Step.Run = [this, Tag, Check, Phase, PhaseStart, Result](double Elapsed, FString& Note) -> EStepStatus
		{
			AMeridianCharacter* Player = GetPlayer();
			const AActor* Anchor = FindTagged(Tag);
			if (!Player || !Anchor)
			{
				Note = FString::Printf(TEXT("missing %s"), Tag);
				return EStepStatus::Running;
			}
			if (*Phase == 0)
			{
				const FVector Centre = Anchor->GetActorLocation();
				const float Top = Anchor->GetComponentsBoundingBox().Max.Z;
				Player->GetCharacterMovement()->StopMovementImmediately();
				Player->SetActorLocation(FVector(Centre.X, Centre.Y, Top + Player->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 2.0f), false, nullptr,
					ETeleportType::TeleportPhysics);
				*Phase = 1;
				*PhaseStart = Elapsed;
				return EStepStatus::Running;
			}
			if (*Phase == 1)
			{
				if (Elapsed - *PhaseStart < AutoplaySettleSeconds || Player->Abilities->GetCooldownRemaining(MeridianTags::Ability_DreamRules) > 0.0f)
				{
					return EStepStatus::Running;
				}
				*Result = Player->UseWorldAbility().ToString();
				*Phase = 2;
			}
			const FVector Where = Player->GetActorLocation();
			Note = FString::Printf(TEXT("%s at (%.0f, %.0f, %.0f)"), **Result, Where.X, Where.Y, Where.Z);
			return Check(*Result) ? EStepStatus::Passed : EStepStatus::Running;
		};
		return Step;
	};
	const TCHAR* FloatingSea = TEXT("Quest.W07.FloatingSea");
	const TCHAR* InvertedGarden = TEXT("Quest.W07.InvertedGarden");
	const TCHAR* MirrorCity = TEXT("Quest.W07.MirrorCity");
	const TCHAR* Convergence = TEXT("Quest.W07.ConvergenceInterface");
	using EGravity = EMeridianDreamGravity;
	using ETime = EMeridianDreamTime;

	Steps.Add(Act(TEXT("Activate the Dreamwalker gate (7.1 starts)"), TEXT("DreamwalkerGate"), Interact, [QuestActive, FloatingSea]() { return QuestActive(FloatingSea); }));
	Steps.Add(ArriveIn(TEXT("Portal travel: the floating archipelago loaded, arrival completed"), TEXT("L_W07_Dreamwalker"), MeridianTags::World_W07_Dreamwalker));
	{
		FStep Step;
		Step.Name = TEXT("Dream-sea audio: the airy bed fades in, the theme carries on without restarting");
		Step.Run = ThemeContinues(TEXT("Audio.W07.FloatingSea"), TEXT("Dream"));
		Steps.Add(Step);
	}
	{
		FStep Step;
		Step.Name = TEXT("The route chosen on the train is remembered on arrival (the signal line, not the tracks)");
		Step.Run = [this](double, FString&) { return SawMessage(TEXT("Mara's line held")) && !SawMessage(TEXT("The train ran south")) ? EStatus::Passed : EStatus::Running; };
		Steps.Add(Step);
	}
	{
		FStep Step;
		Step.Name = TEXT("The trusting crew is on the radio as the Wayfinder arrives (not the silent version)");
		Step.Run = [this](double, FString&) { return SawMessage(TEXT("We'll keep the engine warm")) && !SawMessage(TEXT("No one on board calls after you")) ? EStatus::Passed : EStatus::Running; };
		Steps.Add(Step);
	}
	// Side mission (decision 0022): the Cartographer's Sketches, three visual secrets.
	Steps.Add(Act(TEXT("A faint sketch on the arrival island (the Cartographer's Sketches start)"), TEXT("SketchArrival"), Interact,
		[this]() { return ObjectiveDone(TEXT("Quest.W07.CartographerSketches"), TEXT("FindFirstSketch")); }));
	Steps.Add(Act(TEXT("The second sketch, on the garden terrace"), TEXT("SketchGarden"), Interact,
		[this]() { return ObjectiveDone(TEXT("Quest.W07.CartographerSketches"), TEXT("FindSecondSketch")); }));
	Steps.Add(Act(TEXT("The third sketch, in the Mirror City (the Cartographer's Sketches complete)"), TEXT("SketchMirror"), Interact,
		[this, Profile]() { return QuestDone(TEXT("Quest.W07.CartographerSketches")) && Profile()->Journal.EvidenceIds.Contains(FName(TEXT("Evidence.W07.CartographerSketches"))); }));
	Steps.Add(Act(TEXT("Garden waystone is dark before 7.1"), TEXT("WaystoneGarden"), Interact, [this]() { return SawMessage(TEXT("The waystone is dark")); }));
	Steps.Add(Enter(TEXT("Step into the dream sea"), TEXT("EnterDreamSea"), [this, FloatingSea]() { return ObjectiveDone(FloatingSea, TEXT("EnterDreamSea")); }));
	Steps.Add(Act(TEXT("The anchor pillar is silent until the rule is read"), TEXT("AnchorPillar"), Interact,
		[this, Profile]() { return SawMessage(TEXT("Read the rule tablet first")) && !Profile()->Player.UnlockedAbilities.HasTagExact(MeridianTags::Ability_DreamRules); }));
	Steps.Add(Act(TEXT("Read the rule tablet"), TEXT("ArchRuleTablet"), Interact, [this, FloatingSea]() { return ObjectiveDone(FloatingSea, TEXT("ReadTheRule")); }));
	Steps.Add(Act(TEXT("Attune to the anchor pillar: Dream Rules learned the moment it is taught"), TEXT("AnchorPillar"), Interact,
		[this, Profile, FloatingSea]() { return ObjectiveDone(FloatingSea, TEXT("AttuneToAnchor")) && Profile()->Player.UnlockedAbilities.HasTagExact(MeridianTags::Ability_DreamRules); }));
	{
		TSharedRef<FString> Result = MakeShared<FString>();
		Steps.Add(Act(TEXT("Dream Rules outside any rule field: refused and explained, nothing spent"), TEXT("ArchResetStone"), AbilityInto(Result),
			[this, Result]() { return Result->Contains(TEXT("AbilityRefusedHere")) && SawMessage(TEXT("No dream rule holds here"))
				&& GetPlayer()->Abilities->GetCooldownRemaining(MeridianTags::Ability_DreamRules) <= 0.0f; }));
	}
	Steps.Add(Act(TEXT("Study the low anchor: the preview says where you will fall"), TEXT("ArchAnchorLow"), Interact,
		[this]() { return SawMessage(TEXT("you fall upward onto the island overhead")); }));
	{
		TSharedRef<FString> Result = MakeShared<FString>();
		Steps.Add(Act(TEXT("Dream Rules beside the ring, not in it: refused (stand in the ring)"), TEXT("ArchAnchorLow"), AbilityInto(Result),
			[this, Result]() { return Result->Contains(TEXT("AbilityRefusedHere")) && SawMessage(TEXT("Stand in a gold anchor ring")); }));
	}
	Steps.Add(TurnAt(TEXT("Turn gravity in the ring: fall up onto the island overhead, and the bridge falls with you"), TEXT("ArchAnchorLow"),
		[this, FieldIs, PlayerAbove, PlayedCue, MatterAt, FloatingSea](const FString&) { return FieldIs(TEXT("Field.Archipelago"), EGravity::Up, ETime::Present)
			&& PlayerAbove(1150.0f) && ObjectiveDone(FloatingSea, TEXT("TurnGravity")) && PlayedCue(TEXT("SW_DreamGravity"))
			&& MatterAt(TEXT("ArchFallenBridge"), FVector(2100, 0, 1180)); }));
	Steps.Add(WalkTo(TEXT("Walk across the fallen bridge to the anchor island (real movement and collision)"), { FVector(2700, 0, 0) }, 1100.0f,
		[this, FloatingSea]() { return ObjectiveDone(FloatingSea, TEXT("CrossTheSky")); }));
	Steps.Add(Act(TEXT("Restore the rule stone (7.1 complete)"), TEXT("ArchRuleStone"), Interact,
		[this, FieldAtRest, FloatingSea]() { return QuestDone(FloatingSea) && FieldAtRest(TEXT("Field.Archipelago")); }));
	Steps.Add(TurnAt(TEXT("The archipelago is at rest: its anchor no longer turns"), TEXT("ArchAnchorHigh"),
		[this](const FString& Result) { return Result.Contains(TEXT("AbilityRefusedHere")) && Result.Contains(TEXT("at rest now")) && SawMessage(TEXT("at rest now")); }));

	// --- The Turning Room (decision 0018 G1-G4): real gravity, a ceiling walk, the safety nets and a time trial ---
	auto Plate = [this](const TCHAR* Tag) { return Cast<AMeridianGravityPlate>(FindTagged(Tag)); };
	auto RoomBounds = [this]() { return Cast<AMeridianGravityRoom>(FindTagged(TEXT("TurningRoomBounds"))); };
	auto TrialActor = [this]() { return Cast<AMeridianTimeTrial>(FindTagged(TEXT("TrialPlinth"))); };
	auto GravityIs = [this](float Z) { const AMeridianCharacter* Player = GetPlayer(); return Player && FMath::IsNearlyEqual(Player->GetCharacterMovement()->GetGravityDirection().Z, Z, 0.01f); };
	auto OnCeiling = [this, GravityIs]() { const AMeridianCharacter* Player = GetPlayer(); return Player && GravityIs(1.0f) && Player->GetCharacterMovement()->IsMovingOnGround()
		&& Player->GetActorLocation().Z > 450.0f; };
	auto OnFloor = [this, GravityIs]() { const AMeridianCharacter* Player = GetPlayer(); return Player && GravityIs(-1.0f) && Player->GetCharacterMovement()->IsMovingOnGround()
		&& Player->GetActorLocation().Z < 150.0f; };
	auto SetTiming = [FrontEnd](EMeridianTimingAssist Assist, bool bInstantGravity)
	{
		FMeridianSettingsData Settings = FrontEnd()->GetSettings();
		Settings.Accessibility.TimingAssist = Assist;
		Settings.Accessibility.bInstantGravityTurns = bInstantGravity;
		FrontEnd()->ApplySettings(Settings, true);
	};
	// Real movement through Waypoints (2D, any gravity), then Check. Unlike WalkTo it never stops the character, so a
	// gravity turn can carry them to the ceiling or back while the step waits.
	auto WalkOn = [this](const FString& Name, TArray<FVector> Waypoints, TFunction<bool()> Check, float Timeout = 30.0f)
	{
		TSharedRef<int32> Next = MakeShared<int32>(0);
		FStep Step;
		Step.Name = Name;
		Step.TimeoutSeconds = Timeout;
		Step.Run = [this, Waypoints, Check, Next](double, FString& Note) -> EStepStatus
		{
			AMeridianCharacter* Player = GetPlayer();
			if (!Player)
			{
				return EStepStatus::Running;
			}
			const FVector Where = Player->GetActorLocation();
			const FVector Gravity = Player->GetCharacterMovement()->GetGravityDirection();
			Note = FString::Printf(TEXT("at (%.0f, %.0f, %.0f) gravity z %.2f ground %d waypoint %d of %d"), Where.X, Where.Y, Where.Z, Gravity.Z,
				Player->GetCharacterMovement()->IsMovingOnGround() ? 1 : 0, *Next, Waypoints.Num());
			if (*Next < Waypoints.Num())
			{
				const FVector Target = Waypoints[*Next];
				if (FVector::Dist2D(Where, Target) < 50.0f)
				{
					++*Next;
					return EStepStatus::Running;
				}
				Player->AddMovementInput((Target - Where).GetSafeNormal2D(), 1.0f);
				return EStepStatus::Running;
			}
			return Check() ? EStepStatus::Passed : EStepStatus::Running;
		};
		return Step;
	};
	Steps.Add(Act(TEXT("Waystone to the Turning Room (open after 7.1): the side quest starts"), TEXT("WaystoneTurningRoom"), Interact,
		[this, PlayerNear]() { return PlayerNear(FVector(150, -4000, 0), 200.0f) && SawMessage(TEXT("The Turning Room. Plates in the floor"))
			&& GetGameInstance()->GetSubsystem<UMeridianQuestSubsystem>()->GetQuestState(TEXT("Quest.W07.TurningRoom")) == EMeridianQuestState::Active; }));
	{
		TSharedRef<bool> bRolled = MakeShared<bool>(false);
		Steps.Add(WalkOn(TEXT("Step onto the floor plate (real movement): your own gravity turns, the view rolls over, you land on the ceiling"),
			{ FVector(500, -4000, 0) }, [this, OnCeiling, PlayedCue, bRolled]()
			{
				const APlayerController* Controller = Cast<APlayerController>(GetPlayer()->GetController());
				*bRolled |= Controller && FMath::Abs(Controller->GetControlRotation().Roll) > 150.0f; // the camera turned over with the floor
				return OnCeiling() && *bRolled && SawMessage(TEXT("you fall upward, onto the ceiling")) && PlayedCue(TEXT("SW_DreamGravity"));
			}));
	}
	Steps.Add(WalkOn(TEXT("Walk the ceiling upside down over the pit (real movement) to the ceiling plate: down again, onto the far floor"),
		{ FVector(1200, -4000, 0), FVector(1800, -4000, 0) }, [this, OnFloor]() { return OnFloor() && GetPlayer()->GetActorLocation().X > 1600.0f
			&& SawMessage(TEXT("the floor is down again")); }));
	Steps.Add(WalkOn(TEXT("Walk to the far floor (the room is crossed)"), { FVector(2200, -4000, 0) },
		[this]() { return ObjectiveDone(TEXT("Quest.W07.TurningRoom"), TEXT("CrossTheRoom")) && SawMessage(TEXT("The plinth by the door keeps time")); }));
	{
		// Safety net, with the comfort option on: gravity turns instantly (no roll); walking off the ceiling's end, the
		// player falls "up" out of the room and is set back at the door the right way up.
		TSharedRef<int32> Phase = MakeShared<int32>(0);
		TSharedRef<int32> Before = MakeShared<int32>(0);
		TSharedRef<bool> bInstant = MakeShared<bool>(false);
		TSharedRef<double> TurnedAt = MakeShared<double>(0.0);
		TSharedRef<int32> CutsBefore = MakeShared<int32>(0);
		TSharedRef<int32> RollsBefore = MakeShared<int32>(0);
		FStep Step;
		Step.Name = TEXT("Comfort option on (gravity turns cut instantly: the view is over at once); walk off the ceiling's end: you fall up out of the room and are set back at the door, the right way up");
		Step.TimeoutSeconds = 40.0f;
		Step.Run = [this, Phase, Before, bInstant, TurnedAt, CutsBefore, RollsBefore, RoomBounds, SetTiming, GravityIs, OnCeiling, PlayerNear](double, FString& Note) -> EStatus
		{
			AMeridianCharacter* Player = GetPlayer();
			const AMeridianGravityRoom* Room = RoomBounds();
			if (!Player || !Room)
			{
				return EStatus::Running;
			}
			const FVector Where = Player->GetActorLocation();
			Note = FString::Printf(TEXT("phase %d at (%.0f, %.0f, %.0f) resets %d"), *Phase, Where.X, Where.Y, Where.Z, Room->GetResets());
			if (*Phase == 0)
			{
				SetTiming(EMeridianTimingAssist::Standard, true);
				*Before = Room->GetResets();
				if (const AMeridianPlayerController* View = Cast<AMeridianPlayerController>(Player->GetController()))
				{
					*CutsBefore = View->GetViewCuts();
					*RollsBefore = View->GetViewRolls();
				}
				Player->GetCharacterMovement()->StopMovementImmediately();
				Player->SetActorLocation(FVector(300, -4000, 110), false, nullptr, ETeleportType::TeleportPhysics);
				*Phase = 1;
				return EStatus::Running;
			}
			const double Now = GetGameWorld()->GetTimeSeconds();
			if (*Phase == 1)
			{
				if (Player->HasTurnedGravity())
				{
					*TurnedAt = Now;
					*Phase = 2;
					return EStatus::Running;
				}
				Player->AddMovementInput((FVector(500, -4000, 0) - Where).GetSafeNormal2D(), 1.0f);
				return EStatus::Running;
			}
			if (*Phase == 2)
			{
				// With the option on, the view cut to the new floor instead of rolling (counted by the controller, so the check
				// does not depend on the frame rate: at 3 frames per second even the 0.6 s roll is over in two frames).
				const AMeridianPlayerController* View = Cast<AMeridianPlayerController>(Player->GetController());
				if (View && (View->GetViewCuts() != *CutsBefore || View->GetViewRolls() != *RollsBefore))
				{
					*bInstant = View->GetViewCuts() == *CutsBefore + 1 && View->GetViewRolls() == *RollsBefore;
					*Phase = 3;
				}
				else if (Now - *TurnedAt > 2.0)
				{
					*Phase = 3; // the view never turned: bInstant stays false and the step fails at the end
				}
				return EStatus::Running;
			}
			if (*Phase == 3)
			{
				if (OnCeiling())
				{
					*Phase = 4;
				}
				return EStatus::Running;
			}
			if (Room->GetResets() == *Before)
			{
				// Along the north side of the ceiling (clear of the ceiling plate) and on past its end.
				const FVector Goal = Where.X < 1400.0f ? FVector(1400, -3750, 0) : FVector(2300, -3750, 0);
				Player->AddMovementInput((Goal - Where).GetSafeNormal2D(), 1.0f);
				return EStatus::Running;
			}
			SetTiming(EMeridianTimingAssist::Standard, false);
			return *bInstant && GravityIs(-1.0f) && PlayerNear(FVector(150, -4000, 0), 150.0f) && SawMessage(TEXT("the room turns you the right way up"))
				? EStatus::Passed : EStatus::Failed;
		};
		Steps.Add(Step);
	}
	{
		// The trial's clock, standard timing: start it and stand still; time runs out and you are set back at the start.
		TSharedRef<int32> Before = MakeShared<int32>(0);
		Steps.Add(Act(TEXT("Start the trial at the plinth (standard timing: 14 s)"), TEXT("TrialPlinth"), Interact,
			[this, TrialActor, Before]() { const AMeridianTimeTrial* Trial = TrialActor(); *Before = Trial ? Trial->GetTimeouts() : 0;
				return Trial && Trial->IsRunning() && FMath::IsNearlyEqual(Trial->GetLimit(), 14.0f) && SawMessage(TEXT("14 seconds. Go!")); }));
		FStep Step;
		Step.Name = TEXT("Stand still: time runs out, the room sets you back at the start (nothing lost)");
		Step.TimeoutSeconds = 25.0f;
		Step.Run = [this, TrialActor, Before, PlayerNear](double, FString& Note) -> EStatus
		{
			const AMeridianTimeTrial* Trial = TrialActor();
			Note = Trial ? FString::Printf(TEXT("elapsed %.1f running %d timeouts %d"), Trial->GetElapsed(), Trial->IsRunning() ? 1 : 0, Trial->GetTimeouts()) : TEXT("no trial");
			return Trial && !Trial->IsRunning() && Trial->GetTimeouts() == *Before + 1 && SawMessage(TEXT("Time. The room settles"))
				&& PlayerNear(FVector(150, -4000, 0), 150.0f) ? EStatus::Passed : EStatus::Running;
		};
		Steps.Add(Step);
	}
	// Run the route against the clock (real movement): plate, ceiling gate, plate, finish.
	auto RunTrialRoute = [this, WalkOn, TrialActor](const FString& Name, TFunction<bool()> Check)
	{
		return WalkOn(Name, { FVector(500, -4000, 0), FVector(1200, -4000, 0), FVector(1800, -4000, 0), FVector(2250, -4000, 0) }, Check, 45.0f);
	};
	Steps.Add(Act(TEXT("Start the trial again"), TEXT("TrialPlinth"), Interact, [TrialActor]() { const AMeridianTimeTrial* Trial = TrialActor(); return Trial && Trial->IsRunning(); }));
	Steps.Add(RunTrialRoute(TEXT("Run the trial (real movement): floor plate, the ceiling gate, ceiling plate, the finish, inside 14 s (side quest complete, best time kept)"),
		[this, TrialActor, Profile, PlayedCue]()
		{
			const AMeridianTimeTrial* Trial = TrialActor();
			int32 Best = 0;
			GetGameInstance()->GetSubsystem<UMeridianWorldStateSubsystem>()->GetInt(TEXT("Dream_TrialBestTenths"), Best);
			return Trial && Trial->GetFinishes() == 1 && Trial->GetLastTime() < 14.0f && Best == MeridianTrial::ToTenths(Trial->GetLastTime())
				&& SawMessage(TEXT("Trial complete")) && SawMessage(TEXT("Your best time")) && SawMessage(TEXT("Gate 1 of 2"))
				&& PlayedCue(TEXT("SW_TrialCheckpoint")) && PlayedCue(TEXT("SW_TrialFinish")) && QuestDone(TEXT("Quest.W07.TurningRoom"))
				&& Profile()->Journal.EvidenceIds.Contains(FName(TEXT("Evidence.W07.TurningShard")));
		}));
	{
		// Timing assist: untimed. The clock never runs out (well past the standard 14 s), then finish at leisure.
		TSharedRef<int32> BestBefore = MakeShared<int32>(0);
		FStep Step;
		Step.Name = TEXT("Timed challenges set to Untimed: start the trial and wait well past 14 s; it keeps running");
		Step.TimeoutSeconds = 30.0f;
		TSharedRef<int32> Phase = MakeShared<int32>(0);
		Step.Run = [this, Phase, BestBefore, TrialActor, SetTiming](double, FString& Note) -> EStatus
		{
			AMeridianTimeTrial* Trial = TrialActor();
			AMeridianCharacter* Player = GetPlayer();
			if (!Trial || !Player)
			{
				return EStatus::Running;
			}
			if (*Phase == 0)
			{
				SetTiming(EMeridianTimingAssist::Untimed, false);
				GetGameInstance()->GetSubsystem<UMeridianWorldStateSubsystem>()->GetInt(TEXT("Dream_TrialBestTenths"), *BestBefore);
				Note = Trial->Interact_Implementation(Player).ToString();
				*Phase = 1;
				return EStatus::Running;
			}
			Note = FString::Printf(TEXT("limit %.1f elapsed %.1f running %d"), Trial->GetLimit(), Trial->GetElapsed(), Trial->IsRunning() ? 1 : 0);
			if (!Trial->IsRunning() || Trial->GetLimit() != 0.0f || !SawMessage(TEXT("untimed")))
			{
				return EStatus::Failed;
			}
			return Trial->GetElapsed() > 16.0f ? EStatus::Passed : EStatus::Running;
		};
		Steps.Add(Step);
		Steps.Add(RunTrialRoute(TEXT("Finish the untimed run at leisure (a slower time does not replace the best)"),
			[this, TrialActor, BestBefore, SetTiming]()
			{
				const AMeridianTimeTrial* Trial = TrialActor();
				int32 Best = 0;
				GetGameInstance()->GetSubsystem<UMeridianWorldStateSubsystem>()->GetInt(TEXT("Dream_TrialBestTenths"), Best);
				if (Trial && Trial->GetFinishes() == 2)
				{
					SetTiming(EMeridianTimingAssist::Standard, false);
					return Best == *BestBefore && Trial->GetLastTime() > 16.0f;
				}
				return false;
			}));
	}
	Steps.Add(Act(TEXT("Waystone back to the arrival island (normal gravity)"), TEXT("WaystoneFromTurningRoom"), Interact,
		[this, PlayerNear, GravityIs]() { return PlayerNear(FVector(0, 0, 0), 200.0f) && GravityIs(-1.0f); }));
	Steps.Add(Act(TEXT("Cross the light bridge to the Inverted Garden"), TEXT("PathToGarden"), Interact, [PlayerNear]() { return PlayerNear(FVector(5500, 0, 0), 200.0f); }));

	Steps.Add(Enter(TEXT("Enter the garden"), TEXT("EnterGarden"), [this, InvertedGarden]() { return ObjectiveDone(InvertedGarden, TEXT("EnterGarden")); }));
	Steps.Add(Act(TEXT("Look through the time lens (the preview)"), TEXT("GardenLensTerrace"), Interact,
		[this, InvertedGarden]() { return ObjectiveDone(InvertedGarden, TEXT("ReadTheLens")) && SawMessage(TEXT("the vine across the gap was alive then")); }));
	Steps.Add(TurnAt(TEXT("Turn time at the lens: the past, and the living vine spans the gap"), TEXT("GardenLensTerrace"),
		[FieldIs, MatterSolid, PlayedCue](const FString&) { return FieldIs(TEXT("Field.Garden"), EGravity::Down, ETime::Past) && MatterSolid(TEXT("GardenVine"))
			&& PlayedCue(TEXT("SW_DreamTime")); }));
	Steps.Add(Act(TEXT("Settle the field at the reset stone: back to the present and the garden's start"), TEXT("GardenResetStone"), Interact,
		[this, FieldIs, MatterSolid, PlayerNear]() { return FieldIs(TEXT("Field.Garden"), EGravity::Down, ETime::Present) && !MatterSolid(TEXT("GardenVine"))
			&& PlayerNear(FVector(5500, 0, 0), 150.0f) && SawMessage(TEXT("settles back")); }));
	{
		// Negative control for the walks: without the vine the same walk drops into the gap, and fall recovery returns the player.
		TSharedRef<int32> Phase = MakeShared<int32>(0);
		TSharedRef<int32> RecoveredBefore = MakeShared<int32>(0);
		FStep Step;
		Step.Name = TEXT("Without the vine, the same walk falls into the gap; the player recovers to the terrace (no softlock)");
		Step.TimeoutSeconds = 30.0f;
		Step.Run = [this, Phase, RecoveredBefore](double, FString& Note) -> EStepStatus
		{
			AMeridianCharacter* Player = GetPlayer();
			if (!Player)
			{
				return EStepStatus::Running;
			}
			auto Recoveries = [this]()
			{
				int32 Count = 0;
				for (const FString& Message : GetGameInstance()->GetSubsystem<UMeridianFeedbackSubsystem>()->GetHistory())
				{
					Count += Message.Contains(TEXT("You recover your footing")) ? 1 : 0;
				}
				return Count;
			};
			const FVector Where = Player->GetActorLocation();
			Note = FString::Printf(TEXT("phase %d at (%.0f, %.0f, %.0f)"), *Phase, Where.X, Where.Y, Where.Z);
			if (*Phase == 0)
			{
				*RecoveredBefore = Recoveries();
				*Phase = 1;
			}
			if (*Phase == 1)
			{
				if (Where.Z < -300.0f)
				{
					*Phase = 2; // fell into the gap
					return EStepStatus::Running;
				}
				const FVector Target = FVector::Dist2D(Where, FVector(6700, 0, 0)) > 50.0f && Where.X < 6700.0f ? FVector(6700, 0, 0) : FVector(7700, 0, 0);
				Player->AddMovementInput((Target - Where).GetSafeNormal2D(), 1.0f);
				return FVector::Dist2D(Where, FVector(7700, 0, 0)) < 50.0f ? EStepStatus::Failed : EStepStatus::Running; // reaching the orchard = the gap held
			}
			return Recoveries() > *RecoveredBefore && Where.Z > -50.0f && Where.X > 5200.0f && Where.X < 6850.0f ? EStepStatus::Passed : EStepStatus::Running;
		};
		Steps.Add(Step);
	}
	Steps.Add(TurnAt(TEXT("Turn time again at the lens"), TEXT("GardenLensTerrace"),
		[FieldIs, MatterSolid](const FString&) { return FieldIs(TEXT("Field.Garden"), EGravity::Down, ETime::Past) && MatterSolid(TEXT("GardenVine")); }));
	Steps.Add(WalkTo(TEXT("Walk across the living vine to the orchard"), { FVector(6700, 0, 0), FVector(7700, 0, 0) }, -100.0f,
		[this, InvertedGarden]() { return ObjectiveDone(InvertedGarden, TEXT("CrossTheVine")); }));
	Steps.Add(TurnAt(TEXT("Turn gravity in the past: up into the inverted garden, but the tree is only a sapling"), TEXT("GardenAnchorLow"),
		[this, FieldIs, MatterSolid, PlayerAbove, InvertedGarden](const FString&) { return FieldIs(TEXT("Field.Garden"), EGravity::Up, ETime::Past) && PlayerAbove(1150.0f)
			&& !MatterSolid(TEXT("GardenTree")) && ObjectiveDone(InvertedGarden, TEXT("ReachInvertedGarden")); }));
	Steps.Add(TurnAt(TEXT("No way across yet: turn gravity back down (nothing is lost)"), TEXT("GardenAnchorHigh"),
		[FieldIs, PlayerAbove](const FString&) { return FieldIs(TEXT("Field.Garden"), EGravity::Down, ETime::Past) && !PlayerAbove(500.0f); }));
	Steps.Add(TurnAt(TEXT("Turn time at the orchard lens: the present (the vine fades behind you, the grown tree lies here)"), TEXT("GardenLensOrchard"),
		[FieldIs, MatterSolid](const FString&) { return FieldIs(TEXT("Field.Garden"), EGravity::Down, ETime::Present) && MatterSolid(TEXT("GardenTree"))
			&& !MatterSolid(TEXT("GardenVine")); }));
	Steps.Add(Act(TEXT("Take the compass memory (side quest starts)"), TEXT("CompassMemory"), Interact,
		[this]() { return ObjectiveDone(TEXT("Quest.W07.SymbolicMemories"), TEXT("FindCompassMemory")); }));
	Steps.Add(TurnAt(TEXT("Turn gravity in the present: the tree falls up and bridges the inverted garden"), TEXT("GardenAnchorLow"),
		[FieldIs, PlayerAbove, MatterAt](const FString&) { return FieldIs(TEXT("Field.Garden"), EGravity::Up, ETime::Present) && PlayerAbove(1150.0f)
			&& MatterAt(TEXT("GardenTree"), FVector(8900, 250, 1180)); }));
	Steps.Add(WalkTo(TEXT("Walk across the fallen tree to the memory bloom"), { FVector(9450, 250, 0) }, 1100.0f,
		[PlayerNear]() { return PlayerNear(FVector(9450, 250, 0), 80.0f); }));
	Steps.Add(Act(TEXT("Open the memory bloom (7.2 complete)"), TEXT("MemoryBloom"), Interact,
		[this, Profile, InvertedGarden]() { return QuestDone(InvertedGarden) && Profile()->Journal.EvidenceIds.Contains(FName(TEXT("Evidence.W07.GardenMemory"))); }));
	Steps.Add(Act(TEXT("Cross the light bridge to the Mirror City"), TEXT("PathToMirror"), Interact, [PlayerNear]() { return PlayerNear(FVector(11800, 0, 0), 200.0f); }));

	Steps.Add(Enter(TEXT("Enter the Mirror City"), TEXT("EnterMirrorCity"), [this, MirrorCity]() { return ObjectiveDone(MirrorCity, TEXT("EnterMirrorCity")); }));
	Steps.Add(Act(TEXT("Study the Cartographer's study in the city"), TEXT("MirrorStudyLower"), Interact, [this, MirrorCity]() { return ObjectiveDone(MirrorCity, TEXT("StudyLowerCity")); }));
	Steps.Add(Act(TEXT("Try to claim this city's door: it is the reflection, and the plate says why"), TEXT("MirrorDoorLower"), Interact,
		[this, MirrorCity]() { return SawMessage(TEXT("This city is the reflection")) && !ObjectiveDone(MirrorCity, TEXT("ClaimTheOriginal")); }));
	Steps.Add(TurnAt(TEXT("Turn gravity: up into the hanging city"), TEXT("MirrorAnchorLow"),
		[FieldIs, PlayerAbove](const FString&) { return FieldIs(TEXT("Field.Mirror"), EGravity::Up, ETime::Present) && PlayerAbove(1150.0f); }));
	Steps.Add(Act(TEXT("Claim before comparing both studies: refused"), TEXT("MirrorDoorUpper"), Interact,
		[this, MirrorCity]() { return SawMessage(TEXT("Compare both studies first")) && !ObjectiveDone(MirrorCity, TEXT("ClaimTheOriginal")); }));
	Steps.Add(Act(TEXT("Study the hanging city's study: its plate matches the Last Signal route"), TEXT("MirrorStudyUpper"), Interact,
		[this, MirrorCity]() { return ObjectiveDone(MirrorCity, TEXT("StudyUpperCity")); }));
	Steps.Add(Act(TEXT("Claim the original (7.3 complete) and meet the reflection"), TEXT("MirrorDoorUpper"), Interact,
		[this, Dialogue, Profile, MirrorCity]() { return QuestDone(MirrorCity) && Dialogue()->IsRunning()
			&& Profile()->Journal.EvidenceIds.Contains(FName(TEXT("Evidence.W07.CartographerMemory"))); }));
	Steps.Add(TalkThrough(TEXT("Keep the reflection: memories are not errors (a choice the finale remembers)"), TEXT("KeepReflection"),
		[Profile]() { const FName* Kept = Profile()->Narrative.ChoiceFlags.Find(TEXT("Choice.W07.Reflection")); return Kept && *Kept == FName(TEXT("Kept")); }));
	Steps.Add(Act(TEXT("Cross the light bridge to the Cloud Cathedral (7.4 starts)"), TEXT("PathToCathedral"), Interact,
		[PlayerNear, QuestActive, Convergence]() { return PlayerNear(FVector(16600, 0, 0), 200.0f) && QuestActive(Convergence); }));

	Steps.Add(Enter(TEXT("Enter the Cloud Cathedral"), TEXT("EnterCathedral"), [this, Convergence]() { return ObjectiveDone(Convergence, TEXT("EnterCathedral")); }));
	Steps.Add(Act(TEXT("Take the map memory (side quest complete)"), TEXT("MapMemory"), Interact,
		[this, Profile]() { return QuestDone(TEXT("Quest.W07.SymbolicMemories")) && Profile()->Journal.EvidenceIds.Contains(FName(TEXT("Evidence.W07.SymbolicMemories"))); }));
	Steps.Add(Act(TEXT("Read the plaque: the anchor is buried under the fallen scaffold"), TEXT("CathedralPlaque"), Interact,
		[this]() { return SawMessage(TEXT("buried under the fallen scaffold")); }));
	auto Sentinel = [this]() { return Cast<AMeridianDreamSentinel>(FindTagged(TEXT("CathedralSentinel"))); };
	TSharedRef<int32> SentinelAlerts = MakeShared<int32>(0);
	{
		// The guardian: walk toward the buried anchor in the present; the sentinel sees you and the dream folds you back.
		TSharedRef<int32> Phase = MakeShared<int32>(0);
		FStep Step;
		Step.Name = TEXT("In the present, walk toward the buried anchor: the sentinel sees you and the dream folds you back to the door");
		Step.TimeoutSeconds = 30.0f;
		Step.Run = [this, Phase, Sentinel, SentinelAlerts, PlayerNear, PlayedCue](double, FString& Note) -> EStatus
		{
			AMeridianDreamSentinel* Stone = Sentinel();
			AMeridianCharacter* Player = GetPlayer();
			if (!Stone || !Player)
			{
				return EStatus::Running;
			}
			Note = FString::Printf(TEXT("phase %d dormant %d suspicion %.2f alerts %d"), *Phase, Stone->IsDormant() ? 1 : 0, Stone->GetDetectorState().Suspicion, Stone->GetAlertCount());
			if (*Phase == 0)
			{
				*SentinelAlerts = Stone->GetAlertCount();
				Player->GetCharacterMovement()->StopMovementImmediately();
				Player->SetActorLocation(FVector(17850, 350, 110), false, nullptr, ETeleportType::TeleportPhysics);
				*Phase = 1;
				return EStatus::Running;
			}
			return !Stone->IsDormant() && Stone->GetAlertCount() == *SentinelAlerts + 1 && SawMessage(TEXT("It only stands in the present"))
				&& PlayerNear(FVector(16600, 0, 0), 150.0f) && PlayedCue(TEXT("SW_SentinelWake")) ? EStatus::Passed : EStatus::Running;
		};
		Steps.Add(Step);
	}
	Steps.Add(TurnAt(TEXT("Turn time at the nave lens: the past (the scaffold stands clear, the bell is not yet cast)"), TEXT("CathedralLensNave"),
		[FieldIs, MatterSolid](const FString&) { return FieldIs(TEXT("Field.Cathedral"), EGravity::Down, ETime::Past) && !MatterSolid(TEXT("CathedralScaffold"))
			&& MatterSolid(TEXT("CathedralScaffoldStanding")) && !MatterSolid(TEXT("CathedralBell")); }));
	{
		FStep Step;
		Step.Name = TEXT("In the past the sentinel's plinth is empty: it has not been carved yet");
		Step.Run = [Sentinel, SentinelAlerts](double, FString& Note) -> EStatus
		{
			const AMeridianDreamSentinel* Stone = Sentinel();
			*SentinelAlerts = Stone ? Stone->GetAlertCount() : 0;
			Note = Stone ? FString::Printf(TEXT("dormant %d hidden %d"), Stone->IsDormant() ? 1 : 0, Stone->IsHidden() ? 1 : 0) : TEXT("no sentinel");
			return Stone && Stone->IsDormant() && Stone->IsHidden() ? EStatus::Passed : EStatus::Running;
		};
		Steps.Add(Step);
	}
	Steps.Add(TurnAt(TEXT("Turn gravity at the cleared anchor: up into the vault"), TEXT("CathedralAnchorLow"),
		[this, FieldIs, PlayerAbove, Convergence](const FString&) { return FieldIs(TEXT("Field.Cathedral"), EGravity::Up, ETime::Past) && PlayerAbove(1150.0f)
			&& ObjectiveDone(Convergence, TEXT("ReachTheVault")); }));
	Steps.Add(TurnAt(TEXT("Turn time at the vault lens: the present, and the great bell hangs across the gap"), TEXT("CathedralLensVault"),
		[FieldIs, MatterSolid, MatterAt](const FString&) { return FieldIs(TEXT("Field.Cathedral"), EGravity::Up, ETime::Present) && MatterSolid(TEXT("CathedralBell"))
			&& MatterAt(TEXT("CathedralBell"), FVector(18850, 0, 1180)) && MatterSolid(TEXT("CathedralScaffold")); }));
	Steps.Add(TurnAt(TEXT("Try to drop back down now: refused, the fallen scaffold blocks the landing (no collision trap)"), TEXT("CathedralAnchorHigh"),
		[this, FieldIs, PlayerAbove](const FString& Result) { return Result.Contains(TEXT("AbilityRefusedHere")) && Result.Contains(TEXT("blocks your landing")) && SawMessage(TEXT("blocks your landing"))
			&& FieldIs(TEXT("Field.Cathedral"), EGravity::Up, ETime::Present) && PlayerAbove(1150.0f); }));
	Steps.Add(WalkTo(TEXT("Walk across the bell's beam to the observatory"), { FVector(18300, 0, 0), FVector(19500, 0, 0) }, 1100.0f,
		[this, Convergence]() { return ObjectiveDone(Convergence, TEXT("CrossTheBell")); }));
	{
		FStep Step;
		Step.Name = TEXT("The sentinel never saw the anchor or the vault: no new alert after the time turned");
		Step.Run = [Sentinel, SentinelAlerts](double, FString& Note) -> EStatus
		{
			const AMeridianDreamSentinel* Stone = Sentinel();
			Note = Stone ? FString::Printf(TEXT("alerts %d (was %d), dormant %d"), Stone->GetAlertCount(), *SentinelAlerts, Stone->IsDormant() ? 1 : 0) : TEXT("no sentinel");
			return Stone && Stone->GetAlertCount() == *SentinelAlerts && !Stone->IsDormant() ? EStatus::Passed : EStatus::Failed;
		};
		Steps.Add(Step);
	}
	Steps.Add(Act(TEXT("Read the Convergence interface"), TEXT("ConvergenceInterface"), Interact,
		[this, Convergence]() { return ObjectiveDone(Convergence, TEXT("ReadTheInterface")) && SawMessage(TEXT("an older crack")); }));
	Steps.Add(Act(TEXT("Step through the observatory's return gate"), TEXT("ObservatoryGate"), Interact,
		[this, Convergence]() { return ObjectiveDone(Convergence, TEXT("ReturnThroughGate")); }));
	Steps.Add(ArriveIn(TEXT("Portal travel: back in the hub from Dreamwalker"), TEXT("L_Meridian_Hub"), MeridianTags::World_W00_Meridian));
	Steps.Add(Act(TEXT("Navigation gallery still dark"), TEXT("NavigationGalleryDoor"), Interact, [this]() { return SawMessage(TEXT("navigation gallery is dark")); }));
	Steps.Add(Act(TEXT("Install the interface by the navigation table (chapter 7 complete, rule mastery recorded)"), TEXT("InterfaceSocket"), Interact,
		[this, Profile, Convergence]()
		{
			FName Mastery;
			GetGameInstance()->GetSubsystem<UMeridianWorldStateSubsystem>()->GetEnum(TEXT("Dreamwalker_RuleMastery"), Mastery);
			return QuestDone(Convergence) && Mastery == FName(TEXT("Mastered")) && Profile()->Hub.UnlockedRoomIds.Contains(FName(TEXT("Hub.NavigationGallery")))
				&& Profile()->WorldProgress.UnlockedWorldIds.HasTagExact(MeridianTags::World_W08_Primeval)
				&& Profile()->Journal.EvidenceIds.Contains(FName(TEXT("Evidence.W07.ConvergencePlan")));
		}));
	Steps.Add(Act(TEXT("Navigation gallery opens"), TEXT("NavigationGalleryDoor"), Interact, [this]() { return SawMessage(TEXT("navigation gallery opens")); }));

	// --- Chapter 8: Primeval ---
	auto HasW08Sign = [Profile](const TCHAR* Species, EMeridianSignKind Kind)
	{
		return Profile()->Journal.EvidenceIds.Contains(MeridianEcology::SignEvidenceId(FName(Species), Kind, TEXT("W08")));
	};
	auto GuardianActor = [this]() { return Cast<AMeridianSecurityDetector>(FindTagged(TEXT("Guardian"))); };
	// Stand at Location and keep watching Tag with the world ability (cooldown permitting) until Check passes.
	auto WatchFrom = [this](const FString& Name, FVector Location, const TCHAR* Tag, TFunction<bool()> Check)
	{
		TSharedRef<bool> bPlaced = MakeShared<bool>(false);
		FStep Step;
		Step.Name = Name;
		Step.TimeoutSeconds = 60.0f;
		Step.Run = [this, bPlaced, Location, Tag, Check](double Elapsed, FString& Note) -> EStepStatus
		{
			AMeridianCharacter* Player = GetPlayer();
			const AActor* Target = FindTagged(Tag);
			if (!Player || !Target)
			{
				return EStepStatus::Running;
			}
			if (!*bPlaced)
			{
				Player->GetCharacterMovement()->StopMovementImmediately();
				Player->SetActorLocation(Location, false, nullptr, ETeleportType::TeleportPhysics);
				*bPlaced = true;
				return EStepStatus::Running;
			}
			if (Check())
			{
				return EStepStatus::Passed;
			}
			if (APlayerController* Controller = Cast<APlayerController>(Player->GetController()))
			{
				Controller->SetControlRotation((Target->GetActorLocation() - (Player->GetActorLocation() + FVector(0, 0, 60))).Rotation());
			}
			const UMeridianAbilityDefinition* Ability = Player->GetCurrentWorldAbility();
			if (Elapsed > AutoplaySettleSeconds && Ability && Player->Abilities->GetCooldownRemaining(Ability->AbilityId) <= 0.0f)
			{
				Note = Player->UseWorldAbility().ToString() + FString::Printf(TEXT(" target at %.0f cm"), FVector::Dist2D(Player->GetActorLocation(), Target->GetActorLocation()));
			}
			return EStepStatus::Running;
		};
		return Step;
	};
	const TCHAR* BeforeTheMap = TEXT("Quest.W08.BeforeTheMap");
	const TCHAR* Herds = TEXT("Quest.W08.HerdsAtTheRiver");
	const TCHAR* Station = TEXT("Quest.W08.FieldStation");
	const TCHAR* Oldest = TEXT("Quest.W08.OldestAnchor");
	const TCHAR* Guardian = TEXT("Quest.W08.GuardianOfTheBasin");

	Steps.Add(Act(TEXT("Activate the Primeval gate (8.1 starts)"), TEXT("PrimevalGate"), Interact, [QuestActive, BeforeTheMap]() { return QuestActive(BeforeTheMap); }));
	Steps.Add(ArriveIn(TEXT("Portal travel: the fern floodplain loaded, arrival completed"), TEXT("L_W08_Primeval"), MeridianTags::World_W08_Primeval));
	{
		FStep Step;
		Step.Name = TEXT("Basin audio: insects, water and a far herd fade in, the theme carries on without restarting");
		Step.Run = ThemeContinues(TEXT("Audio.W08.Floodplain"), TEXT("Basin"));
		Steps.Add(Step);
	}
	{
		FStep Step;
		Step.Name = TEXT("The kept reflection is remembered on arrival");
		Step.Run = [this](double, FString&) { return SawMessage(TEXT("I'll keep the door")) && !SawMessage(TEXT("The reflection is at rest")) ? EStatus::Passed : EStatus::Running; };
		Steps.Add(Step);
	}
	{
		FStep Step;
		Step.Name = TEXT("The crew marked the river crossings: Mara on the radio in the basin");
		Step.Run = [this](double, FString&) { return SawMessage(TEXT("marked the river crossings")) && !SawMessage(TEXT("No one speaks")) ? EStatus::Passed : EStatus::Running; };
		Steps.Add(Step);
	}
	Steps.Add(Enter(TEXT("Step into the basin"), TEXT("EnterBasin"), [this, BeforeTheMap]() { return ObjectiveDone(BeforeTheMap, TEXT("EnterBasin")); }));
	Steps.Add(Act(TEXT("The field kit waits until the ground has been read"), TEXT("FieldKit"), Interact,
		[this, Profile]() { return SawMessage(TEXT("Read the ground first")) && !Profile()->Player.UnlockedAbilities.HasTagExact(MeridianTags::Ability_FieldStudy); }));
	Steps.Add(Act(TEXT("Read the tracks (a track sign: possible)"), TEXT("TriceratopsTracks"), Interact,
		[this, HasW08Sign, BeforeTheMap]() { return ObjectiveDone(BeforeTheMap, TEXT("ReadTracks")) && HasW08Sign(TEXT("Triceratops"), EMeridianSignKind::Track)
			&& SawMessage(TEXT("Triceratops: possible")); }));
	Steps.Add(Act(TEXT("Read the browsed cycads (a feeding sign)"), TEXT("BrowsedCycads"), Interact,
		[this, HasW08Sign, BeforeTheMap]() { return ObjectiveDone(BeforeTheMap, TEXT("ReadFeedingSign")) && HasW08Sign(TEXT("Triceratops"), EMeridianSignKind::Feeding); }));
	Steps.Add(Act(TEXT("Open the field kit: Field Study learned the moment it is taught"), TEXT("FieldKit"), Interact,
		[this, Profile, BeforeTheMap]() { return ObjectiveDone(BeforeTheMap, TEXT("OpenFieldKit")) && Profile()->Player.UnlockedAbilities.HasTagExact(MeridianTags::Ability_FieldStudy); }));
	Steps.Add(Act(TEXT("Try to file the dossier on two signs: refused, not enough yet"), TEXT("DossierTable"), Interact,
		[this, BeforeTheMap]() { return SawMessage(TEXT("Not enough to file yet")) && !ObjectiveDone(BeforeTheMap, TEXT("FileFirstDossier")); }));
	Steps.Add(Act(TEXT("Field Study at the camp: the herd is out of sight behind the ferns, but its call is recorded"), TEXT("DossierTable"), UseAbility,
		[HasW08Sign, PlayedCue]() { return HasW08Sign(TEXT("Triceratops"), EMeridianSignKind::Call) && !HasW08Sign(TEXT("Triceratops"), EMeridianSignKind::Sighting)
			&& PlayedCue(TEXT("SW_FieldStudy")); }));
	Steps.Add(Act(TEXT("File the first dossier: track + feeding sign + call = probable (8.1 complete)"), TEXT("DossierTable"), Interact,
		[this, BeforeTheMap]() { return QuestDone(BeforeTheMap) && SawMessage(TEXT("Triceratops, probable")); }));

	// Side mission (decision 0022): Fossil Map. Three outcrops, then the comparison.
	Steps.Add(Act(TEXT("Map the west outcrop (Fossil Map starts)"), TEXT("OutcropWest"), Interact,
		[this]() { return ObjectiveDone(TEXT("Quest.W08.FossilMap"), TEXT("MapFirstOutcrop")); }));
	Steps.Add(Act(TEXT("Compare with one outcrop mapped: refused"), TEXT("FossilMapBoard"), Interact,
		[this]() { return SawMessage(TEXT("needs all three outcrops")) && !ObjectiveDone(TEXT("Quest.W08.FossilMap"), TEXT("CompareTheLayers")); }));
	Steps.Add(Act(TEXT("Map the north outcrop"), TEXT("OutcropNorth"), Interact,
		[this]() { return ObjectiveDone(TEXT("Quest.W08.FossilMap"), TEXT("MapSecondOutcrop")); }));
	Steps.Add(Act(TEXT("Map the east outcrop"), TEXT("OutcropEast"), Interact,
		[this]() { return ObjectiveDone(TEXT("Quest.W08.FossilMap"), TEXT("MapThirdOutcrop")); }));
	Steps.Add(Act(TEXT("Compare the layers: one ash fall under the whole floodplain (Fossil Map complete)"), TEXT("FossilMapBoard"), Interact,
		[this, Profile]() { return QuestDone(TEXT("Quest.W08.FossilMap")) && Profile()->Journal.EvidenceIds.Contains(FName(TEXT("Evidence.W08.FossilMap"))); }));

	// Side mission (decision 0024): Environment Tracks.
	Steps.Add(Act(TEXT("Read the flood line (Environment Tracks start)"), TEXT("FloodLine"), Interact,
		[this]() { return ObjectiveDone(TEXT("Quest.W08.EnvironmentTracks"), TEXT("ReadTheFloodLine")); }));
	Steps.Add(Act(TEXT("Read the burnt ferns"), TEXT("BurntFerns"), Interact,
		[this]() { return ObjectiveDone(TEXT("Quest.W08.EnvironmentTracks"), TEXT("ReadTheBurntFerns")); }));
	Steps.Add(Act(TEXT("Read the ash drift (Environment Tracks complete)"), TEXT("AshDrift"), Interact,
		[this, Profile]() { return QuestDone(TEXT("Quest.W08.EnvironmentTracks")) && Profile()->Journal.EvidenceIds.Contains(FName(TEXT("Evidence.W08.EnvironmentTracks"))); }));

	// --- The basin roster (decision 0019): read each species' sign, then a Field Study sighting from a respectful distance.
	auto Undisturbed = [this](const TCHAR* Tag) { const AMeridianWildlife* Animal = Cast<AMeridianWildlife>(FindTagged(Tag)); return Animal && Animal->GetAwareness().Disturbances == 0; };
	Steps.Add(Act(TEXT("Read the huge round prints: a sauropod (the roster side quest starts)"), TEXT("BrachiosaurTracks"), Interact,
		[this, HasW08Sign]() { return HasW08Sign(TEXT("Brachiosaurus"), EMeridianSignKind::Track)
			&& GetGameInstance()->GetSubsystem<UMeridianQuestSubsystem>()->GetQuestState(TEXT("Quest.W08.BasinRoster")) == EMeridianQuestState::Active; }));
	Steps.Add(WatchFrom(TEXT("Field Study on the Brachiosaurus pair from thirteen metres: filed, not disturbed"), FVector(1200, 400, 110), TEXT("BrachiosaurusA"),
		[this, HasW08Sign, Undisturbed]() { return HasW08Sign(TEXT("Brachiosaurus"), EMeridianSignKind::Sighting) && Undisturbed(TEXT("BrachiosaurusA"))
			&& ObjectiveDone(TEXT("Quest.W08.BasinRoster"), TEXT("ObserveBrachiosaurus")) && SawMessage(TEXT("head twelve metres up")); }));
	Steps.Add(Act(TEXT("Read the cropped ferns: a low browser"), TEXT("CroppedFerns"), Interact,
		[this, HasW08Sign]() { return HasW08Sign(TEXT("Stegosaurus"), EMeridianSignKind::Feeding); }));
	Steps.Add(WatchFrom(TEXT("Field Study on the Stegosaurus from a respectful distance: filed, not disturbed"), FVector(6600, -700, 110), TEXT("Stegosaurus"),
		[this, HasW08Sign, Undisturbed]() { return HasW08Sign(TEXT("Stegosaurus"), EMeridianSignKind::Sighting) && Undisturbed(TEXT("Stegosaurus"))
			&& ObjectiveDone(TEXT("Quest.W08.BasinRoster"), TEXT("ObserveStegosaurus")); }));
	{
		// Too close to the Stegosaurus: it turns side-on and swings its tail (a warning that never harms).
		TSharedRef<bool> bPlaced = MakeShared<bool>(false);
		FStep Step;
		Step.Name = TEXT("Walk up close to the Stegosaurus: it turns side-on, raises its tail and swings it as a warning (never harms)");
		Step.TimeoutSeconds = 20.0f;
		Step.Run = [this, bPlaced](double, FString& Note) -> EStatus
		{
			AMeridianCharacter* Player = GetPlayer();
			const AMeridianWildlife* Stego = Cast<AMeridianWildlife>(FindTagged(TEXT("Stegosaurus")));
			if (!Player || !Stego)
			{
				return EStatus::Running;
			}
			if (!*bPlaced)
			{
				const FVector Where = Stego->GetActorLocation();
				Player->GetCharacterMovement()->StopMovementImmediately();
				Player->SetActorLocation(FVector(Where.X, Where.Y + 380.0f, 110.0f), false, nullptr, ETeleportType::TeleportPhysics);
				*bPlaced = true;
				return EStatus::Running;
			}
			Note = FString::Printf(TEXT("disturbances %d"), Stego->GetAwareness().Disturbances);
			return SawMessage(TEXT("raises its tail")) && SawMessage(TEXT("The tail swings")) ? EStatus::Passed : EStatus::Running;
		};
		Steps.Add(Step);
	}
	Steps.Add(Act(TEXT("Read the tracks at the waterline: something at home in the shallows"), TEXT("SpinosaurTracks"), Interact,
		[this, HasW08Sign]() { return HasW08Sign(TEXT("Spinosaurus"), EMeridianSignKind::Track); }));
	Steps.Add(WatchFrom(TEXT("Field Study on the Spinosaurus at the river mouth: filed with its interpretation labelled (roster complete)"), FVector(7900, 400, 110), TEXT("Spinosaurus"),
		[this, HasW08Sign, Undisturbed, Profile]() { return HasW08Sign(TEXT("Spinosaurus"), EMeridianSignKind::Sighting) && Undisturbed(TEXT("Spinosaurus"))
			&& SawMessage(TEXT("Interpretation, not certainty")) && QuestDone(TEXT("Quest.W08.BasinRoster"))
			&& Profile()->Journal.EvidenceIds.Contains(FName(TEXT("Evidence.W08.BasinRoster"))); }));

	Steps.Add(Enter(TEXT("Reach the river blind"), TEXT("ReachRiver"), [this, Herds]() { return ObjectiveDone(Herds, TEXT("ReachRiver")); }));
	Steps.Add(Act(TEXT("The migration log waits for a sighting"), TEXT("MigrationLog"), Interact,
		[this, Herds]() { return SawMessage(TEXT("Nothing to log yet")) && !ObjectiveDone(Herds, TEXT("LogTheHerd")); }));
	Steps.Add(WatchFrom(TEXT("Watch the crossing from the blind with Field Study: a sighting from a respectful distance"), FVector(5000, -1400, 110), TEXT("TriceratopsA"),
		[this, HasW08Sign]() { const AMeridianWildlife* Trike = Cast<AMeridianWildlife>(FindTagged(TEXT("TriceratopsA")));
			return HasW08Sign(TEXT("Triceratops"), EMeridianSignKind::Sighting) && Trike && Trike->GetAwareness().Disturbances == 0; }));
	Steps.Add(Act(TEXT("Log the migration (nobody spooked the herd)"), TEXT("MigrationLog"), Interact, [this, Herds]() { return ObjectiveDone(Herds, TEXT("LogTheHerd")); }));
	Steps.Add(Act(TEXT("Place the camera trap on the crossing"), TEXT("RiverCameraTrap"), Interact,
		[this, Herds]() { const AMeridianCameraTrap* Trap = Cast<AMeridianCameraTrap>(FindTagged(TEXT("RiverCameraTrap")));
			return Trap && Trap->IsPlaced() && ObjectiveDone(Herds, TEXT("PlaceCameraTrap")); }));
	{
		// Place it and withdraw: a herd that notices someone standing on its route stops to watch them (and never reaches the trap).
		TSharedRef<bool> bWithdrawn = MakeShared<bool>(false);
		FStep Step;
		Step.Name = TEXT("Withdraw to the blind; the herd walks past the trap and is photographed (8.2 complete)");
		Step.TimeoutSeconds = 90.0f;
		Step.Run = [this, HasW08Sign, Profile, Herds, bWithdrawn](double, FString& Note) -> EStatus
		{
			AMeridianCharacter* Player = GetPlayer();
			if (!Player)
			{
				return EStatus::Running;
			}
			if (!*bWithdrawn)
			{
				Player->GetCharacterMovement()->StopMovementImmediately();
				Player->SetActorLocation(FVector(5000, -1400, 110), false, nullptr, ETeleportType::TeleportPhysics);
				*bWithdrawn = true;
				return EStatus::Running;
			}
			Note.Reset();
			for (const TCHAR* Tag : { TEXT("TriceratopsA"), TEXT("TriceratopsB") })
			{
				if (const AMeridianWildlife* Trike = Cast<AMeridianWildlife>(FindTagged(Tag)))
				{
					Note += FString::Printf(TEXT("%s at (%.0f, %.0f) state %d disturbed %d; "), Tag, Trike->GetActorLocation().X, Trike->GetActorLocation().Y,
						static_cast<int32>(Trike->GetAwareness().State), Trike->GetAwareness().Disturbances);
				}
			}
			return HasW08Sign(TEXT("Triceratops"), EMeridianSignKind::CameraTrap) && QuestDone(Herds)
				&& Profile()->Journal.EvidenceIds.Contains(FName(TEXT("Evidence.W08.MigrationRoute"))) ? EStatus::Passed : EStatus::Running;
		};
		Steps.Add(Step);
	}
	Steps.Add(Act(TEXT("Find the damaged research drone (side quest starts)"), TEXT("DamagedDrone"), Interact,
		[this]() { return ObjectiveDone(TEXT("Quest.W08.ResearchDrone"), TEXT("FindDrone")); }));
	Steps.Add(Act(TEXT("Recover its log (side quest complete)"), TEXT("DroneLogCase"), Interact,
		[this, Profile]() { return QuestDone(TEXT("Quest.W08.ResearchDrone")) && Profile()->Journal.EvidenceIds.Contains(FName(TEXT("Evidence.W08.DroneLog"))); }));

	Steps.Add(Enter(TEXT("Reach the abandoned field station"), TEXT("ReachStation"), [this, Station]() { return ObjectiveDone(Station, TEXT("ReachStation")); }));
	Steps.Add(Act(TEXT("The fossil column needs the scanner first"), TEXT("FossilRecord"), Interact, [this]() { return SawMessage(TEXT("needs the scanner")); }));
	Steps.Add(Act(TEXT("Recover the equipment"), TEXT("StationCrate"), Interact, [this, Station]() { return ObjectiveDone(Station, TEXT("RecoverEquipment")); }));
	Steps.Add(Act(TEXT("Study the fossil column: Meridian alloy in rock older than the Meridian"), TEXT("FossilRecord"), Interact,
		[this, Station]() { return ObjectiveDone(Station, TEXT("StudyFossilRecord")) && SawMessage(TEXT("far older than the Meridian")); }));
	Steps.Add(Act(TEXT("Call the researcher (8.3 complete)"), TEXT("StationRadio"), Interact,
		[this, Dialogue, Profile, Station]() { return QuestDone(Station) && Dialogue()->IsRunning() && Profile()->Journal.EvidenceIds.Contains(FName(TEXT("Evidence.W08.FossilAnomaly"))); }));
	Steps.Add(TalkThrough(TEXT("Protect the nesting grounds first: a basin choice the world shows"), TEXT("ProtectNests"),
		[Profile]() { const FName* Priority = Profile()->Narrative.ChoiceFlags.Find(TEXT("Choice.W08.BasinPriority")); return Priority && *Priority == FName(TEXT("Nests")); }));
	{
		FStep Step;
		Step.Name = TEXT("The cordon goes up round the nests; the station and the instrument stay as they were");
		Step.Run = [Shown](double, FString&) -> EStatus
		{
			return Shown(TEXT("NestCordon")) && Shown(TEXT("StationTentsOld")) && !Shown(TEXT("StationTentsNew")) && !Shown(TEXT("InstrumentCase")) ? EStatus::Passed : EStatus::Running;
		};
		Steps.Add(Step);
	}

	Steps.Add(Enter(TEXT("Enter the fossil corridor"), TEXT("EnterFossilCorridor"), [this, Oldest]() { return ObjectiveDone(Oldest, TEXT("EnterFossilCorridor")); }));
	Steps.Add(WatchFrom(TEXT("Field Study on the small dromaeosaur: labelled at its true size"), FVector(11800, -200, 110), TEXT("Velociraptor"),
		[this, HasW08Sign]() { return HasW08Sign(TEXT("Velociraptor"), EMeridianSignKind::Sighting) && SawMessage(TEXT("turkey-sized")); }));
	Steps.Add(Act(TEXT("The Anchor waits until the strata are mapped"), TEXT("OldestAnchor"), Interact, [this]() { return SawMessage(TEXT("Map the strata first")); }));
	Steps.Add(Act(TEXT("Map the strata: the glass band runs through every layer"), TEXT("FossilStrata"), Interact, [this, Oldest]() { return ObjectiveDone(Oldest, TEXT("MapTheStrata")); }));
	Steps.Add(Enter(TEXT("Reach the oldest Anchor"), TEXT("ReachTheOldestAnchor"), [this, Oldest]() { return ObjectiveDone(Oldest, TEXT("ReachTheOldestAnchor")); }));
	Steps.Add(Act(TEXT("Recover the Anchor core: the first fracture predates the Convergence Attempt (8.4 complete)"), TEXT("OldestAnchor"), Interact,
		[this, Profile, Oldest]() { return QuestDone(Oldest) && Profile()->Journal.EvidenceIds.Contains(FName(TEXT("Evidence.W08.FirstFracture"))); }));

	Steps.Add(Act(TEXT("Read the huge tracks: the guardian's territory"), TEXT("TyrannosaurTracks"), Interact,
		[this, HasW08Sign, Guardian]() { return ObjectiveDone(Guardian, TEXT("ReadTheTerritory")) && HasW08Sign(TEXT("Tyrannosaurus"), EMeridianSignKind::Track); }));
	{
		// Step into its path: it telegraphs (stops to listen), notices, rumbles, and the player backs off to the edge unharmed.
		TSharedRef<int32> Phase = MakeShared<int32>(0);
		TSharedRef<int32> AlertsBefore = MakeShared<int32>(0);
		FStep Step;
		Step.Name = TEXT("Walk into the guardian's view: it stops to listen, then notices; you back away to the edge, unharmed");
		Step.TimeoutSeconds = 60.0f;
		Step.Run = [this, Phase, AlertsBefore, GuardianActor, PlayerNear, PlayedCue](double, FString& Note) -> EStatus
		{
			AMeridianSecurityDetector* Rex = GuardianActor();
			AMeridianCharacter* Player = GetPlayer();
			if (!Rex || !Player)
			{
				return EStatus::Running;
			}
			const FVector Where = Rex->GetActorLocation();
			Note = FString::Printf(TEXT("phase %d guardian at (%.0f, %.0f) suspicion %.2f alerts %d"), *Phase, Where.X, Where.Y, Rex->GetDetectorState().Suspicion, Rex->GetAlertCount());
			if (*Phase == 0)
			{
				if (FMath::Abs(Where.Y) > 500.0f)
				{
					return EStatus::Running; // wait until it is mid-patrol, so the spot ahead of it is on solid ground
				}
				*AlertsBefore = Rex->GetAlertCount();
				const FVector Ahead = Where + Rex->GetActorForwardVector().GetSafeNormal2D() * 900.0f;
				Player->GetCharacterMovement()->StopMovementImmediately();
				Player->SetActorLocation(FVector(Ahead.X, Ahead.Y, 110.0f), false, nullptr, ETeleportType::TeleportPhysics);
				*Phase = 1;
				return EStatus::Running;
			}
			return Rex->GetAlertCount() > *AlertsBefore && SawMessage(TEXT("stopped to listen")) && SawMessage(TEXT("loses interest"))
				&& PlayerNear(FVector(14800, 0, 0), 150.0f) && PlayedCue(TEXT("SW_GuardianRumble")) ? EStatus::Passed : EStatus::Running;
		};
		Steps.Add(Step);
	}
	{
		// The chase (decision 0018 P3): seen far off, it charges; run east through the rock gap (too narrow for it) and it
		// gives up. Then back to the west edge for the unseen crossing.
		TSharedRef<int32> Phase = MakeShared<int32>(0);
		TSharedRef<int32> AlertsBefore = MakeShared<int32>(0);
		TSharedRef<int32> EscapesBefore = MakeShared<int32>(0);
		FStep Step;
		Step.Name = TEXT("The chase: seen far off, the guardian charges; run east through the rock gap (real movement), too narrow for it, and it gives up");
		Step.TimeoutSeconds = 90.0f;
		Step.Run = [this, Phase, AlertsBefore, EscapesBefore, GuardianActor, PlayedCue](double, FString& Note) -> EStatus
		{
			AMeridianSecurityDetector* Rex = GuardianActor();
			AMeridianCharacter* Player = GetPlayer();
			if (!Rex || !Player)
			{
				return EStatus::Running;
			}
			const FVector Where = Rex->GetActorLocation();
			const FVector Me = Player->GetActorLocation();
			Note = FString::Printf(TEXT("phase %d guardian (%.0f, %.0f) state %d pursuing %d escapes %d alerts %d player (%.0f, %.0f)"), *Phase, Where.X, Where.Y,
				static_cast<int32>(Rex->GetDetectorState().State), Rex->IsPursuing() ? 1 : 0, Rex->GetEscapes(), Rex->GetAlertCount(), Me.X, Me.Y);
			if (*Phase == 0)
			{
				// Wait until it walks north through the south of its patrol, calm; then stand fourteen metres ahead of it.
				if (Rex->GetActorForwardVector().Y < 0.9f || Where.Y < -1450.0f || Where.Y > -1300.0f
					|| Rex->GetDetectorState().State != EMeridianAlertState::Unaware || Rex->IsPursuing())
				{
					return EStatus::Running;
				}
				*AlertsBefore = Rex->GetAlertCount();
				*EscapesBefore = Rex->GetEscapes();
				Player->GetCharacterMovement()->StopMovementImmediately();
				Player->SetActorLocation(FVector(16500.0f, Where.Y + 1400.0f, 110.0f), false, nullptr, ETeleportType::TeleportPhysics);
				*Phase = 1;
				return EStatus::Running;
			}
			if (*Phase == 1)
			{
				if (Rex->IsPursuing())
				{
					*Phase = 2;
				}
				return Rex->GetAlertCount() > *AlertsBefore ? EStatus::Failed : EStatus::Running;
			}
			if (*Phase == 2)
			{
				const FVector Safe(18175.0f, 0.0f, 0.0f);
				if (Rex->IsPursuing() && FVector::Dist2D(Me, Safe) > 50.0f)
				{
					const FVector Goal = Me.X < 17500.0f ? FVector(17500.0f, 0.0f, 0.0f) : Safe;
					Player->AddMovementInput((Goal - Me).GetSafeNormal2D(), 1.0f); // real movement
					return EStatus::Running;
				}
				*Phase = 3;
			}
			if (!Rex->IsPursuing() && Rex->GetEscapes() == *EscapesBefore + 1 && Rex->GetAlertCount() == *AlertsBefore
				&& SawMessage(TEXT("The tyrannosaur commits")) && SawMessage(TEXT("It slams against the rocks")) && PlayedCue(TEXT("SW_GuardianCharge")) && Me.X > 18050.0f)
			{
				Player->GetCharacterMovement()->StopMovementImmediately();
				Player->SetActorLocation(FVector(14800.0f, 0.0f, 110.0f), false, nullptr, ETeleportType::TeleportPhysics); // back to the west edge
				return EStatus::Passed;
			}
			return EStatus::Running;
		};
		Steps.Add(Step);
	}
	{
		FStep Step;
		Step.Name = TEXT("Wait at the edge until the guardian has calmed and is walking north, away from the crossing");
		Step.TimeoutSeconds = 90.0f; // two full patrol cycles
		Step.Run = [GuardianActor](double, FString& Note) -> EStatus
		{
			const AMeridianSecurityDetector* Rex = GuardianActor();
			if (!Rex)
			{
				return EStatus::Running;
			}
			const FVector Where = Rex->GetActorLocation();
			const bool bNorthbound = Rex->GetActorForwardVector().Y > 0.9f;
			Note = FString::Printf(TEXT("guardian at (%.0f, %.0f) northbound=%d state=%d"), Where.X, Where.Y, bNorthbound ? 1 : 0, static_cast<int32>(Rex->GetDetectorState().State));
			return bNorthbound && Where.Y > 250.0f && Where.Y < 600.0f && Rex->GetDetectorState().State == EMeridianAlertState::Unaware ? EStatus::Passed : EStatus::Running;
		};
		Steps.Add(Step);
	}
	{
		Steps.Add(WalkTo(TEXT("Cross the ash field behind it, past the boulders and through the rock gap (real movement): unseen"), { FVector(18500, 0, 0) }, -100.0f,
			[this, Guardian]() { return ObjectiveDone(Guardian, TEXT("CrossTheTerritory")); }));
		FStep Step;
		Step.Name = TEXT("The crossing went unnoticed: no new alert");
		Step.Run = [GuardianActor](double, FString& Note) -> EStatus
		{
			const AMeridianSecurityDetector* Rex = GuardianActor();
			Note = Rex ? FString::Printf(TEXT("alerts %d chases %d"), Rex->GetAlertCount(), Rex->GetPursuits()) : TEXT("no guardian");
			return Rex && Rex->GetAlertCount() == 1 && Rex->GetPursuits() == 2 ? EStatus::Passed : EStatus::Failed; // one catch, one escape, no new chase
		};
		Steps.Add(Step);
	}
	Steps.Add(Act(TEXT("Step through the far return gate"), TEXT("GuardianGate"), Interact, [this, Guardian]() { return ObjectiveDone(Guardian, TEXT("ReturnThroughGate")); }));
	Steps.Add(ArriveIn(TEXT("Portal travel: back in the hub from the basin"), TEXT("L_Meridian_Hub"), MeridianTags::World_W00_Meridian));
	Steps.Add(Act(TEXT("Workshop still locked"), TEXT("WorkshopDoor"), Interact, [this]() { return SawMessage(TEXT("workshop is locked")); }));
	Steps.Add(Act(TEXT("Archive the basin's research (chapter 8 complete)"), TEXT("PrimevalArchiveDesk"), Interact,
		[this, Profile, Guardian]() { return QuestDone(Guardian) && Profile()->Hub.UnlockedRoomIds.Contains(FName(TEXT("Hub.Workshop")))
			&& Profile()->Journal.EvidenceIds.Contains(FName(TEXT("Evidence.W08.BasinDossier"))); }));
	Steps.Add(Act(TEXT("Workshop opens"), TEXT("WorkshopDoor"), Interact, [this]() { return SawMessage(TEXT("workshop opens")); }));

	// --- Finale: The Convergence ---
	const TCHAR* Finale = TEXT("Quest.W00.Convergence");
	auto ConvergenceChoice = [this]()
	{
		FName Value;
		GetGameInstance()->GetSubsystem<UMeridianWorldStateSubsystem>()->GetEnum(TEXT("Convergence_Choice"), Value);
		return Value;
	};
	{
		FStep Step;
		Step.Name = TEXT("The finale begins: the worlds overlap inside the Meridian (roots, a rail line, rain from nowhere)");
		Step.Run = [QuestActive, Shown, Finale](double, FString&) -> EStatus
		{
			return QuestActive(Finale) && Shown(TEXT("OverlapRoots")) && Shown(TEXT("OverlapRail")) && Shown(TEXT("OverlapRain")) ? EStatus::Passed : EStatus::Running;
		};
		Steps.Add(Step);
	}
	Steps.Add(Act(TEXT("The core waits for a decision"), TEXT("ConvergenceCore"), Interact, [this]() { return SawMessage(TEXT("waits for a decision at the table")); }));
	Steps.Add(Enter(TEXT("Walk into the concourse: the overlap is seen"), TEXT("SeeTheOverlap"),
		[this, Finale]() { return ObjectiveDone(Finale, TEXT("SeeTheOverlap")) && SawMessage(TEXT("The worlds are overlapping")); }));
	Steps.Add(Act(TEXT("Open the Convergence table (rule mastery from Dreamwalker unlocks it)"), TEXT("ConvergenceTable"), Interact,
		[this, Dialogue, Finale]() { return ObjectiveDone(Finale, TEXT("OpenTheConvergence")) && Dialogue()->IsRunning(); }));
	Steps.Add(TalkThrough(TEXT("Say 'not yet': nothing is decided, and the table can be revisited"), TEXT("NotYet"),
		[ConvergenceChoice]() { return ConvergenceChoice() == FName(TEXT("Undecided")); }));
	Steps.Add(Act(TEXT("Return to the table"), TEXT("ConvergenceTable"), Interact, [Dialogue]() { return Dialogue()->IsRunning(); }));
	Steps.Add(TalkThrough(TEXT("Choose a Shared Threshold"), TEXT("SharedThreshold"), [ConvergenceChoice]() { return ConvergenceChoice() == FName(TEXT("SharedThreshold")); }));
	Steps.Add(Act(TEXT("Commit at the core: the finale completes, progress is saved and the epilogue shows (game paused)"), TEXT("ConvergenceCore"), Interact,
		[this, Menu, Paused, Finale]() { return QuestDone(Finale) && Menu()->GetScreen() == EMeridianMenuScreen::Epilogue && Paused() && SawMessage(TEXT("Progress saved")); }));
	{
		FStep Step;
		Step.Name = TEXT("The epilogue reflects this playthrough: the ending, the anchors, the star plate, the lit market, the released House, the corridor, the station, the crew, the reflection, the nests, the oldest fracture");
		Step.Run = [Menu](double, FString& Note) -> EStatus
		{
			const TArray<FText>& Lines = Menu()->GetEpilogueLines();
			auto Has = [&Lines](const TCHAR* Fragment) { return Lines.ContainsByPredicate([Fragment](const FText& Line) { return Line.ToString().Contains(Fragment); }); };
			Note = FString::Printf(TEXT("%d lines"), Lines.Num());
			return Lines.Num() > 0 && Lines[0].ToString().StartsWith(TEXT("Shared Threshold")) && Has(TEXT("canopy city's Anchor")) && Has(TEXT("migration corridor stays open"))
				&& Has(TEXT("Deep Blue's station")) && Has(TEXT("as a crew")) && Has(TEXT("keeps a door open")) && Has(TEXT("behind the cordon"))
				&& Has(TEXT("older than anyone's experiment")) && Has(TEXT("meeting place")) && !Has(TEXT("on the ridge"))
				&& Has(TEXT("star plate")) && !Has(TEXT("sealed vaults")) && Has(TEXT("lamps still hang")) && !Has(TEXT("stayed dark"))
				&& Has(TEXT("lets its last memory rest")) && !Has(TEXT("keeps its last memory")) ? EStatus::Passed : EStatus::Failed;
		};
		Steps.Add(Step);
	}
	{
		FStep Step;
		Step.Name = TEXT("Continue in the Meridian: unpaused, the threshold arch stands, the overlap has settled");
		Step.Run = [Menu, Paused, Shown](double, FString& Note) -> EStatus
		{
			if (Menu()->GetScreen() == EMeridianMenuScreen::Epilogue)
			{
				Menu()->CloseMenus();
				return EStatus::Running;
			}
			Note = FString::Printf(TEXT("screen=%d paused=%d"), static_cast<int32>(Menu()->GetScreen()), Paused() ? 1 : 0);
			return Menu()->GetScreen() == EMeridianMenuScreen::None && !Paused() && Shown(TEXT("ThresholdArch")) && !Shown(TEXT("GateSeals"))
				&& !Shown(TEXT("ControlSpire")) && !Shown(TEXT("OverlapRoots")) && !Shown(TEXT("OverlapRain")) ? EStatus::Passed : EStatus::Running;
		};
		Steps.Add(Step);
	}
	auto Travelling = [this]() { return GetGameInstance()->GetSubsystem<UMeridianTravelSubsystem>()->IsTravelInProgress(); };
	Steps.Add(Act(TEXT("After the ending the gates stay open: step through the Echoes gate"), TEXT("EchoesGate"), Interact,
		[this, Travelling]() { return Travelling() || IsMapLoaded(TEXT("L_W01_Echoes")); }));
	Steps.Add(ArriveIn(TEXT("Portal travel after the ending: Echoes loaded"), TEXT("L_W01_Echoes"), MeridianTags::World_W01_Echoes));
	{
		FStep Step;
		Step.Name = TEXT("Echoes remembers what was protected: the instrument without its star plate");
		Step.Run = [this](double, FString&) { return SawMessage(TEXT("Without its star plate")) && !SawMessage(TEXT("vault doors are still shut")) ? EStatus::Passed : EStatus::Running; };
		Steps.Add(Step);
	}
	Steps.Add(Act(TEXT("Return to the Meridian through the observatory gate"), TEXT("ReturnGate"), Interact,
		[this, Travelling]() { return Travelling() || IsMapLoaded(TEXT("L_Meridian_Hub")); }));
	Steps.Add(ArriveIn(TEXT("Portal travel: back in the Meridian after the ending"), TEXT("L_Meridian_Hub"), MeridianTags::World_W00_Meridian));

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
		Step.Name = TEXT("Remap Interact to F, try a reserved key, choose red-green colours and a high-contrast HUD; all saved to disk");
		Step.Run = [FrontEnd](double, FString& Note) -> EStatus
		{
			FText Message;
			const FMeridianResult Rebound = FrontEnd()->RebindKey(TEXT("Interact"), EKeys::F, Message);
			FText Refusal;
			const FMeridianResult Reserved = FrontEnd()->RebindKey(TEXT("Jump"), EKeys::Escape, Refusal);
			FMeridianSettingsData Settings = FrontEnd()->GetSettings();
			Settings.Accessibility.ColourVision = EMeridianColourVision::RedGreen;
			Settings.Accessibility.bHighContrastHud = true;
			FrontEnd()->ApplySettings(Settings, /*bSave*/ true);
			UMeridianInputConfig* Input = UMeridianInputConfig::Get();
			FMeridianSaveData FromDisk;
			bool bBackup = false;
			const FMeridianResult Read = UMeridianSaveSubsystem::ReadProfileFromSlots(FrontEnd()->GetProfileId(), FromDisk, bBackup);
			Note = FString::Printf(TEXT("'%s' / '%s' read=%s"), *Message.ToString(), *Refusal.ToString(), *Read.ToString());
			return Rebound.IsOk() && !Reserved.IsOk() && Input->KeysFor(Input->Interact).Contains(EKeys::F) && !Input->KeysFor(Input->Interact).Contains(EKeys::E)
				&& Read.IsOk() && MeridianControls::KeyFor(FromDisk.Settings.Controls, TEXT("Interact")) == EKeys::F
				&& MeridianControls::KeyFor(FromDisk.Settings.Controls, TEXT("Jump")) == EKeys::SpaceBar
				&& FromDisk.Settings.Accessibility.ColourVision == EMeridianColourVision::RedGreen && FromDisk.Settings.Accessibility.bHighContrastHud
				? EStatus::Passed : EStatus::Failed;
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
	// --- Save slots (decision 0015) ---
	{
		FStep Step;
		Step.Name = TEXT("Load Game lists three slots: slot 1 holds the campaign; empty slots cannot be loaded");
		Step.Run = [Menu, FrontEnd](double, FString& Note) -> EStatus
		{
			Menu()->ShowSaveSlots(/*bForNewGame*/ false);
			const TArray<FMeridianSaveSlotInfo> Slots = FrontEnd()->GetSlots();
			Menu()->ChooseSlot(1); // empty: refused with a message, nothing loaded
			for (const FMeridianSaveSlotInfo& Info : Slots)
			{
				Note += Info.Summary.ToString() + TEXT(" | ");
			}
			Note += Menu()->GetStatusText().ToString();
			return Menu()->GetScreen() == EMeridianMenuScreen::SaveSlots && Slots.Num() == 3 && Slots[0].bReadable && !Slots[1].bHasFiles && !Slots[2].bHasFiles
				&& !Menu()->GetStatusText().IsEmpty() && FrontEnd()->GetSelectedSlot() == 0 ? EStatus::Passed : EStatus::Failed;
		};
		Steps.Add(Step);
	}
	{
		TSharedRef<FDateTime> SlotOneSaved = MakeShared<FDateTime>();
		FStep Step;
		Step.Name = TEXT("New Game in empty slot 2 starts at once (no confirmation); slot 1 is untouched");
		Step.Run = [Menu, FrontEnd, SlotOneSaved](double, FString& Note) -> EStatus
		{
			*SlotOneSaved = FrontEnd()->GetSlotInfo(0).LastSavedUtc;
			Menu()->GoBack();
			Menu()->ShowSaveSlots(/*bForNewGame*/ true);
			Menu()->ChooseSlot(1);
			const bool bAsked = Menu()->GetScreen() == EMeridianMenuScreen::ConfirmNewGame;
			Note = FString::Printf(TEXT("selected=%d asked=%d slot2=%d"), FrontEnd()->GetSelectedSlot() + 1, bAsked ? 1 : 0, FrontEnd()->GetSlotInfo(1).bReadable ? 1 : 0);
			return !bAsked && FrontEnd()->GetSelectedSlot() == 1 && FrontEnd()->GetSlotInfo(1).bReadable && FrontEnd()->GetSlotInfo(0).LastSavedUtc == *SlotOneSaved
				? EStatus::Passed : EStatus::Failed;
		};
		Steps.Add(Step);
	}
	Steps.Add(ArriveIn(TEXT("Slot 2: the new game arrives in The Meridian"), TEXT("L_Meridian_Hub"), MeridianTags::World_W00_Meridian));
	{
		FStep Step;
		Step.Name = TEXT("Slot 2 is a fresh game (prologue active, nothing of slot 1's progress) with the player's settings");
		Step.Run = [this, Profile, FrontEnd](double, FString& Note) -> EStatus
		{
			const FMeridianSaveData* Active = Profile();
			if (!Active || GetGameInstance()->GetSubsystem<UMeridianQuestSubsystem>()->GetQuestState(TEXT("Quest.W00.StationBetween")) != EMeridianQuestState::Active)
			{
				return EStatus::Running;
			}
			Note = FString::Printf(TEXT("profile=%s text=%.2f"), *Active->ProfileId, Active->Settings.Accessibility.TextScale);
			return Active->ProfileId == FrontEnd()->GetSlotProfileId(1) && !QuestDone(TEXT("Quest.W00.Convergence")) && !QuestDone(TEXT("Quest.W01.ReturnToMeridian"))
				&& FMath::IsNearlyEqual(Active->Settings.Accessibility.TextScale, 1.25f)
				&& MeridianControls::KeyFor(Active->Settings.Controls, TEXT("Interact")) == EKeys::F
				? EStatus::Passed : EStatus::Failed;
		};
		Steps.Add(Step);
	}
	{
		TSharedRef<bool> bAsked = MakeShared<bool>(false);
		FStep Step;
		Step.Name = TEXT("Return to the main menu from slot 2; Continue now offers slot 2, the latest save");
		Step.TimeoutSeconds = 60.0f;
		Step.Run = [this, Menu, FrontEnd, bAsked](double, FString& Note) -> EStatus
		{
			if (!*bAsked)
			{
				Menu()->TogglePauseMenu();
				Menu()->ChooseReturnToMenu(true);
				*bAsked = true;
				return EStatus::Running;
			}
			FText Summary;
			const bool bContinue = FrontEnd()->GetContinueInfo(Summary);
			Note = FString::Printf(TEXT("continue='%s'"), *Summary.ToString());
			return IsMapLoaded(TEXT("L_MainMenu")) && Menu()->GetScreen() == EMeridianMenuScreen::Main && bContinue && Summary.ToString().StartsWith(TEXT("Slot 2"))
				? EStatus::Passed : EStatus::Running;
		};
		Steps.Add(Step);
	}
	{
		FStep Step;
		Step.Name = TEXT("Delete slot 2: it asks first and Cancel keeps it; confirmed, it is gone and Continue offers slot 1 again");
		Step.Run = [this, Menu, FrontEnd](double, FString& Note) -> EStatus
		{
			Menu()->ShowSaveSlots(/*bForNewGame*/ false);
			Menu()->ChooseDeleteSlot(1, false);
			const bool bAsked = Menu()->GetScreen() == EMeridianMenuScreen::ConfirmDeleteSave;
			Menu()->GoBack();
			const bool bKept = Menu()->GetScreen() == EMeridianMenuScreen::SaveSlots && FrontEnd()->GetSlotInfo(1).bReadable;
			Menu()->ChooseDeleteSlot(1, true);
			const bool bGone = !FrontEnd()->GetSlotInfo(1).bHasFiles && !GetGameInstance()->GetSubsystem<UMeridianSaveSubsystem>()->HasActiveProfile();
			Menu()->GoBack();
			FText Summary;
			const bool bContinue = FrontEnd()->GetContinueInfo(Summary);
			Note = FString::Printf(TEXT("asked=%d kept=%d gone=%d continue='%s'"), bAsked ? 1 : 0, bKept ? 1 : 0, bGone ? 1 : 0, *Summary.ToString());
			return bAsked && bKept && bGone && Menu()->GetScreen() == EMeridianMenuScreen::Main && bContinue && Summary.ToString().StartsWith(TEXT("Slot 1"))
				? EStatus::Passed : EStatus::Failed;
		};
		Steps.Add(Step);
	}
	{
		FStep Step;
		Step.Name = TEXT("Credits from the main menu: the engine notice and the CC0 asset's author are listed; Back returns to the menu");
		TSharedRef<int32> Phase = MakeShared<int32>(0);
		Step.Run = [this, Menu, Phase](double, FString& Note) -> EStatus
		{
			if (*Phase == 0)
			{
				Menu()->ShowCredits();
				*Phase = 1;
				return EStatus::Running;
			}
			if (*Phase < 3)
			{
				// Two frames for the wrapped text to lay out before the photograph (the first frame showed it cut short).
				if (++*Phase == 3)
				{
					CaptureNow(TEXT("Credits screen (main menu)"));
				}
				return EStatus::Running;
			}
			const bool bShown = Menu()->GetScreen() == EMeridianMenuScreen::Credits;
			FString All;
			for (const FText& Line : MeridianCredits::Lines())
			{
				All += Line.ToString() + TEXT("\n");
			}
			Menu()->GoBack();
			Note = FString::Printf(TEXT("shown=%d lines=%d"), bShown ? 1 : 0, MeridianCredits::Lines().Num());
			return bShown && All.Contains(TEXT("Epic Games, Inc.")) && All.Contains(TEXT("James Ray Cock")) && All.Contains(TEXT("CC0"))
				&& Menu()->GetScreen() == EMeridianMenuScreen::Main ? EStatus::Passed : EStatus::Failed;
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
			return QuestDone(TEXT("Quest.W01.ReturnToMeridian")) && QuestDone(TEXT("Quest.W00.Convergence")) && Profile()->Hub.UnlockedRoomIds.Contains(FName(TEXT("Hub.ArchiveWing")))
				&& FMath::IsNearlyEqual(FrontEnd()->GetSettings().Accessibility.TextScale, 1.25f) && bTheme && Theme.PlaybackSerial == *ThemeSerial
				&& MeridianControls::KeyFor(FrontEnd()->GetSettings().Controls, TEXT("Interact")) == EKeys::F
				&& UMeridianInputConfig::Get()->KeysFor(UMeridianInputConfig::Get()->Interact).Contains(EKeys::F)
				&& FrontEnd()->GetSettings().Accessibility.ColourVision == EMeridianColourVision::RedGreen
				? EStatus::Passed : EStatus::Failed;
		};
		Steps.Add(Step);
	}
	{
		FStep Step;
		Step.Name = TEXT("Reset controls and colours to the defaults (saved; the next run starts clean)");
		Step.Run = [FrontEnd](double, FString&) -> EStatus
		{
			FrontEnd()->ResetControls();
			FMeridianSettingsData Settings = FrontEnd()->GetSettings();
			Settings.Accessibility.ColourVision = EMeridianColourVision::Standard;
			Settings.Accessibility.bHighContrastHud = false;
			FrontEnd()->ApplySettings(Settings, /*bSave*/ true);
			UMeridianInputConfig* Input = UMeridianInputConfig::Get();
			return Input->KeysFor(Input->Interact).Contains(EKeys::E) && FrontEnd()->GetSettings().Controls.KeyBindings.Num() == 0 ? EStatus::Passed : EStatus::Failed;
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
	// Steps are timed in game seconds, so a busy machine (a slower game) does not fail them; a world that stops
	// advancing still fails on the real-time backstop.
	const UWorld* World = GetGameWorld();
	const float GameDelta = World ? World->GetDeltaSeconds() : DeltaTime;
	StepGameElapsed += GameDelta;
	const double Elapsed = StepGameElapsed;
	const double RealElapsed = Now - StepStart;
	EStepStatus Status = Step.Run(Elapsed, Note);
	if (!Note.IsEmpty())
	{
		LastNote = Note;
	}
	Note = LastNote;
	if (Status == EStepStatus::Running && (Elapsed > Step.TimeoutSeconds || RealElapsed > Step.TimeoutSeconds * 6.0 + 60.0))
	{
		Status = EStepStatus::Failed;
		Note = TEXT("timed out; ") + Note;
	}
	TickCapture(Step, GameDelta, Status == EStepStatus::Passed);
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
	StepGameElapsed = 0.0;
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
	if (IsCapturing())
	{
		TArray<TSharedPtr<FJsonValue>> CaptureValues;
		for (const TPair<FString, FString>& Caption : Captions)
		{
			TSharedRef<FJsonObject> Entry = MakeShared<FJsonObject>();
			Entry->SetStringField(TEXT("file"), Caption.Key);
			Entry->SetStringField(TEXT("step"), Caption.Value);
			CaptureValues.Add(MakeShared<FJsonValueObject>(Entry));
		}
		Report->SetArrayField(TEXT("captures"), CaptureValues);
		TSharedRef<FJsonObject> Clips = MakeShared<FJsonObject>();
		for (const TPair<FString, int32>& Clip : CaptureFrames)
		{
			Clips->SetNumberField(Clip.Key, Clip.Value);
		}
		Report->SetObjectField(TEXT("clipFrames"), Clips);
	}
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
