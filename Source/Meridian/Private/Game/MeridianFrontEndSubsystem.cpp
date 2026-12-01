#include "Game/MeridianFrontEndSubsystem.h"
#include "Audio/MeridianAudioSubsystem.h"
#include "Core/MeridianGameplayTags.h"
#include "Core/MeridianProfileAccess.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Game/MeridianCharacter.h"
#include "Game/MeridianControls.h"
#include "Game/MeridianFeedbackSubsystem.h"
#include "Game/MeridianInputConfig.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Meridian.h"
#include "Misc/CommandLine.h"
#include "Misc/PackageName.h"
#include "Misc/Parse.h"
#include "Save/MeridianSaveSubsystem.h"
#include "World/MeridianTravelSubsystem.h"
#include "World/MeridianWorldDefinition.h"

const TCHAR* UMeridianFrontEndSubsystem::MainMenuMap = TEXT("/Game/UI/L_MainMenu");

namespace
{
	FMeridianResult ReportFrontEnd(const TCHAR* Operation, const FMeridianResult& Result)
	{
		return MeridianProfile::LogIfFailed(TEXT("FrontEnd"), Operation, Result);
	}
}

void UMeridianFrontEndSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	Collection.InitializeDependency<UMeridianSaveSubsystem>();
	Collection.InitializeDependency<UMeridianTravelSubsystem>();
	Collection.InitializeDependency<UMeridianAudioSubsystem>();
	FParse::Value(FCommandLine::Get(), TEXT("MeridianProfile="), ProfileId);
}

bool UMeridianFrontEndSubsystem::HasSaveFiles() const
{
	return UMeridianSaveSubsystem::HasProfileSlots(ProfileId);
}

bool UMeridianFrontEndSubsystem::GetContinueInfo(FText& OutSummary) const
{
	OutSummary = FText::GetEmpty();
	if (!HasSaveFiles())
	{
		return false;
	}
	FMeridianSaveData Data;
	bool bBackup = false;
	if (!UMeridianSaveSubsystem::ReadProfileFromSlots(ProfileId, Data, bBackup).IsOk())
	{
		OutSummary = NSLOCTEXT("Meridian", "SaveUnreadable", "The saved game could not be read.");
		return false;
	}
	const UMeridianWorldDefinition* World = GetGameInstance()->GetSubsystem<UMeridianTravelSubsystem>()->FindWorldDefinition(Data.Player.CurrentWorldId);
	const FText Where = World && !World->DisplayName.IsEmpty() ? World->DisplayName : FText::FromString(Data.Player.CurrentWorldId.ToString());
	OutSummary = FText::Format(NSLOCTEXT("Meridian", "ContinueSummary", "{0} - saved {1}"), Where,
		FText::AsDateTime(Data.LastSavedUtc, EDateTimeStyle::Medium, EDateTimeStyle::Short));
	return true;
}

FMeridianResult UMeridianFrontEndSubsystem::PrepareContinue(bool& bOutRestoredFromBackup)
{
	bOutRestoredFromBackup = false;
	UMeridianSaveSubsystem* Save = GetGameInstance()->GetSubsystem<UMeridianSaveSubsystem>();
	const FMeridianResult Loaded = Save->LoadProfile(ProfileId, bOutRestoredFromBackup);
	if (!Loaded.IsOk())
	{
		Notice = Loaded.Reason == EMeridianReason::SaveNotFound
			? NSLOCTEXT("Meridian", "NoSave", "There is no saved game yet.")
			: NSLOCTEXT("Meridian", "SaveUnreadableNotice", "The saved game could not be read. It has not been changed.");
		return ReportFrontEnd(TEXT("Continue"), Loaded);
	}
	if (bOutRestoredFromBackup)
	{
		const FText Message = NSLOCTEXT("Meridian", "BackupRestored", "Your last save was damaged; the previous save was restored.");
		Notice = Message;
		GetGameInstance()->GetSubsystem<UMeridianFeedbackSubsystem>()->PushMessage(Message, EMeridianFeedbackKind::Info, 8.0f);
	}
	ApplyToRunningGame(Save->GetActiveProfile()->Settings);
	return FMeridianResult::Ok();
}

FMeridianResult UMeridianFrontEndSubsystem::ContinueGame()
{
	bool bFromBackup = false;
	const FMeridianResult Prepared = PrepareContinue(bFromBackup);
	if (!Prepared.IsOk())
	{
		return Prepared;
	}
	return OpenWorldMap(GetGameInstance()->GetSubsystem<UMeridianSaveSubsystem>()->GetActiveProfile()->Player.CurrentWorldId);
}

FMeridianResult UMeridianFrontEndSubsystem::PrepareNewGame(bool bConfirmOverwrite)
{
	if (HasSaveFiles() && !bConfirmOverwrite)
	{
		return FMeridianResult::Fail(EMeridianReason::ConfirmationRequired, TEXT("a saved game exists in this slot"));
	}
	UMeridianSaveSubsystem* Save = GetGameInstance()->GetSubsystem<UMeridianSaveSubsystem>();
	const FMeridianResult Started = Save->StartNewProfile(ProfileId);
	if (!Started.IsOk())
	{
		return ReportFrontEnd(TEXT("NewGame"), Started);
	}
	Save->GetActiveProfile()->Settings = PendingSettings;
	ApplyToRunningGame(PendingSettings);
	Notice = FText::GetEmpty();
	return ReportFrontEnd(TEXT("NewGameSave"), Save->SaveActiveProfile());
}

FMeridianResult UMeridianFrontEndSubsystem::StartNewGame(bool bConfirmOverwrite)
{
	const FMeridianResult Prepared = PrepareNewGame(bConfirmOverwrite);
	if (!Prepared.IsOk())
	{
		return Prepared;
	}
	return OpenWorldMap(MeridianTags::World_W00_Meridian);
}

FMeridianResult UMeridianFrontEndSubsystem::ReturnToMainMenu()
{
	UMeridianSaveSubsystem* Save = GetGameInstance()->GetSubsystem<UMeridianSaveSubsystem>();
	if (Save->HasActiveProfile())
	{
		ReportFrontEnd(TEXT("SaveBeforeMenu"), Save->SaveActiveProfile());
		PendingSettings = Save->GetActiveProfile()->Settings; // the menu keeps the player's settings
	}
	UWorld* World = GetGameInstance()->GetWorld();
	if (!World || !FPackageName::DoesPackageExist(MainMenuMap))
	{
		return ReportFrontEnd(TEXT("ReturnToMainMenu"), FMeridianResult::Fail(EMeridianReason::MapUnavailable, MainMenuMap));
	}
	UGameplayStatics::SetGamePaused(World, false);
	UGameplayStatics::OpenLevel(World, FName(MainMenuMap));
	return FMeridianResult::Ok();
}

void UMeridianFrontEndSubsystem::QuitGame()
{
	UMeridianSaveSubsystem* Save = GetGameInstance()->GetSubsystem<UMeridianSaveSubsystem>();
	if (Save->HasActiveProfile())
	{
		ReportFrontEnd(TEXT("SaveBeforeQuit"), Save->SaveActiveProfile());
	}
	UWorld* World = GetGameInstance()->GetWorld();
	UKismetSystemLibrary::QuitGame(World, World ? World->GetFirstPlayerController() : nullptr, EQuitPreference::Quit, false);
}

FMeridianSettingsData UMeridianFrontEndSubsystem::GetSettings() const
{
	const FMeridianSaveData* Profile = MeridianProfile::GetActive(this);
	return Profile ? Profile->Settings : PendingSettings;
}

FMeridianResult UMeridianFrontEndSubsystem::ApplySettings(const FMeridianSettingsData& Settings, bool bSave)
{
	FMeridianSettingsData Clamped = Settings;
	FMeridianAudioSettings& Audio = Clamped.Audio;
	for (float* Volume : { &Audio.MasterVolume, &Audio.MusicVolume, &Audio.AmbienceVolume, &Audio.SfxVolume, &Audio.UiVolume,
		&Audio.DialogueVolume, &Audio.VehicleVolume, &Audio.CreatureVolume })
	{
		*Volume = FMath::Clamp(*Volume, 0.0f, 1.0f);
	}
	Clamped.Accessibility.TextScale = FMath::Clamp(Clamped.Accessibility.TextScale, 0.75f, 2.0f);
	Clamped.Accessibility.SubtitleBackgroundOpacity = FMath::Clamp(Clamped.Accessibility.SubtitleBackgroundOpacity, 0.0f, 1.0f);

	UMeridianSaveSubsystem* Save = GetGameInstance()->GetSubsystem<UMeridianSaveSubsystem>();
	if (FMeridianSaveData* Profile = Save->GetActiveProfile())
	{
		Profile->Settings = Clamped;
	}
	PendingSettings = Clamped;
	ApplyToRunningGame(Clamped);
	if (bSave && Save->HasActiveProfile())
	{
		return ReportFrontEnd(TEXT("SaveSettings"), Save->SaveActiveProfile());
	}
	return FMeridianResult::Ok();
}

FMeridianResult UMeridianFrontEndSubsystem::RebindKey(FName Slot, const FKey& Key, FText& OutMessage)
{
	FMeridianSettingsData Settings = GetSettings();
	const FMeridianResult Result = MeridianControls::Rebind(Settings.Controls, Slot, Key, OutMessage);
	if (!Result.IsOk())
	{
		return Result;
	}
	return ApplySettings(Settings, /*bSave*/ true);
}

FMeridianResult UMeridianFrontEndSubsystem::ResetControls()
{
	FMeridianSettingsData Settings = GetSettings();
	MeridianControls::ResetToDefaults(Settings.Controls);
	return ApplySettings(Settings, /*bSave*/ true);
}

void UMeridianFrontEndSubsystem::ApplyToRunningGame(const FMeridianSettingsData& Settings)
{
	// Controls: rebuild the shared mapping context and ask the local player's input to pick it up.
	UMeridianInputConfig::Get()->ApplyBindings(Settings.Controls);
	if (const UWorld* InputWorld = GetGameInstance()->GetWorld())
	{
		const APlayerController* Controller = InputWorld->GetFirstPlayerController();
		if (UEnhancedInputLocalPlayerSubsystem* Input = Controller ? ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(Controller->GetLocalPlayer()) : nullptr)
		{
			Input->RequestRebuildControlMappings();
		}
	}

	// Audio reads the profile every frame; before a profile exists it uses these.
	GetGameInstance()->GetSubsystem<UMeridianAudioSubsystem>()->SetFallbackSettings(Settings.Audio);
	if (const UWorld* World = GetGameInstance()->GetWorld())
	{
		const APlayerController* Player = World->GetFirstPlayerController();
		if (AMeridianCharacter* Character = Player ? Cast<AMeridianCharacter>(Player->GetPawn()) : nullptr)
		{
			Character->ApplyAccessibilitySettings();
		}
	}
}

FMeridianResult UMeridianFrontEndSubsystem::OpenWorldMap(FGameplayTag WorldId)
{
	const UMeridianWorldDefinition* Definition = GetGameInstance()->GetSubsystem<UMeridianTravelSubsystem>()->FindWorldDefinition(WorldId);
	UWorld* World = GetGameInstance()->GetWorld();
	if (!Definition || Definition->Map.IsNull() || !World)
	{
		return ReportFrontEnd(TEXT("OpenWorldMap"), FMeridianResult::Fail(EMeridianReason::MapUnavailable, WorldId.ToString()));
	}
	const FString MapPackage = Definition->Map.ToSoftObjectPath().GetLongPackageName();
	if (!FPackageName::DoesPackageExist(MapPackage))
	{
		return ReportFrontEnd(TEXT("OpenWorldMap"), FMeridianResult::Fail(EMeridianReason::MapUnavailable, MapPackage));
	}
	UGameplayStatics::SetGamePaused(World, false);
	UGameplayStatics::OpenLevel(World, FName(*MapPackage));
	return FMeridianResult::Ok();
}
