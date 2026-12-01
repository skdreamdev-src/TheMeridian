#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Core/MeridianResult.h"
#include "Save/MeridianSaveTypes.h"
#include "MeridianFrontEndSubsystem.generated.h"

/** What the save-slot picker shows for one slot. */
USTRUCT(BlueprintType)
struct MERIDIAN_API FMeridianSaveSlotInfo
{
	GENERATED_BODY()

	/** 0-based; the player sees Index + 1. */
	UPROPERTY(BlueprintReadOnly, Category = "Meridian|FrontEnd")
	int32 Index = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Meridian|FrontEnd")
	FString ProfileId;

	/** Primary or backup save files exist (readable or not). */
	UPROPERTY(BlueprintReadOnly, Category = "Meridian|FrontEnd")
	bool bHasFiles = false;

	/** The save (or its backup) can be read and continued. */
	UPROPERTY(BlueprintReadOnly, Category = "Meridian|FrontEnd")
	bool bReadable = false;

	UPROPERTY(BlueprintReadOnly, Category = "Meridian|FrontEnd")
	FDateTime LastSavedUtc;

	/** "Slot 2 - The Last Train Home - saved ...", "Slot 2 - Empty" or "Slot 2 - could not be read". */
	UPROPERTY(BlueprintReadOnly, Category = "Meridian|FrontEnd")
	FText Summary;
};

/**
 * Game flow outside play: continue, new game, settings, return to the main menu, quit
 * (ProjectBrief/DESIGN/04_UI_UX.md). The menus (UMeridianMenuSubsystem) and the autoplay call these same
 * functions. The Prepare* functions do the profile work without opening a map, so they are testable.
 *
 * Three save slots (decision 0015): profiles "Slot1".."Slot3", or <Name>1..3 with -MeridianSaveSlots=<Name>
 * (the autoplay and tests use their own names so they never touch the player's saves). Continue picks the
 * most recently saved readable slot; Load Game and New Game pick a slot explicitly. A new game never replaces
 * an existing save without explicit confirmation. Settings belong to the profile; before a profile is active
 * (main menu) they are kept as pending settings and become the new profile's settings. At launch the menu
 * takes the settings of the most recent save, so text size, audio and controls are the player's own.
 */
UCLASS()
class MERIDIAN_API UMeridianFrontEndSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	static const TCHAR* MainMenuMap;

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	static constexpr int32 SlotCount = 3;

	/** The profile ID of the selected slot. */
	UFUNCTION(BlueprintPure, Category = "Meridian|FrontEnd")
	const FString& GetProfileId() const { return ProfileId; }

	/** The profile ID behind a slot (0-based): <Name><Index + 1>. */
	FString GetSlotProfileId(int32 Index) const;

	UFUNCTION(BlueprintPure, Category = "Meridian|FrontEnd")
	int32 GetSelectedSlot() const { return SelectedSlot; }

	/** Makes a slot the one New Game, Continue (via PrepareContinue) and saving use. InvalidArgument when out of range. */
	FMeridianResult SelectSlot(int32 Index);

	/** Reads every slot from disk (primary, else backup). */
	TArray<FMeridianSaveSlotInfo> GetSlots() const;
	FMeridianSaveSlotInfo GetSlotInfo(int32 Index) const;

	/** The most recently saved readable slot, or INDEX_NONE. */
	int32 FindLatestSlot() const;

	/** True when the latest readable slot exists; OutSummary describes it ("Slot 2 - Echoes of the Forgotten - saved ..."). */
	UFUNCTION(BlueprintCallable, Category = "Meridian|FrontEnd")
	bool GetContinueInfo(FText& OutSummary) const;

	/** True when the selected slot has save files at all (readable or not): a new game would replace them. */
	UFUNCTION(BlueprintPure, Category = "Meridian|FrontEnd")
	bool HasSaveFiles() const;

	/** True when any slot has save files (Load Game is offered). */
	bool HasAnySaveFiles() const;

	/** Loads the selected slot's profile (backup fallback reported through the notice and feedback). */
	FMeridianResult PrepareContinue(bool& bOutRestoredFromBackup);

	/** Selects the latest readable slot, loads it and opens the map of the world the profile is in. */
	UFUNCTION(BlueprintCallable, Category = "Meridian|FrontEnd")
	FMeridianResult ContinueGame();

	/** Load Game: selects the slot, loads it and opens its world. */
	FMeridianResult LoadGame(int32 Index);

	/** Starts and saves a new profile in the selected slot with the pending settings. Fails with ConfirmationRequired if a save exists. */
	FMeridianResult PrepareNewGame(bool bConfirmOverwrite);

	/** PrepareNewGame, then opens The Meridian. */
	UFUNCTION(BlueprintCallable, Category = "Meridian|FrontEnd")
	FMeridianResult StartNewGame(bool bConfirmOverwrite);

	/**
	 * Deletes a slot's save and its backup (the menu asks first). If that profile is the one in memory it is
	 * closed too, so nothing writes it back. Refused (ConfirmationRequired) unless bConfirmed.
	 */
	FMeridianResult DeleteSlot(int32 Index, bool bConfirmed);

	/**
	 * Called when the main menu opens. Before any profile is active this takes the settings of the most recent
	 * save as the pending settings and applies them, so the menu itself uses the player's text size, audio and
	 * controls.
	 */
	void PrepareMainMenu();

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

	/** Tests use their own slot names so they never touch the player's saves. Selects slot 1. */
	void SetSlotNameForTesting(const FString& InSlotName);

private:
	FMeridianResult OpenWorldMap(FGameplayTag WorldId);
	void ApplyToRunningGame(const FMeridianSettingsData& Settings);

	FString SlotName = TEXT("Slot");
	int32 SelectedSlot = 0;
	FString ProfileId = TEXT("Slot1");
	FMeridianSettingsData PendingSettings;
	FText Notice;
};
