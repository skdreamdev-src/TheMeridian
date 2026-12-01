#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Core/MeridianResult.h"
#include "Save/MeridianSaveTypes.h"
#include "MeridianSaveSubsystem.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FMeridianProfileEvent, const FString&, ProfileId);

/**
 * Owns the active profile (the in-memory source of truth for progression) and its slot IO.
 * Each save keeps a primary slot plus a backup (last known-good) slot; loading falls back to the
 * backup if the primary is corrupt or was interrupted mid-write.
 */
UCLASS()
class MERIDIAN_API UMeridianSaveSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	/** Creates a fresh in-memory profile (not written until SaveActiveProfile). */
	UFUNCTION(BlueprintCallable, Category = "Meridian|Save")
	FMeridianResult StartNewProfile(const FString& ProfileId);

	/** Writes the active profile. Refused while a world travel is in progress. */
	UFUNCTION(BlueprintCallable, Category = "Meridian|Save")
	FMeridianResult SaveActiveProfile();

	/** Loads a profile and makes it active. bRestoredFromBackup tells the UI to inform the player. */
	UFUNCTION(BlueprintCallable, Category = "Meridian|Save")
	FMeridianResult LoadProfile(const FString& ProfileId, bool& bRestoredFromBackup);

	UFUNCTION(BlueprintPure, Category = "Meridian|Save")
	bool HasActiveProfile() const { return bHasActiveProfile; }

	/** Forgets the in-memory profile without saving it (its save slot was deleted from the main menu). */
	void CloseActiveProfile() { ActiveProfile = FMeridianSaveData(); bHasActiveProfile = false; }

	/** Null when no profile is active. */
	FMeridianSaveData* GetActiveProfile() { return bHasActiveProfile ? &ActiveProfile : nullptr; }
	const FMeridianSaveData* GetActiveProfile() const { return bHasActiveProfile ? &ActiveProfile : nullptr; }

	/** Slot IO used by the subsystem and by disk-level tests. Rotates primary -> backup before writing. */
	static FMeridianResult WriteProfileToSlots(const FMeridianSaveData& Data);
	static FMeridianResult ReadProfileFromSlots(const FString& ProfileId, FMeridianSaveData& OutData, bool& bOutUsedBackup);
	static void DeleteProfileSlots(const FString& ProfileId);

	/** True when the profile has a primary or backup save file (readable or not). */
	static bool HasProfileSlots(const FString& ProfileId);

	UPROPERTY(BlueprintAssignable, Category = "Meridian|Save")
	FMeridianProfileEvent OnProfileLoaded;

	UPROPERTY(BlueprintAssignable, Category = "Meridian|Save")
	FMeridianProfileEvent OnProfileSaved;

private:
	FMeridianSaveData ActiveProfile;
	bool bHasActiveProfile = false;
};
