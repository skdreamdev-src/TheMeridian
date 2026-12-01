#include "Save/MeridianSaveSubsystem.h"
#include "Meridian.h"
#include "Save/MeridianSaveCodec.h"
#include "World/MeridianTravelSubsystem.h"
#include "Engine/GameInstance.h"
#include "Kismet/GameplayStatics.h"
#include "Core/MeridianProfileAccess.h"

namespace
{
	constexpr int32 MeridianSaveUserIndex = 0;
}

FMeridianResult UMeridianSaveSubsystem::StartNewProfile(const FString& ProfileId)
{
	if (!MeridianSave::IsValidProfileId(ProfileId))
	{
		return MeridianProfile::LogIfFailed(TEXT("Save"), TEXT("StartNewProfile"), FMeridianResult::Fail(EMeridianReason::InvalidProfileId, ProfileId));
	}
	ActiveProfile = MeridianSave::MakeNewProfile(ProfileId);
	bHasActiveProfile = true;
	OnProfileLoaded.Broadcast(ProfileId);
	return FMeridianResult::Ok();
}

FMeridianResult UMeridianSaveSubsystem::SaveActiveProfile()
{
	if (!bHasActiveProfile)
	{
		return MeridianProfile::LogIfFailed(TEXT("Save"), TEXT("SaveActiveProfile"), FMeridianResult::Fail(EMeridianReason::NoActiveProfile));
	}

	const UGameInstance* GameInstance = GetGameInstance();
	const UMeridianTravelSubsystem* Travel = GameInstance ? GameInstance->GetSubsystem<UMeridianTravelSubsystem>() : nullptr;
	if (Travel && Travel->IsTravelInProgress())
	{
		return MeridianProfile::LogIfFailed(TEXT("Save"), TEXT("SaveActiveProfile"), FMeridianResult::Fail(EMeridianReason::SaveBlockedDuringTravel));
	}

	FMeridianSaveData ToWrite = ActiveProfile;
	ToWrite.LastSavedUtc = FDateTime::UtcNow();

	const FMeridianResult Result = WriteProfileToSlots(ToWrite);
	if (Result.IsOk())
	{
		ActiveProfile.LastSavedUtc = ToWrite.LastSavedUtc;
		OnProfileSaved.Broadcast(ActiveProfile.ProfileId);
	}
	return MeridianProfile::LogIfFailed(TEXT("Save"), TEXT("SaveActiveProfile"), Result);
}

FMeridianResult UMeridianSaveSubsystem::LoadProfile(const FString& ProfileId, bool& bRestoredFromBackup)
{
	bRestoredFromBackup = false;
	FMeridianSaveData Loaded;
	const FMeridianResult Result = ReadProfileFromSlots(ProfileId, Loaded, bRestoredFromBackup);
	if (!Result.IsOk())
	{
		return MeridianProfile::LogIfFailed(TEXT("Save"), TEXT("LoadProfile"), Result);
	}

	if (bRestoredFromBackup)
	{
		UE_LOG(LogMeridian, Warning, TEXT("LoadProfile: primary save for '%s' was unreadable; restored the backup."), *ProfileId);
	}
	ActiveProfile = MoveTemp(Loaded);
	bHasActiveProfile = true;
	OnProfileLoaded.Broadcast(ProfileId);
	return Result;
}

FMeridianResult UMeridianSaveSubsystem::WriteProfileToSlots(const FMeridianSaveData& Data)
{
	TArray<uint8> NewBytes;
	FMeridianResult Result = MeridianSave::Encode(Data, NewBytes);
	if (!Result.IsOk())
	{
		return Result;
	}

	const FString PrimarySlot = MeridianSave::GetPrimarySlotName(Data.ProfileId);
	const FString BackupSlot = MeridianSave::GetBackupSlotName(Data.ProfileId);

	// Keep the last known-good primary as the backup before overwriting it.
	TArray<uint8> Existing;
	if (UGameplayStatics::DoesSaveGameExist(PrimarySlot, MeridianSaveUserIndex)
		&& UGameplayStatics::LoadDataFromSlot(Existing, PrimarySlot, MeridianSaveUserIndex))
	{
		FMeridianSaveData Ignored;
		if (MeridianSave::Decode(Existing, Ignored).IsOk()
			&& !UGameplayStatics::SaveDataToSlot(Existing, BackupSlot, MeridianSaveUserIndex))
		{
			// Do not touch the primary if the backup could not be secured.
			return FMeridianResult::Fail(EMeridianReason::SaveWriteFailed, TEXT("could not write backup slot; primary left unchanged"));
		}
	}

	if (!UGameplayStatics::SaveDataToSlot(NewBytes, PrimarySlot, MeridianSaveUserIndex))
	{
		return FMeridianResult::Fail(EMeridianReason::SaveWriteFailed, TEXT("could not write primary slot"));
	}

	TArray<uint8> Verify;
	if (!UGameplayStatics::LoadDataFromSlot(Verify, PrimarySlot, MeridianSaveUserIndex) || Verify != NewBytes)
	{
		return FMeridianResult::Fail(EMeridianReason::SaveWriteFailed, TEXT("read-back verification failed"));
	}
	return FMeridianResult::Ok();
}

FMeridianResult UMeridianSaveSubsystem::ReadProfileFromSlots(const FString& ProfileId, FMeridianSaveData& OutData, bool& bOutUsedBackup)
{
	bOutUsedBackup = false;
	if (!MeridianSave::IsValidProfileId(ProfileId))
	{
		return FMeridianResult::Fail(EMeridianReason::InvalidProfileId, ProfileId);
	}

	// Check existence first: reading a missing slot makes the engine log a file-read warning.
	const auto ReadIfPresent = [](const FString& Slot, TArray<uint8>& OutBytes)
	{
		return UGameplayStatics::DoesSaveGameExist(Slot, MeridianSaveUserIndex)
			&& UGameplayStatics::LoadDataFromSlot(OutBytes, Slot, MeridianSaveUserIndex);
	};

	TArray<uint8> Primary;
	TArray<uint8> Backup;
	const bool bHasPrimary = ReadIfPresent(MeridianSave::GetPrimarySlotName(ProfileId), Primary);
	const bool bHasBackup = ReadIfPresent(MeridianSave::GetBackupSlotName(ProfileId), Backup);

	return MeridianSave::DecodeWithFallback(bHasPrimary ? &Primary : nullptr, bHasBackup ? &Backup : nullptr, OutData, bOutUsedBackup);
}

bool UMeridianSaveSubsystem::HasProfileSlots(const FString& ProfileId)
{
	return MeridianSave::IsValidProfileId(ProfileId)
		&& (UGameplayStatics::DoesSaveGameExist(MeridianSave::GetPrimarySlotName(ProfileId), MeridianSaveUserIndex)
			|| UGameplayStatics::DoesSaveGameExist(MeridianSave::GetBackupSlotName(ProfileId), MeridianSaveUserIndex));
}

void UMeridianSaveSubsystem::DeleteProfileSlots(const FString& ProfileId)
{
	if (!MeridianSave::IsValidProfileId(ProfileId))
	{
		return;
	}
	UGameplayStatics::DeleteGameInSlot(MeridianSave::GetPrimarySlotName(ProfileId), MeridianSaveUserIndex);
	UGameplayStatics::DeleteGameInSlot(MeridianSave::GetBackupSlotName(ProfileId), MeridianSaveUserIndex);
}
