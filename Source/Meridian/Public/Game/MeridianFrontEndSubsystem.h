#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Core/MeridianResult.h"
#include "Save/MeridianSaveTypes.h"
#include "MeridianFrontEndSubsystem.generated.h"

/**
 * Game flow outside play: continue, new game, settings, return to the main menu, quit
 * (ProjectBrief/DESIGN/04_UI_UX.md). The menus (UMeridianMenuSubsystem) and the autoplay call these same
 * functions. The Prepare* functions do the profile work without opening a map, so they are testable.
 *
 * One profile slot: "Slot1", or -MeridianProfile=<Id>. A new game never replaces an existing save without
 * explicit confirmation. Settings belong to the profile; before a profile is active (main menu) they are
 * kept as pending settings and become the new profile's settings.
 */
UCLASS()
class MERIDIAN_API UMeridianFrontEndSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	static const TCHAR* MainMenuMap;

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	UFUNCTION(BlueprintPure, Category = "Meridian|FrontEnd")
	const FString& GetProfileId() const { return ProfileId; }

	/** True when the slot holds a readable save; OutSummary describes it ("Echoes of the Forgotten - saved ..."). */
	UFUNCTION(BlueprintCallable, Category = "Meridian|FrontEnd")
	bool GetContinueInfo(FText& OutSummary) const;

	/** True when the slot has save files at all (readable or not): a new game would replace them. */
	UFUNCTION(BlueprintPure, Category = "Meridian|FrontEnd")
	bool HasSaveFiles() const;

	/** Loads the slot's profile (backup fallback reported through the notice and feedback). */
	FMeridianResult PrepareContinue(bool& bOutRestoredFromBackup);

	/** PrepareContinue, then opens the map of the world the profile is in. */
	UFUNCTION(BlueprintCallable, Category = "Meridian|FrontEnd")
	FMeridianResult ContinueGame();

	/** Starts and saves a new profile with the pending settings. Fails with ConfirmationRequired if a save exists. */
	FMeridianResult PrepareNewGame(bool bConfirmOverwrite);

	/** PrepareNewGame, then opens The Meridian. */
	UFUNCTION(BlueprintCallable, Category = "Meridian|FrontEnd")
	FMeridianResult StartNewGame(bool bConfirmOverwrite);

	/** Saves (when allowed) and opens the main menu. */
	UFUNCTION(BlueprintCallable, Category = "Meridian|FrontEnd")
	FMeridianResult ReturnToMainMenu();

	UFUNCTION(BlueprintCallable, Category = "Meridian|FrontEnd")
	void QuitGame();

	/** The active profile's settings, or the pending ones before a profile is active. */
	UFUNCTION(BlueprintPure, Category = "Meridian|FrontEnd")
	FMeridianSettingsData GetSettings() const;

	/** Applies settings immediately (audio, camera, HUD); bSave also writes the active profile. */
	UFUNCTION(BlueprintCallable, Category = "Meridian|FrontEnd")
	FMeridianResult ApplySettings(const FMeridianSettingsData& Settings, bool bSave);

	/** Remaps one control (MeridianControls::Rebind), applies it at once and saves. OutMessage says what changed. */
	FMeridianResult RebindKey(FName Slot, const FKey& Key, FText& OutMessage);

	/** Restores every control to its default key and saves. */
	FMeridianResult ResetControls();

	/** A message for the main menu (e.g. "the save could not be read"); empty when none. */
	UFUNCTION(BlueprintPure, Category = "Meridian|FrontEnd")
	FText GetNotice() const { return Notice; }

	void ClearNotice() { Notice = FText::GetEmpty(); }

	/** Tests use their own profile so they never touch the player's save. */
	void SetProfileIdForTesting(const FString& InProfileId) { ProfileId = InProfileId; }

private:
	FMeridianResult OpenWorldMap(FGameplayTag WorldId);
	void ApplyToRunningGame(const FMeridianSettingsData& Settings);

	FString ProfileId = TEXT("Slot1");
	FMeridianSettingsData PendingSettings;
	FText Notice;
};
