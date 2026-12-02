#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "UI/MeridianFieldBook.h"
#include "MeridianMenuSubsystem.generated.h"

class SWidget;

UENUM(BlueprintType)
enum class EMeridianMenuScreen : uint8
{
	None,
	Main,
	ConfirmNewGame,
	Pause,
	ConfirmReturnToMenu,
	Settings,
	/** The finale's epilogue: the ending and what the player changed; Continue returns to the Meridian. */
	Epilogue,
	/** The save-slot picker, for New Game or Load Game (decision 0015). */
	SaveSlots,
	ConfirmDeleteSave,
	/** The credits: the engine notice, third-party assets and their licences (decision 0020). */
	Credits,
	/** The Field Book during play: journal, inventory, map, train panel, hub console (decision 0021). */
	FieldBook
};

/**
 * Menus (ProjectBrief/DESIGN/04_UI_UX.md): main menu, pause menu, settings and confirmations, built in
 * Slate from code (graybox stage; art direction later). Keyboard, mouse and gamepad navigable; Escape / B
 * goes back. Every button calls UMeridianFrontEndSubsystem, which the autoplay also drives directly.
 *
 * The screen state is logical and always tracked; a widget is added only when there is a game viewport.
 */
UCLASS()
class MERIDIAN_API UMeridianMenuSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	UFUNCTION(BlueprintCallable, Category = "Meridian|Menu")
	void ShowMainMenu();

	/** Opens the pause menu and pauses the game. */
	UFUNCTION(BlueprintCallable, Category = "Meridian|Menu")
	void ShowPauseMenu();

	/** Opens settings; Back returns to the screen that opened it. */
	UFUNCTION(BlueprintCallable, Category = "Meridian|Menu")
	void ShowSettings();

	/** Pause menu open/closed (Escape / Start during play). */
	UFUNCTION(BlueprintCallable, Category = "Meridian|Menu")
	void TogglePauseMenu();

	/** Closes any in-game menu and resumes play. The main menu cannot be closed this way. */
	UFUNCTION(BlueprintCallable, Category = "Meridian|Menu")
	void CloseMenus();

	/** Settings > Controls: the next key pressed (Escape cancels) is bound to Slot. */
	void BeginRebind(FName Slot);
	/** Consumes Key if a rebinding is waiting for one; returns whether it did. */
	bool HandleRebindKey(const FKey& Key);
	FName GetPendingRebind() const { return PendingRebindSlot; }

	/** Pauses and shows the finale epilogue (MeridianEpilogue::Compose). */
	void ShowEpilogue(const TArray<FText>& Lines);
	const TArray<FText>& GetEpilogueLines() const { return EpilogueLines; }

	/** The credits (main menu); Back returns to the main menu. */
	void ShowCredits();

	/** The save-slot picker: for a new game (any slot; a filled one asks first) or to load a save (with Delete). */
	void ShowSaveSlots(bool bForNewGame);
	bool IsSlotPickerForNewGame() const { return bSlotsForNewGame; }

	/** A slot was chosen in the picker: start a new game there, or load it. */
	void ChooseSlot(int32 Index);

	/** Delete in the picker: unconfirmed opens the confirmation (Cancel focused); confirmed deletes the slot's save. */
	void ChooseDeleteSlot(int32 Index, bool bConfirmed);
	int32 GetPendingDeleteSlot() const { return PendingDeleteSlot; }

	/** Escape / B: one step back (settings -> previous screen, confirmation -> its menu, pause -> resume). */
	void GoBack();

	/** Opens the Field Book on Tab and pauses the game (during play only). The journal page completes "Review Journal". */
	void ShowFieldBook(EMeridianFieldBookTab Tab);
	/** The Field Book key (Tab / View): opens the book on its last page, or closes it. */
	void ToggleFieldBook();
	void SetFieldBookTab(EMeridianFieldBookTab Tab);
	/** Next (+1) or previous (-1) page, wrapping (LB / RB). */
	void CycleFieldBookTab(int32 Direction);
	EMeridianFieldBookTab GetFieldBookTab() const { return FieldBookTab; }
	/** The book's own keys while it is open: its key closes it, shoulders and 1-5 turn pages. Returns whether Key was used. */
	bool HandleFieldBookKey(const FKey& Key);

	/** What the book's buttons do; each says what happened on the book's status line and redraws the page. */
	void FieldBookTrack(FName QuestId);
	void FieldBookMoveItem(FName ItemId, bool bStore);
	void FieldBookSetPower(EMeridianPowerPreset Preset);
	void CycleInventoryCategory();
	void SetInventorySearch(const FString& Text);
	const FMeridianInventoryFilter& GetInventoryFilter() const { return InventoryFilter; }

	UFUNCTION(BlueprintPure, Category = "Meridian|Menu")
	EMeridianMenuScreen GetScreen() const { return Screen; }

	/** True when the current screen's widget is in the game viewport (false headless without a viewport). */
	UFUNCTION(BlueprintPure, Category = "Meridian|Menu")
	bool IsWidgetOnScreen() const;

	/** Last front-end result shown to the player (for tests and the menu notice line). */
	FText GetStatusText() const { return StatusText; }

	// Called by the widgets.
	void ChooseContinue();
	void ChooseNewGame(bool bConfirmed);
	void ChooseReturnToMenu(bool bConfirmed);
	void ChooseQuit();

private:
	void SetScreen(EMeridianMenuScreen NewScreen);
	void RemoveWidget();

	EMeridianMenuScreen Screen = EMeridianMenuScreen::None;
	EMeridianMenuScreen SettingsReturnScreen = EMeridianMenuScreen::Main;
	EMeridianMenuScreen ConfirmNewGameReturnScreen = EMeridianMenuScreen::Main;
	bool bSlotsForNewGame = false;
	int32 PendingDeleteSlot = INDEX_NONE;
	TSharedPtr<SWidget> Widget;
	TWeakObjectPtr<class UGameViewportClient> WidgetViewport;
	FText StatusText;
	TArray<FText> EpilogueLines;
	FName PendingRebindSlot;
	FDelegateHandle PreLoadMapHandle;
	EMeridianFieldBookTab FieldBookTab = EMeridianFieldBookTab::Journal;
	FMeridianInventoryFilter InventoryFilter;
};
