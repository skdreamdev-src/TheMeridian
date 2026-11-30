#include "Game/MeridianAutoplaySubsystem.h"
#include "Ability/MeridianAbilityComponent.h"
#include "Core/MeridianGameplayTags.h"
#include "Core/MeridianProfileAccess.h"
#include "Dom/JsonObject.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Game/MeridianCharacter.h"
#include "Game/MeridianDialogueSubsystem.h"
#include "Game/MeridianFeedbackSubsystem.h"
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

	// --- The Meridian (prologue) ---
	Steps.Add(ArriveIn(TEXT("Hub loaded, player spawned at the arrival point"), TEXT("L_Meridian_Hub"), MeridianTags::World_W00_Meridian));
	{
		FStep Step;
		Step.Name = TEXT("Prologue quest started on arrival");
		Step.Run = [this](double, FString&) { return GetGameInstance()->GetSubsystem<UMeridianQuestSubsystem>()->GetQuestState(TEXT("Quest.W00.StationBetween")) == EMeridianQuestState::Active ? EStatus::Passed : EStatus::Running; };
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
	Steps.Add(Act(TEXT("Last Signal gate explains why it is locked"), TEXT("LastSignalGate"), Interact,
		[this]() { return SawMessage(TEXT("signal is too weak")) && !GetGameInstance()->GetSubsystem<UMeridianTravelSubsystem>()->IsTravelInProgress(); }));
	Steps.Add(Act(TEXT("Activate the Echoes gate"), TEXT("EchoesGate"), Interact,
		[this]() { return QuestDone(TEXT("Quest.W00.StationBetween")); }));

	// --- Echoes of the Forgotten ---
	Steps.Add(ArriveIn(TEXT("Portal travel: Echoes loaded, arrival completed"), TEXT("L_W01_Echoes"), MeridianTags::World_W01_Echoes));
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
	Steps.Add(Act(TEXT("Memory Vision at the sealing anchor"), TEXT("MemoryAnchor_Sealing"), UseAbility,
		[this]() { return ObjectiveDone(TEXT("Quest.W01.FloodedArchive"), TEXT("ObserveSealingMemory")); }));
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
