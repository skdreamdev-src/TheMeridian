#include "Game/MeridianGameMode.h"
#include "Audio/MeridianAudioSubsystem.h"
#include "Core/MeridianProfileAccess.h"
#include "EngineUtils.h"
#include "Game/MeridianArrivalPoint.h"
#include "Game/MeridianCharacter.h"
#include "Game/MeridianFeedbackSubsystem.h"
#include "Game/MeridianFrontEndSubsystem.h"
#include "Game/MeridianHUD.h"
#include "Game/MeridianPlayerController.h"
#include "Meridian.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Quest/MeridianQuestDefinition.h"
#include "Quest/MeridianQuestSubsystem.h"
#include "Save/MeridianSaveSubsystem.h"
#include "World/MeridianTravelSubsystem.h"
#include "World/MeridianWorldDefinition.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "TimerManager.h"

AMeridianGameMode::AMeridianGameMode()
{
	DefaultPawnClass = AMeridianCharacter::StaticClass();
	PlayerControllerClass = AMeridianPlayerController::StaticClass();
	HUDClass = AMeridianHUD::StaticClass();
}

void AMeridianGameMode::InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage)
{
	Super::InitGame(MapName, Options, ErrorMessage);
	EnsureActiveProfile();
	SyncProfileToLoadedMap();
}

void AMeridianGameMode::EnsureActiveProfile()
{
	UMeridianSaveSubsystem* Save = GetGameInstance()->GetSubsystem<UMeridianSaveSubsystem>();
	if (Save->HasActiveProfile())
	{
		return;
	}
	// The front end selected the most recently saved slot at startup (or slot 1).
	FString ProfileId = GetGameInstance()->GetSubsystem<UMeridianFrontEndSubsystem>()->GetProfileId();
	if (!FParse::Param(FCommandLine::Get(), TEXT("MeridianNewGame")))
	{
		bool bFromBackup = false;
		const FMeridianResult Loaded = Save->LoadProfile(ProfileId, bFromBackup);
		if (Loaded.IsOk())
		{
			if (bFromBackup)
			{
				GetGameInstance()->GetSubsystem<UMeridianFeedbackSubsystem>()->PushMessage(
					NSLOCTEXT("Meridian", "BackupRestored", "Your last save was damaged; the previous save was restored."), EMeridianFeedbackKind::Info, 8.0f);
			}
			return;
		}
		if (Loaded.Reason != EMeridianReason::SaveNotFound)
		{
			// Never silently replace a damaged or newer save with a new game: start a separate profile instead.
			UE_LOG(LogMeridian, Error, TEXT("GameMode: profile %s could not be loaded (%s); starting %s_New instead."),
				*ProfileId, *Loaded.ToString(), *ProfileId);
			ProfileId += TEXT("_New");
		}
	}
	MeridianProfile::LogIfFailed(TEXT("GameMode"), TEXT("StartNewProfile"), Save->StartNewProfile(ProfileId));
}

const UMeridianWorldDefinition* AMeridianGameMode::FindLoadedWorldDefinition() const
{
	const UMeridianTravelSubsystem* Travel = GetGameInstance()->GetSubsystem<UMeridianTravelSubsystem>();
	const FString LoadedPackage = UWorld::RemovePIEPrefix(GetWorld()->GetOutermost()->GetName());
	for (const UMeridianWorldDefinition* Definition : Travel->GetWorldDefinitions())
	{
		if (Definition && Definition->Map.ToSoftObjectPath().GetLongPackageName() == LoadedPackage)
		{
			return Definition;
		}
	}
	return nullptr;
}

void AMeridianGameMode::SyncProfileToLoadedMap()
{
	// A map opened directly (editor, -game <map>) rather than through a portal: record where the player really is.
	UMeridianTravelSubsystem* Travel = GetGameInstance()->GetSubsystem<UMeridianTravelSubsystem>();
	FMeridianSaveData* Profile = MeridianProfile::GetActive(this);
	const UMeridianWorldDefinition* Loaded = FindLoadedWorldDefinition();
	if (!Profile || !Loaded || Travel->IsTravelInProgress() || Profile->Player.CurrentWorldId == Loaded->WorldId)
	{
		return;
	}
	if (!Profile->WorldProgress.UnlockedWorldIds.HasTagExact(Loaded->WorldId))
	{
		UE_LOG(LogMeridian, Warning, TEXT("GameMode: %s opened directly but is locked for this profile; the profile keeps its location."),
			*Loaded->WorldId.ToString());
		return;
	}
	Profile->Player.CurrentWorldId = Loaded->WorldId;
	Profile->Player.ArrivalPointId = Loaded->DefaultArrivalPointId;
}

AActor* AMeridianGameMode::ChoosePlayerStart_Implementation(AController* Player)
{
	FGameplayTag Wanted;
	FMeridianTravelContext Pending;
	if (GetGameInstance()->GetSubsystem<UMeridianTravelSubsystem>()->GetPendingTravel(Pending))
	{
		Wanted = Pending.ToArrivalPointId;
	}
	else if (const FMeridianSaveData* Profile = MeridianProfile::GetActive(this))
	{
		Wanted = Profile->Player.ArrivalPointId;
	}

	AMeridianArrivalPoint* Fallback = nullptr;
	for (TActorIterator<AMeridianArrivalPoint> It(GetWorld()); It; ++It)
	{
		if (It->ArrivalId == Wanted)
		{
			return *It;
		}
		const UMeridianWorldDefinition* Loaded = FindLoadedWorldDefinition();
		if (!Fallback || (Loaded && It->ArrivalId == Loaded->DefaultArrivalPointId))
		{
			Fallback = *It;
		}
	}
	if (Wanted.IsValid())
	{
		UE_LOG(LogMeridian, Warning, TEXT("GameMode: arrival point %s not found in this map; using a fallback."), *Wanted.ToString());
	}
	return Fallback ? Fallback : Super::ChoosePlayerStart_Implementation(Player);
}

void AMeridianGameMode::BeginPlay()
{
	Super::BeginPlay();
	UMeridianQuestSubsystem* Quests = GetGameInstance()->GetSubsystem<UMeridianQuestSubsystem>();
	Quests->OnQuestStateChanged.AddUniqueDynamic(this, &AMeridianGameMode::HandleQuestStateChanged);

	// World audio: after portal travel the crossfade began when the gate opened, so this is a no-op;
	// a map opened directly (new game, continue, editor) starts its audio state here.
	if (const UMeridianWorldDefinition* Loaded = FindLoadedWorldDefinition())
	{
		MeridianProfile::LogIfFailed(TEXT("GameMode"), TEXT("EnterWorldAudio"),
			GetGameInstance()->GetSubsystem<UMeridianAudioSubsystem>()->EnterWorld(Loaded->WorldId));
	}
}

void AMeridianGameMode::HandleStartingNewPlayer_Implementation(APlayerController* NewPlayer)
{
	Super::HandleStartingNewPlayer_Implementation(NewPlayer);

	// The travel subsystem learns that the map finished loading at the end of LoadMap, after the player
	// spawned here; complete the arrival on the next tick once it is ready.
	TWeakObjectPtr<AMeridianGameMode> WeakThis(this);
	GetWorldTimerManager().SetTimerForNextTick([WeakThis]()
	{
		if (!WeakThis.IsValid())
		{
			return;
		}
		UGameInstance* GameInstance = WeakThis->GetGameInstance();
		UMeridianTravelSubsystem* Travel = GameInstance->GetSubsystem<UMeridianTravelSubsystem>();
		if (Travel->IsAwaitingArrival())
		{
			if (Travel->NotifyArrivalComplete().IsOk())
			{
				// Arrival autosave: every world entry is a safe checkpoint.
				MeridianProfile::LogIfFailed(TEXT("GameMode"), TEXT("ArrivalSave"),
					GameInstance->GetSubsystem<UMeridianSaveSubsystem>()->SaveActiveProfile());
			}
		}
	});
}

void AMeridianGameMode::HandleQuestStateChanged(FName QuestId, EMeridianQuestState NewState)
{
	if (NewState != EMeridianQuestState::Completed)
	{
		return;
	}
	const UMeridianQuestDefinition* Quest = GetGameInstance()->GetSubsystem<UMeridianQuestSubsystem>()->FindQuestDefinition(QuestId);
	const FText Title = Quest ? Quest->Title : FText::FromName(QuestId);
	GetGameInstance()->GetSubsystem<UMeridianFeedbackSubsystem>()->PushMessage(
		FText::Format(NSLOCTEXT("Meridian", "QuestDone", "Completed: {0}"), Title), EMeridianFeedbackKind::Positive, 5.0f);
}
