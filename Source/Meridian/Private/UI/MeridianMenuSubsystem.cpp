#include "UI/MeridianMenuSubsystem.h"
#include "UI/MeridianCredits.h"
#include "UI/MeridianMenuWidgets.h"
#include "Core/MeridianProfileAccess.h"
#include "Quest/MeridianQuestDefinition.h"
#include "Quest/MeridianQuestSubsystem.h"
#include "Train/MeridianTrainTypes.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "Game/MeridianControls.h"
#include "Game/MeridianFrontEndSubsystem.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"
#include "Meridian.h"
#include "Styling/CoreStyle.h"
#include "UObject/UObjectGlobals.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SCheckBox.h"
#include "Widgets/Input/SSlider.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SSpacer.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/Text/STextBlock.h"
#include "Containers/Ticker.h"
#include "HAL/PlatformMisc.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"

namespace
{
	using namespace MeridianMenuWidgets;

	/** Screens of the main menu (no game running behind them): pause can neither open over them nor close them. */
	bool IsFrontEndScreen(EMeridianMenuScreen Screen)
	{
		return Screen == EMeridianMenuScreen::Main || Screen == EMeridianMenuScreen::ConfirmNewGame
			|| Screen == EMeridianMenuScreen::SaveSlots || Screen == EMeridianMenuScreen::ConfirmDeleteSave;
	}

	/** Escape / B / Start go one step back. */
	DECLARE_DELEGATE_RetVal_OneParam(bool, FMeridianKeyCapture, const FKey&);

	class SMeridianMenuRoot : public SCompoundWidget
	{
	public:
		SLATE_BEGIN_ARGS(SMeridianMenuRoot) {}
			SLATE_DEFAULT_SLOT(FArguments, Content)
			SLATE_EVENT(FSimpleDelegate, OnBack)
			SLATE_EVENT(FMeridianKeyCapture, OnKeyCapture)
		SLATE_END_ARGS()

		void Construct(const FArguments& InArgs)
		{
			OnBack = InArgs._OnBack;
			OnKeyCapture = InArgs._OnKeyCapture;
			ChildSlot[InArgs._Content.Widget];
		}

		virtual bool SupportsKeyboardFocus() const override { return true; }

		virtual FReply OnKeyDown(const FGeometry& Geometry, const FKeyEvent& KeyEvent) override
		{
			const FKey Key = KeyEvent.GetKey();
			if (OnKeyCapture.IsBound() && OnKeyCapture.Execute(Key))
			{
				return FReply::Handled(); // a control is being remapped
			}
			if (Key == EKeys::Escape || Key == EKeys::Gamepad_FaceButton_Right || Key == EKeys::Gamepad_Special_Right)
			{
				OnBack.ExecuteIfBound();
				return FReply::Handled();
			}
			return FReply::Unhandled();
		}

	private:
		FSimpleDelegate OnBack;
		FMeridianKeyCapture OnKeyCapture;
	};

	TSharedRef<SWidget> MakeMainMenu(const FMenuWeak& Menu, const FFrontEndWeak& FrontEnd, TSharedPtr<SWidget>& OutFocus)
	{
		FText Summary;
		const bool bCanContinue = FrontEnd->GetContinueInfo(Summary);
		TSharedRef<SVerticalBox> Rows = SNew(SVerticalBox);
		AddRow(Rows, Label(FrontEnd, NSLOCTEXT("Meridian", "Title", "THE MERIDIAN"), 56.0f, MenuText, true), 0.0f);
		AddRow(Rows, Label(FrontEnd, NSLOCTEXT("Meridian", "Subtitle", "EIGHT WORLDS"), 26.0f, MenuAccent), 0.0f);
		AddRow(Rows, Label(FrontEnd, NSLOCTEXT("Meridian", "BuildTag", "Graybox build: the whole campaign, placeholder art and sound"), 14.0f, MenuDim), 4.0f);
		AddRow(Rows, SNew(SSpacer).Size(FVector2D(1.0f, 28.0f)), 0.0f);

		TSharedRef<SButton> Continue = MenuButton(FrontEnd, NSLOCTEXT("Meridian", "Continue", "Continue"), [Menu]() { if (Menu.IsValid()) { Menu->ChooseContinue(); } }, bCanContinue);
		TSharedRef<SButton> NewGame = MenuButton(FrontEnd, NSLOCTEXT("Meridian", "NewGame", "New Game"), [Menu]() { if (Menu.IsValid()) { Menu->ShowSaveSlots(true); } });
		AddRow(Rows, Continue);
		if (!Summary.IsEmpty())
		{
			AddRow(Rows, Label(FrontEnd, Summary, 15.0f, MenuDim), 0.0f);
		}
		AddRow(Rows, NewGame);
		AddRow(Rows, MenuButton(FrontEnd, NSLOCTEXT("Meridian", "LoadGame", "Load Game"), [Menu]() { if (Menu.IsValid()) { Menu->ShowSaveSlots(false); } },
			FrontEnd->HasAnySaveFiles()));
		AddRow(Rows, MenuButton(FrontEnd, NSLOCTEXT("Meridian", "Settings", "Settings"), [Menu]() { if (Menu.IsValid()) { Menu->ShowSettings(); } }));
		AddRow(Rows, MenuButton(FrontEnd, NSLOCTEXT("Meridian", "CreditsButton", "Credits"), [Menu]() { if (Menu.IsValid()) { Menu->ShowCredits(); } }));
		AddRow(Rows, MenuButton(FrontEnd, NSLOCTEXT("Meridian", "QuitDesktop", "Quit"), [Menu]() { if (Menu.IsValid()) { Menu->ChooseQuit(); } }));
		AddRow(Rows, Label(FrontEnd, TAttribute<FText>::CreateLambda([Menu, FrontEnd]()
		{
			const FText Status = Menu.IsValid() ? Menu->GetStatusText() : FText::GetEmpty();
			return !Status.IsEmpty() ? Status : (FrontEnd.IsValid() ? FrontEnd->GetNotice() : FText::GetEmpty());
		}), 16.0f, MenuAccent), 16.0f);
		OutFocus = bCanContinue ? StaticCastSharedRef<SWidget>(Continue) : StaticCastSharedRef<SWidget>(NewGame);
		return Panel(Rows, 0.9f);
	}

	TSharedRef<SWidget> MakeSaveSlots(const FMenuWeak& Menu, const FFrontEndWeak& FrontEnd, bool bForNewGame, TSharedPtr<SWidget>& OutFocus)
	{
		TSharedRef<SVerticalBox> Rows = SNew(SVerticalBox);
		AddRow(Rows, Label(FrontEnd, bForNewGame ? NSLOCTEXT("Meridian", "NewGameTitle", "New Game") : NSLOCTEXT("Meridian", "LoadGameTitle", "Load Game"),
			40.0f, MenuText, true), 0.0f);
		AddRow(Rows, Label(FrontEnd, bForNewGame
			? NSLOCTEXT("Meridian", "NewGameHint", "Choose a slot. A slot that holds a save asks before it is replaced.")
			: NSLOCTEXT("Meridian", "LoadGameHint", "Choose a save to continue."), 16.0f, MenuDim), 4.0f);
		AddRow(Rows, SNew(SSpacer).Size(FVector2D(1.0f, 12.0f)), 0.0f);

		const int32 Latest = FrontEnd->FindLatestSlot();
		for (const FMeridianSaveSlotInfo& Info : FrontEnd->GetSlots())
		{
			const int32 Index = Info.Index;
			TSharedRef<SButton> Choose = MenuButton(FrontEnd, Info.Summary, [Menu, Index]() { if (Menu.IsValid()) { Menu->ChooseSlot(Index); } },
				bForNewGame || Info.bReadable, 18.0f);
			TSharedRef<SHorizontalBox> Line = SNew(SHorizontalBox) + SHorizontalBox::Slot().FillWidth(1.0f)[Choose];
			if (!bForNewGame && Info.bHasFiles)
			{
				Line->AddSlot().AutoWidth().Padding(8.0f, 0.0f, 0.0f, 0.0f)
				[
					MenuButton(FrontEnd, NSLOCTEXT("Meridian", "DeleteSave", "Delete"), [Menu, Index]() { if (Menu.IsValid()) { Menu->ChooseDeleteSlot(Index, false); } }, true, 18.0f)
				];
			}
			AddRow(Rows, Line);
			// New game: the first empty slot. Load: the most recent save.
			if (!OutFocus.IsValid() && (bForNewGame ? !Info.bHasFiles : Index == Latest))
			{
				OutFocus = Choose;
			}
		}
		AddRow(Rows, Label(FrontEnd, TAttribute<FText>::CreateLambda([Menu]() { return Menu.IsValid() ? Menu->GetStatusText() : FText::GetEmpty(); }), 16.0f, MenuAccent), 8.0f);
		TSharedRef<SButton> Back = MenuButton(FrontEnd, NSLOCTEXT("Meridian", "Back", "Back"), [Menu]() { if (Menu.IsValid()) { Menu->GoBack(); } });
		AddRow(Rows, Back, 12.0f);
		if (!OutFocus.IsValid())
		{
			OutFocus = Back; // every slot is taken (new game) or none can be loaded: the safe choice
		}
		return Panel(Rows, 0.9f, 760.0f);
	}

	TSharedRef<SWidget> MakeConfirm(const FFrontEndWeak& FrontEnd, const FText& Question, const FText& ConfirmText,
		TFunction<void()> OnConfirm, TFunction<void()> OnCancel, TSharedPtr<SWidget>& OutFocus)
	{
		TSharedRef<SVerticalBox> Rows = SNew(SVerticalBox);
		AddRow(Rows, Label(FrontEnd, Question, 22.0f), 0.0f);
		AddRow(Rows, SNew(SSpacer).Size(FVector2D(1.0f, 16.0f)), 0.0f);
		AddRow(Rows, MenuButton(FrontEnd, ConfirmText, OnConfirm));
		TSharedRef<SButton> Cancel = MenuButton(FrontEnd, NSLOCTEXT("Meridian", "Cancel", "Cancel"), OnCancel);
		AddRow(Rows, Cancel);
		OutFocus = Cancel; // the safe choice is focused
		return Panel(Rows, 0.92f);
	}

	TSharedRef<SWidget> MakePauseMenu(const FMenuWeak& Menu, const FFrontEndWeak& FrontEnd, TSharedPtr<SWidget>& OutFocus)
	{
		TSharedRef<SVerticalBox> Rows = SNew(SVerticalBox);
		AddRow(Rows, Label(FrontEnd, NSLOCTEXT("Meridian", "Paused", "Paused"), 40.0f, MenuText, true), 0.0f);
		AddRow(Rows, SNew(SSpacer).Size(FVector2D(1.0f, 16.0f)), 0.0f);
		TSharedRef<SButton> Resume = MenuButton(FrontEnd, NSLOCTEXT("Meridian", "Resume", "Resume"), [Menu]() { if (Menu.IsValid()) { Menu->CloseMenus(); } });
		AddRow(Rows, Resume);
		AddRow(Rows, MenuButton(FrontEnd, NSLOCTEXT("Meridian", "Settings", "Settings"), [Menu]() { if (Menu.IsValid()) { Menu->ShowSettings(); } }));
		AddRow(Rows, MenuButton(FrontEnd, NSLOCTEXT("Meridian", "ToMainMenu", "Return to Main Menu"), [Menu]() { if (Menu.IsValid()) { Menu->ChooseReturnToMenu(false); } }));
		AddRow(Rows, MenuButton(FrontEnd, NSLOCTEXT("Meridian", "QuitToDesktop", "Quit to Desktop"), [Menu]() { if (Menu.IsValid()) { Menu->ChooseQuit(); } }));
		OutFocus = Resume;
		return Panel(Rows, 0.65f);
	}

	TSharedRef<SWidget> MakeEpilogue(const FMenuWeak& Menu, const FFrontEndWeak& FrontEnd, const TArray<FText>& Lines, TSharedPtr<SWidget>& OutFocus)
	{
		TSharedRef<SVerticalBox> List = SNew(SVerticalBox);
		for (const FText& Text : Lines)
		{
			AddRow(List, Label(FrontEnd, Text, 19.0f), 10.0f);
		}
		TSharedRef<SVerticalBox> Rows = SNew(SVerticalBox);
		AddRow(Rows, Label(FrontEnd, NSLOCTEXT("Meridian", "EpilogueTitle", "The Convergence"), 40.0f, MenuText, true), 0.0f);
		Rows->AddSlot().MaxHeight(560.0f).Padding(0.0f, 8.0f)[SNew(SScrollBox) + SScrollBox::Slot()[List]];
		TSharedRef<SButton> Continue = MenuButton(FrontEnd, NSLOCTEXT("Meridian", "EpilogueContinue", "Continue in the Meridian"),
			[Menu]() { if (Menu.IsValid()) { Menu->CloseMenus(); } });
		AddRow(Rows, Continue, 12.0f);
		OutFocus = Continue;
		return Panel(Rows, 0.92f, 820.0f);
	}

	TSharedRef<SWidget> MakeCredits(const FMenuWeak& Menu, const FFrontEndWeak& FrontEnd, TSharedPtr<SWidget>& OutFocus)
	{
		TSharedRef<SVerticalBox> List = SNew(SVerticalBox);
		for (const FText& Text : MeridianCredits::Lines())
		{
			AddRow(List, Label(FrontEnd, Text, 18.0f), 8.0f);
		}
		TSharedRef<SVerticalBox> Rows = SNew(SVerticalBox);
		AddRow(Rows, Label(FrontEnd, NSLOCTEXT("Meridian", "CreditsTitle", "Credits"), 40.0f, MenuText, true), 0.0f);
		Rows->AddSlot().MaxHeight(560.0f).Padding(0.0f, 8.0f)[SNew(SScrollBox) + SScrollBox::Slot()[List]];
		TSharedRef<SButton> Back = MenuButton(FrontEnd, NSLOCTEXT("Meridian", "Back", "Back"), [Menu]() { if (Menu.IsValid()) { Menu->GoBack(); } });
		AddRow(Rows, Back, 12.0f);
		OutFocus = Back;
		return Panel(Rows, 0.92f, 820.0f);
	}

	TSharedRef<SWidget> MakeSettings(const FMenuWeak& Menu, const FFrontEndWeak& FrontEnd, TSharedPtr<SWidget>& OutFocus)
	{
		TSharedRef<FMeridianSettingsData> Working = MakeShared<FMeridianSettingsData>(FrontEnd->GetSettings());
		// Controls change through RebindKey, so take the live bindings before applying the rest.
		auto Apply = [FrontEnd, Working]() { if (FrontEnd.IsValid()) { Working->Controls = FrontEnd->GetSettings().Controls; FrontEnd->ApplySettings(*Working, false); } };

		TSharedRef<SVerticalBox> List = SNew(SVerticalBox);
		auto Heading = [&](const FText& Text) { AddRow(List, Label(FrontEnd, Text, 24.0f, MenuAccent, true), 18.0f); };
		auto Row = [&](const FText& Text, TSharedRef<SWidget> Control)
		{
			AddRow(List, SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(0.5f).VAlign(VAlign_Center)[Label(FrontEnd, Text, 18.0f)]
				+ SHorizontalBox::Slot().FillWidth(0.5f).VAlign(VAlign_Center)[Control], 4.0f);
		};
		auto Slider = [&](const FText& Text, float* Field, float Min, float Max, bool bPercent)
		{
			Row(Text, SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
				[
					SNew(SSlider).MinValue(Min).MaxValue(Max).StepSize(0.05f)
						.Value_Lambda([Working, Field]() { return *Field; })
						.OnValueChanged_Lambda([Working, Field, Apply](float Value) { *Field = Value; Apply(); })
				]
				+ SHorizontalBox::Slot().AutoWidth().Padding(12.0f, 0.0f, 0.0f, 0.0f).VAlign(VAlign_Center)
				[
					Label(FrontEnd, TAttribute<FText>::CreateLambda([Working, Field, bPercent]()
					{
						return bPercent ? FText::AsPercent(*Field) : FText::Format(NSLOCTEXT("Meridian", "ScaleValue", "{0}x"), FText::AsNumber(*Field));
					}), 16.0f, MenuDim)
				]);
		};
		auto Toggle = [&](const FText& Text, bool* Field)
		{
			Row(Text, SNew(SCheckBox)
				.IsChecked_Lambda([Working, Field]() { return *Field ? ECheckBoxState::Checked : ECheckBoxState::Unchecked; })
				.OnCheckStateChanged_Lambda([Working, Field, Apply](ECheckBoxState State) { *Field = State == ECheckBoxState::Checked; Apply(); }));
		};

		FMeridianAudioSettings& Audio = Working->Audio;
		FMeridianAccessibilitySettings& Access = Working->Accessibility;
		Heading(NSLOCTEXT("Meridian", "AudioHeading", "Audio"));
		Slider(NSLOCTEXT("Meridian", "Master", "Master"), &Audio.MasterVolume, 0.0f, 1.0f, true);
		Slider(NSLOCTEXT("Meridian", "Music", "Music"), &Audio.MusicVolume, 0.0f, 1.0f, true);
		Slider(NSLOCTEXT("Meridian", "Ambience", "Ambience"), &Audio.AmbienceVolume, 0.0f, 1.0f, true);
		Slider(NSLOCTEXT("Meridian", "Sfx", "Effects"), &Audio.SfxVolume, 0.0f, 1.0f, true);
		Slider(NSLOCTEXT("Meridian", "Ui", "Interface"), &Audio.UiVolume, 0.0f, 1.0f, true);
		Slider(NSLOCTEXT("Meridian", "DialogueVol", "Dialogue"), &Audio.DialogueVolume, 0.0f, 1.0f, true);
		Slider(NSLOCTEXT("Meridian", "Vehicle", "Vehicles"), &Audio.VehicleVolume, 0.0f, 1.0f, true);
		Slider(NSLOCTEXT("Meridian", "Creature", "Creatures"), &Audio.CreatureVolume, 0.0f, 1.0f, true);

		Heading(NSLOCTEXT("Meridian", "TextHeading", "Subtitles and text"));
		Toggle(NSLOCTEXT("Meridian", "Subtitles", "Subtitles"), &Access.bSubtitlesEnabled);
		Toggle(NSLOCTEXT("Meridian", "SpeakerNames", "Speaker names"), &Access.bSubtitleSpeakerLabels);
		Row(NSLOCTEXT("Meridian", "SubtitleSize", "Subtitle size"), MenuButton(FrontEnd, TAttribute<FText>::CreateLambda([Working]()
		{
			switch (Working->Accessibility.SubtitleSize)
			{
			case EMeridianSubtitleSize::Small: return NSLOCTEXT("Meridian", "SubSmall", "Small");
			case EMeridianSubtitleSize::Medium: return NSLOCTEXT("Meridian", "SubMedium", "Medium");
			case EMeridianSubtitleSize::Large: return NSLOCTEXT("Meridian", "SubLarge", "Large");
			case EMeridianSubtitleSize::ExtraLarge: return NSLOCTEXT("Meridian", "SubExtraLarge", "Extra large");
			}
			return FText::GetEmpty();
		}), [Working, Apply]()
		{
			const uint8 Next = (static_cast<uint8>(Working->Accessibility.SubtitleSize) + 1) % (static_cast<uint8>(EMeridianSubtitleSize::ExtraLarge) + 1);
			Working->Accessibility.SubtitleSize = static_cast<EMeridianSubtitleSize>(Next);
			Apply();
		}));
		Slider(NSLOCTEXT("Meridian", "SubtitleBackground", "Subtitle background"), &Access.SubtitleBackgroundOpacity, 0.0f, 1.0f, true);
		Slider(NSLOCTEXT("Meridian", "TextSize", "Text size"), &Access.TextScale, 0.75f, 2.0f, false);
		Row(NSLOCTEXT("Meridian", "ColourVision", "Colour vision"), MenuButton(FrontEnd, TAttribute<FText>::CreateLambda([Working]()
		{
			switch (Working->Accessibility.ColourVision)
			{
			case EMeridianColourVision::Standard: return NSLOCTEXT("Meridian", "VisionStandard", "Standard");
			case EMeridianColourVision::RedGreen: return NSLOCTEXT("Meridian", "VisionRedGreen", "Red-green");
			case EMeridianColourVision::BlueYellow: return NSLOCTEXT("Meridian", "VisionBlueYellow", "Blue-yellow");
			}
			return FText::GetEmpty();
		}), [Working, Apply]()
		{
			const uint8 Next = (static_cast<uint8>(Working->Accessibility.ColourVision) + 1) % (static_cast<uint8>(EMeridianColourVision::BlueYellow) + 1);
			Working->Accessibility.ColourVision = static_cast<EMeridianColourVision>(Next);
			Apply();
		}));
		Toggle(NSLOCTEXT("Meridian", "HighContrast", "High-contrast HUD"), &Access.bHighContrastHud);

		Heading(NSLOCTEXT("Meridian", "ComfortHeading", "Comfort"));
		Toggle(NSLOCTEXT("Meridian", "CameraShake", "Camera shake"), &Access.bCameraShake);
		Toggle(NSLOCTEXT("Meridian", "MotionBlur", "Motion blur"), &Access.bMotionBlur);
		Toggle(NSLOCTEXT("Meridian", "ReducedFlashes", "Reduce flashing"), &Access.bReducedFlashes);
		Toggle(NSLOCTEXT("Meridian", "ReducedPursuit", "Reduced pursuit intensity (slower, warned pursuers)"), &Access.bHouseReducedIntensity);
		Toggle(NSLOCTEXT("Meridian", "InstantGravity", "Gravity turns cut instantly (no camera roll)"), &Access.bInstantGravityTurns);
		Toggle(NSLOCTEXT("Meridian", "VehicleAssist", "Vehicle assist (the submersible and the train drive themselves)"), &Access.bVehicleAssist);
		Row(NSLOCTEXT("Meridian", "TimingAssist", "Timed challenges"), MenuButton(FrontEnd, TAttribute<FText>::CreateLambda([Working]()
		{
			switch (Working->Accessibility.TimingAssist)
			{
			case EMeridianTimingAssist::Standard: return NSLOCTEXT("Meridian", "TimingStandard", "Standard");
			case EMeridianTimingAssist::Relaxed: return NSLOCTEXT("Meridian", "TimingRelaxed", "Relaxed (+50% time)");
			case EMeridianTimingAssist::Untimed: return NSLOCTEXT("Meridian", "TimingUntimed", "Untimed");
			}
			return FText::GetEmpty();
		}), [Working, Apply]()
		{
			const uint8 Next = (static_cast<uint8>(Working->Accessibility.TimingAssist) + 1) % (static_cast<uint8>(EMeridianTimingAssist::Untimed) + 1);
			Working->Accessibility.TimingAssist = static_cast<EMeridianTimingAssist>(Next);
			Apply();
		}));
		Row(NSLOCTEXT("Meridian", "InteractMode", "Interact input"), MenuButton(FrontEnd, TAttribute<FText>::CreateLambda([Working]()
		{
			return Working->Accessibility.InteractHoldMode == EMeridianInputHoldMode::Hold
				? NSLOCTEXT("Meridian", "Hold", "Hold") : NSLOCTEXT("Meridian", "ToggleMode", "Toggle");
		}), [Working, Apply]()
		{
			Working->Accessibility.InteractHoldMode = Working->Accessibility.InteractHoldMode == EMeridianInputHoldMode::Hold
				? EMeridianInputHoldMode::Toggle : EMeridianInputHoldMode::Hold;
			Apply();
		}));

		Heading(NSLOCTEXT("Meridian", "ControlsHeading", "Controls"));
		AddRow(List, Label(FrontEnd, TAttribute<FText>::CreateLambda([Menu]() { return Menu.IsValid() ? Menu->GetStatusText() : FText::GetEmpty(); }), 16.0f, MenuDim), 2.0f);
		for (const FName Slot : MeridianControls::Slots())
		{
			Row(MeridianControls::SlotName(Slot), MenuButton(FrontEnd, TAttribute<FText>::CreateLambda([Menu, FrontEnd, Slot]()
			{
				if (Menu.IsValid() && Menu->GetPendingRebind() == Slot)
				{
					return NSLOCTEXT("Meridian", "PressAKey", "Press a key (Escape cancels)");
				}
				return FrontEnd.IsValid() ? MeridianControls::KeyFor(FrontEnd->GetSettings().Controls, Slot).GetDisplayName() : FText::GetEmpty();
			}), [Menu, Slot]() { if (Menu.IsValid()) { Menu->BeginRebind(Slot); } }));
		}
		AddRow(List, MenuButton(FrontEnd, NSLOCTEXT("Meridian", "ResetControls", "Reset controls"), [FrontEnd]() { if (FrontEnd.IsValid()) { FrontEnd->ResetControls(); } }), 6.0f);

		TSharedRef<SButton> Back = MenuButton(FrontEnd, NSLOCTEXT("Meridian", "Back", "Back"), [Menu]() { if (Menu.IsValid()) { Menu->GoBack(); } });
		TSharedRef<SVerticalBox> Rows = SNew(SVerticalBox);
		AddRow(Rows, Label(FrontEnd, NSLOCTEXT("Meridian", "SettingsTitle", "Settings"), 40.0f, MenuText, true), 0.0f);
		Rows->AddSlot().MaxHeight(560.0f).Padding(0.0f, 8.0f)[SNew(SScrollBox) + SScrollBox::Slot()[List]];
		AddRow(Rows, SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.0f).Padding(0.0f, 0.0f, 8.0f, 0.0f)
			[
				MenuButton(FrontEnd, NSLOCTEXT("Meridian", "Defaults", "Reset to defaults"), [FrontEnd, Working]()
				{
					*Working = FMeridianSettingsData(); // everything, controls included
					if (FrontEnd.IsValid()) { FrontEnd->ApplySettings(*Working, false); }
				})
			]
			+ SHorizontalBox::Slot().FillWidth(1.0f)[Back], 12.0f);
		OutFocus = Back;
		return Panel(Rows, 0.9f, 820.0f);
	}
}

void UMeridianMenuSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	Collection.InitializeDependency<UMeridianFrontEndSubsystem>();
	// Menus belong to the map they were opened in; a map change closes them (and never leaves the game paused).
	PreLoadMapHandle = FCoreUObjectDelegates::PreLoadMap.AddWeakLambda(this, [this](const FString&)
	{
		RemoveWidget();
		Screen = EMeridianMenuScreen::None;
		StatusText = FText::GetEmpty();
	});
}

void UMeridianMenuSubsystem::Deinitialize()
{
	FCoreUObjectDelegates::PreLoadMap.Remove(PreLoadMapHandle);
	RemoveWidget();
	Super::Deinitialize();
}

bool UMeridianMenuSubsystem::IsWidgetOnScreen() const
{
	return Widget.IsValid() && WidgetViewport.IsValid();
}

void UMeridianMenuSubsystem::ShowMainMenu()
{
	SetScreen(EMeridianMenuScreen::Main);

	// Release-candidate smoke test (decision 0020; works in Shipping, where the autoplay is compiled out):
	// -MeridianSmokeQuit [-MeridianSmokeFile=<path>] writes a marker once the main menu is up, then quits cleanly.
	static bool bSmokeArmed = false;
	if (!bSmokeArmed && FParse::Param(FCommandLine::Get(), TEXT("MeridianSmokeQuit")))
	{
		bSmokeArmed = true;
		FString Marker = FPaths::ProjectSavedDir() / TEXT("Smoke/smoke_ok.txt");
		FParse::Value(FCommandLine::Get(), TEXT("MeridianSmokeFile="), Marker);
		const TWeakObjectPtr<UMeridianMenuSubsystem> WeakThis(this);
		FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([WeakThis, Marker](float) -> bool
		{
			const int32 ShownScreen = WeakThis.IsValid() ? static_cast<int32>(WeakThis->GetScreen()) : -1;
			const FString Text = FString::Printf(TEXT("main menu shown; screen %d; version %s\n"), ShownScreen, FApp::GetBuildVersion());
			const bool bWritten = FFileHelper::SaveStringToFile(Text, *Marker);
			UE_LOG(LogMeridian, Display, TEXT("Smoke: main menu up, marker %s (%s); quitting"), *Marker, bWritten ? TEXT("written") : TEXT("NOT written"));
			FPlatformMisc::RequestExit(false, TEXT("MeridianSmokeQuit"));
			return false;
		}), 2.0f);
	}
}

void UMeridianMenuSubsystem::ShowPauseMenu()
{
	if (IsFrontEndScreen(Screen))
	{
		return;
	}
	if (UWorld* World = GetGameInstance()->GetWorld())
	{
		UGameplayStatics::SetGamePaused(World, true);
	}
	SetScreen(EMeridianMenuScreen::Pause);
}

void UMeridianMenuSubsystem::ShowSettings()
{
	if (Screen != EMeridianMenuScreen::Settings)
	{
		SettingsReturnScreen = Screen == EMeridianMenuScreen::None ? EMeridianMenuScreen::Pause : Screen;
	}
	SetScreen(EMeridianMenuScreen::Settings);
}

void UMeridianMenuSubsystem::TogglePauseMenu()
{
	if (Screen == EMeridianMenuScreen::None)
	{
		ShowPauseMenu();
	}
	else if (!IsFrontEndScreen(Screen) && !(Screen == EMeridianMenuScreen::Settings && SettingsReturnScreen == EMeridianMenuScreen::Main))
	{
		CloseMenus();
	}
}

void UMeridianMenuSubsystem::CloseMenus()
{
	if (IsFrontEndScreen(Screen))
	{
		return;
	}
	if (Screen == EMeridianMenuScreen::Settings)
	{
		UMeridianFrontEndSubsystem* FrontEnd = GetGameInstance()->GetSubsystem<UMeridianFrontEndSubsystem>();
		FrontEnd->ApplySettings(FrontEnd->GetSettings(), /*bSave*/ true);
	}
	SetScreen(EMeridianMenuScreen::None);
	if (UWorld* World = GetGameInstance()->GetWorld())
	{
		UGameplayStatics::SetGamePaused(World, false);
	}
}

void UMeridianMenuSubsystem::BeginRebind(FName Slot)
{
	PendingRebindSlot = Slot;
	StatusText = FText::Format(NSLOCTEXT("Meridian", "RebindPrompt", "Press a key for {0}. Escape cancels."), MeridianControls::SlotName(Slot));
}

bool UMeridianMenuSubsystem::HandleRebindKey(const FKey& Key)
{
	if (PendingRebindSlot.IsNone())
	{
		return false;
	}
	const FName Slot = PendingRebindSlot;
	PendingRebindSlot = NAME_None;
	if (Key == EKeys::Escape || Key == EKeys::Gamepad_Special_Right)
	{
		StatusText = NSLOCTEXT("Meridian", "RebindCancelled", "Nothing changed.");
		return true;
	}
	FText Message;
	GetGameInstance()->GetSubsystem<UMeridianFrontEndSubsystem>()->RebindKey(Slot, Key, Message);
	StatusText = Message;
	return true;
}

void UMeridianMenuSubsystem::ShowEpilogue(const TArray<FText>& Lines)
{
	EpilogueLines = Lines;
	if (UWorld* World = GetGameInstance()->GetWorld())
	{
		UGameplayStatics::SetGamePaused(World, true);
	}
	SetScreen(EMeridianMenuScreen::Epilogue);
}

void UMeridianMenuSubsystem::ShowCredits()
{
	SetScreen(EMeridianMenuScreen::Credits);
}

void UMeridianMenuSubsystem::ShowSaveSlots(bool bForNewGame)
{
	bSlotsForNewGame = bForNewGame;
	StatusText = FText::GetEmpty();
	SetScreen(EMeridianMenuScreen::SaveSlots);
}

void UMeridianMenuSubsystem::ChooseSlot(int32 Index)
{
	UMeridianFrontEndSubsystem* FrontEnd = GetGameInstance()->GetSubsystem<UMeridianFrontEndSubsystem>();
	if (bSlotsForNewGame)
	{
		if (FrontEnd->SelectSlot(Index).IsOk())
		{
			ChooseNewGame(false); // a slot that holds a save asks first
		}
		return;
	}
	const FMeridianResult Result = FrontEnd->LoadGame(Index);
	if (!Result.IsOk())
	{
		StatusText = FrontEnd->GetNotice().IsEmpty() ? NSLOCTEXT("Meridian", "LoadFailed", "That save could not be loaded.") : FrontEnd->GetNotice();
		FrontEnd->ClearNotice(); // shown here, on the picker; the main menu should not repeat it
		SetScreen(EMeridianMenuScreen::SaveSlots); // rebuild with the current state of the slots
	}
}

void UMeridianMenuSubsystem::ChooseDeleteSlot(int32 Index, bool bConfirmed)
{
	if (!bConfirmed)
	{
		PendingDeleteSlot = Index;
		SetScreen(EMeridianMenuScreen::ConfirmDeleteSave);
		return;
	}
	const FMeridianResult Result = GetGameInstance()->GetSubsystem<UMeridianFrontEndSubsystem>()->DeleteSlot(Index, true);
	StatusText = Result.IsOk()
		? FText::Format(NSLOCTEXT("Meridian", "SaveDeleted", "The save in slot {0} was deleted."), FText::AsNumber(Index + 1))
		: NSLOCTEXT("Meridian", "DeleteFailed", "The save could not be deleted.");
	PendingDeleteSlot = INDEX_NONE;
	SetScreen(EMeridianMenuScreen::SaveSlots);
}

void UMeridianMenuSubsystem::GoBack()
{
	switch (Screen)
	{
	case EMeridianMenuScreen::Settings:
	{
		UMeridianFrontEndSubsystem* FrontEnd = GetGameInstance()->GetSubsystem<UMeridianFrontEndSubsystem>();
		FrontEnd->ApplySettings(FrontEnd->GetSettings(), /*bSave*/ true); // applied live already; persist now
		SetScreen(SettingsReturnScreen);
		break;
	}
	case EMeridianMenuScreen::ConfirmNewGame:
		SetScreen(ConfirmNewGameReturnScreen);
		break;
	case EMeridianMenuScreen::SaveSlots:
		StatusText = FText::GetEmpty();
		SetScreen(EMeridianMenuScreen::Main);
		break;
	case EMeridianMenuScreen::Credits:
		SetScreen(EMeridianMenuScreen::Main);
		break;
	case EMeridianMenuScreen::FieldBook:
		CloseMenus();
		break;
	case EMeridianMenuScreen::ConfirmDeleteSave:
		PendingDeleteSlot = INDEX_NONE;
		SetScreen(EMeridianMenuScreen::SaveSlots);
		break;
	case EMeridianMenuScreen::ConfirmReturnToMenu:
		SetScreen(EMeridianMenuScreen::Pause);
		break;
	case EMeridianMenuScreen::Pause:
	case EMeridianMenuScreen::Epilogue:
		CloseMenus();
		break;
	case EMeridianMenuScreen::Main:
	case EMeridianMenuScreen::None:
		break;
	}
}

void UMeridianMenuSubsystem::ShowFieldBook(EMeridianFieldBookTab Tab)
{
	// During play only: not over the main menu, the epilogue or another menu, and only with a game running.
	if ((Screen != EMeridianMenuScreen::None && Screen != EMeridianMenuScreen::FieldBook) || !MeridianProfile::GetActive(this))
	{
		return;
	}
	if (Screen != EMeridianMenuScreen::FieldBook)
	{
		StatusText = FText::GetEmpty();
		if (UWorld* World = GetGameInstance()->GetWorld())
		{
			UGameplayStatics::SetGamePaused(World, true);
		}
	}
	FieldBookTab = Tab;
	if (Tab == EMeridianFieldBookTab::Journal)
	{
		GetGameInstance()->GetSubsystem<UMeridianFieldBookSubsystem>()->NoteJournalOpened(); // before drawing, so the page shows it done
	}
	SetScreen(EMeridianMenuScreen::FieldBook);
}

void UMeridianMenuSubsystem::ToggleFieldBook()
{
	if (Screen == EMeridianMenuScreen::FieldBook)
	{
		CloseMenus();
	}
	else if (Screen == EMeridianMenuScreen::None)
	{
		ShowFieldBook(FieldBookTab);
	}
}

void UMeridianMenuSubsystem::SetFieldBookTab(EMeridianFieldBookTab Tab)
{
	if (Screen == EMeridianMenuScreen::FieldBook)
	{
		StatusText = FText::GetEmpty();
		ShowFieldBook(Tab);
	}
}

void UMeridianMenuSubsystem::CycleFieldBookTab(int32 Direction)
{
	const int32 Count = static_cast<int32>(EMeridianFieldBookTab::Console) + 1;
	SetFieldBookTab(static_cast<EMeridianFieldBookTab>(((static_cast<int32>(FieldBookTab) + Direction) % Count + Count) % Count));
}

bool UMeridianMenuSubsystem::HandleFieldBookKey(const FKey& Key)
{
	if (Screen != EMeridianMenuScreen::FieldBook)
	{
		return false;
	}
	// Typing in the search box: letters and Tab are text there, not book keys.
	if (FSlateApplication::IsInitialized() && !Key.IsGamepadKey())
	{
		const TSharedPtr<SWidget> Focused = FSlateApplication::Get().GetKeyboardFocusedWidget();
		if (Focused.IsValid() && Focused->GetType() == FName(TEXT("SEditableText")))
		{
			return false;
		}
	}
	UMeridianFrontEndSubsystem* FrontEnd = GetGameInstance()->GetSubsystem<UMeridianFrontEndSubsystem>();
	if (Key == EKeys::Gamepad_Special_Left || Key == MeridianControls::KeyFor(FrontEnd->GetSettings().Controls, TEXT("FieldBook")))
	{
		CloseMenus();
		return true;
	}
	if (Key == EKeys::Gamepad_LeftShoulder || Key == EKeys::Gamepad_RightShoulder)
	{
		CycleFieldBookTab(Key == EKeys::Gamepad_LeftShoulder ? -1 : 1);
		return true;
	}
	const FKey PageKeys[] = { EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four, EKeys::Five };
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(PageKeys); ++Index)
	{
		if (Key == PageKeys[Index])
		{
			SetFieldBookTab(static_cast<EMeridianFieldBookTab>(Index));
			return true;
		}
	}
	return false;
}

void UMeridianMenuSubsystem::FieldBookTrack(FName QuestId)
{
	UMeridianFieldBookSubsystem* Book = GetGameInstance()->GetSubsystem<UMeridianFieldBookSubsystem>();
	const UMeridianQuestDefinition* Quest = GetGameInstance()->GetSubsystem<UMeridianQuestSubsystem>()->FindQuestDefinition(QuestId);
	const FMeridianResult Result = Book->TrackQuest(QuestId);
	StatusText = Result.IsOk()
		? FText::Format(NSLOCTEXT("Meridian", "NowTracking", "Now tracking: {0}"), Quest ? Quest->Title : FText::FromString(MeridianFieldBook::ReadableId(QuestId.ToString())))
		: NSLOCTEXT("Meridian", "TrackFailed", "Only an active quest can be tracked.");
	if (Screen == EMeridianMenuScreen::FieldBook)
	{
		SetScreen(EMeridianMenuScreen::FieldBook);
	}
}

void UMeridianMenuSubsystem::FieldBookMoveItem(FName ItemId, bool bStore)
{
	UMeridianFieldBookSubsystem* Book = GetGameInstance()->GetSubsystem<UMeridianFieldBookSubsystem>();
	const FMeridianResult Result = bStore ? Book->StoreItem(ItemId) : Book->TakeItem(ItemId);
	if (Result.IsOk())
	{
		StatusText = bStore ? NSLOCTEXT("Meridian", "ItemStored", "Stored in the Meridian.") : NSLOCTEXT("Meridian", "ItemTaken", "Taken from storage.");
	}
	else if (Result.Reason == EMeridianReason::InteractionRejected)
	{
		StatusText = NSLOCTEXT("Meridian", "StorageOnlyHub", "Items are stored and taken in the Meridian.");
	}
	else if (Result.Reason == EMeridianReason::StackLimitReached)
	{
		StatusText = NSLOCTEXT("Meridian", "CarryFull", "You cannot carry more of that.");
	}
	else
	{
		StatusText = NSLOCTEXT("Meridian", "MoveFailed", "That could not be moved.");
	}
	if (Screen == EMeridianMenuScreen::FieldBook)
	{
		SetScreen(EMeridianMenuScreen::FieldBook);
	}
}

void UMeridianMenuSubsystem::FieldBookSetPower(EMeridianPowerPreset Preset)
{
	const FMeridianResult Result = GetGameInstance()->GetSubsystem<UMeridianFieldBookSubsystem>()->ChoosePowerPreset(Preset);
	StatusText = Result.IsOk() ? MeridianTrain::Describe(Preset) : NSLOCTEXT("Meridian", "PowerOnlyAboard", "The power plan is set aboard the train.");
	if (Screen == EMeridianMenuScreen::FieldBook)
	{
		SetScreen(EMeridianMenuScreen::FieldBook);
	}
}

void UMeridianMenuSubsystem::CycleInventoryCategory()
{
	const int32 Last = static_cast<int32>(EMeridianItemCategory::WorldEquipment);
	if (!InventoryFilter.Category.IsSet())
	{
		InventoryFilter.Category = static_cast<EMeridianItemCategory>(0);
	}
	else if (static_cast<int32>(InventoryFilter.Category.GetValue()) >= Last)
	{
		InventoryFilter.Category.Reset();
	}
	else
	{
		InventoryFilter.Category = static_cast<EMeridianItemCategory>(static_cast<int32>(InventoryFilter.Category.GetValue()) + 1);
	}
	if (Screen == EMeridianMenuScreen::FieldBook)
	{
		SetScreen(EMeridianMenuScreen::FieldBook);
	}
}

void UMeridianMenuSubsystem::SetInventorySearch(const FString& Text)
{
	InventoryFilter.Search = Text;
}

void UMeridianMenuSubsystem::ChooseContinue()
{
	UMeridianFrontEndSubsystem* FrontEnd = GetGameInstance()->GetSubsystem<UMeridianFrontEndSubsystem>();
	const FMeridianResult Result = FrontEnd->ContinueGame();
	if (!Result.IsOk())
	{
		StatusText = FrontEnd->GetNotice().IsEmpty() ? NSLOCTEXT("Meridian", "ContinueFailed", "The saved game could not be continued.") : FrontEnd->GetNotice();
		SetScreen(EMeridianMenuScreen::Main); // rebuild: Continue may now be unavailable
	}
}

void UMeridianMenuSubsystem::ChooseNewGame(bool bConfirmed)
{
	UMeridianFrontEndSubsystem* FrontEnd = GetGameInstance()->GetSubsystem<UMeridianFrontEndSubsystem>();
	const FMeridianResult Result = FrontEnd->StartNewGame(bConfirmed);
	if (Result.Reason == EMeridianReason::ConfirmationRequired)
	{
		if (Screen != EMeridianMenuScreen::ConfirmNewGame)
		{
			ConfirmNewGameReturnScreen = Screen == EMeridianMenuScreen::SaveSlots ? EMeridianMenuScreen::SaveSlots : EMeridianMenuScreen::Main;
		}
		SetScreen(EMeridianMenuScreen::ConfirmNewGame);
	}
	else if (!Result.IsOk())
	{
		StatusText = NSLOCTEXT("Meridian", "NewGameFailed", "A new game could not be started.");
		SetScreen(EMeridianMenuScreen::Main);
	}
}

void UMeridianMenuSubsystem::ChooseReturnToMenu(bool bConfirmed)
{
	if (!bConfirmed)
	{
		SetScreen(EMeridianMenuScreen::ConfirmReturnToMenu);
		return;
	}
	if (!GetGameInstance()->GetSubsystem<UMeridianFrontEndSubsystem>()->ReturnToMainMenu().IsOk())
	{
		StatusText = NSLOCTEXT("Meridian", "ReturnFailed", "Could not return to the main menu.");
		SetScreen(EMeridianMenuScreen::Pause);
	}
}

void UMeridianMenuSubsystem::ChooseQuit()
{
	GetGameInstance()->GetSubsystem<UMeridianFrontEndSubsystem>()->QuitGame();
}

void UMeridianMenuSubsystem::RemoveWidget()
{
	if (Widget.IsValid() && WidgetViewport.IsValid())
	{
		WidgetViewport->RemoveViewportWidgetContent(Widget.ToSharedRef());
	}
	Widget.Reset();
	WidgetViewport.Reset();
}

void UMeridianMenuSubsystem::SetScreen(EMeridianMenuScreen NewScreen)
{
	RemoveWidget();
	Screen = NewScreen;
	UWorld* World = GetGameInstance()->GetWorld();
	APlayerController* Player = World ? World->GetFirstPlayerController() : nullptr;
	UE_LOG(LogMeridian, Log, TEXT("Menu: %s"), *StaticEnum<EMeridianMenuScreen>()->GetNameStringByValue(static_cast<int64>(Screen)));

	if (Screen == EMeridianMenuScreen::None)
	{
		if (Player)
		{
			Player->SetInputMode(FInputModeGameOnly());
			Player->SetShowMouseCursor(false);
		}
		return;
	}

	UGameViewportClient* Viewport = World ? World->GetGameViewport() : nullptr;
	if (!Viewport || !FSlateApplication::IsInitialized())
	{
		return; // headless without a viewport: the screen state is still tracked
	}

	const FMenuWeak WeakMenu(this);
	const FFrontEndWeak WeakFrontEnd(GetGameInstance()->GetSubsystem<UMeridianFrontEndSubsystem>());
	TSharedPtr<SWidget> Focus;
	TSharedPtr<SWidget> Content;
	switch (Screen)
	{
	case EMeridianMenuScreen::Main:
		Content = MakeMainMenu(WeakMenu, WeakFrontEnd, Focus);
		break;
	case EMeridianMenuScreen::ConfirmNewGame:
		Content = MakeConfirm(WeakFrontEnd, FText::Format(NSLOCTEXT("Meridian", "ConfirmNewGameSlotText", "Start a new game in slot {0}? This replaces the saved game in that slot."),
				FText::AsNumber(WeakFrontEnd->GetSelectedSlot() + 1)),
			NSLOCTEXT("Meridian", "ConfirmNewGameButton", "Replace and start"),
			[WeakMenu]() { if (WeakMenu.IsValid()) { WeakMenu->ChooseNewGame(true); } },
			[WeakMenu]() { if (WeakMenu.IsValid()) { WeakMenu->GoBack(); } }, Focus);
		break;
	case EMeridianMenuScreen::Pause:
		Content = MakePauseMenu(WeakMenu, WeakFrontEnd, Focus);
		break;
	case EMeridianMenuScreen::ConfirmReturnToMenu:
		Content = MakeConfirm(WeakFrontEnd, NSLOCTEXT("Meridian", "ConfirmReturnText", "Return to the main menu? Your progress is saved first; you will continue from your last arrival point."),
			NSLOCTEXT("Meridian", "ConfirmReturnButton", "Save and return"),
			[WeakMenu]() { if (WeakMenu.IsValid()) { WeakMenu->ChooseReturnToMenu(true); } },
			[WeakMenu]() { if (WeakMenu.IsValid()) { WeakMenu->GoBack(); } }, Focus);
		break;
	case EMeridianMenuScreen::Settings:
		Content = MakeSettings(WeakMenu, WeakFrontEnd, Focus);
		break;
	case EMeridianMenuScreen::Epilogue:
		Content = MakeEpilogue(WeakMenu, WeakFrontEnd, EpilogueLines, Focus);
		break;
	case EMeridianMenuScreen::SaveSlots:
		Content = MakeSaveSlots(WeakMenu, WeakFrontEnd, bSlotsForNewGame, Focus);
		break;
	case EMeridianMenuScreen::Credits:
		Content = MakeCredits(WeakMenu, WeakFrontEnd, Focus);
		break;
	case EMeridianMenuScreen::FieldBook:
		Content = MakeFieldBook(WeakMenu, WeakFrontEnd, Focus);
		break;
	case EMeridianMenuScreen::ConfirmDeleteSave:
	{
		const int32 Index = PendingDeleteSlot;
		Content = MakeConfirm(WeakFrontEnd, FText::Format(NSLOCTEXT("Meridian", "ConfirmDeleteText", "Delete this save? It cannot be undone.\n{0}"),
				WeakFrontEnd->GetSlotInfo(Index).Summary),
			NSLOCTEXT("Meridian", "ConfirmDeleteButton", "Delete"),
			[WeakMenu, Index]() { if (WeakMenu.IsValid()) { WeakMenu->ChooseDeleteSlot(Index, true); } },
			[WeakMenu]() { if (WeakMenu.IsValid()) { WeakMenu->GoBack(); } }, Focus);
		break;
	}
	case EMeridianMenuScreen::None:
		break;
	}

	Widget = SNew(SMeridianMenuRoot)
		.OnBack_Lambda([WeakMenu]() { if (WeakMenu.IsValid()) { WeakMenu->GoBack(); } })
		.OnKeyCapture_Lambda([WeakMenu](const FKey& Key) { return WeakMenu.IsValid() && (WeakMenu->HandleRebindKey(Key) || WeakMenu->HandleFieldBookKey(Key)); })
		[Content.ToSharedRef()];
	Viewport->AddViewportWidgetContent(Widget.ToSharedRef(), 100);
	WidgetViewport = Viewport;
	if (Player)
	{
		FInputModeUIOnly Mode;
		Mode.SetWidgetToFocus(Focus.IsValid() ? Focus : Widget);
		Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
		Player->SetInputMode(Mode);
		Player->SetShowMouseCursor(true);
	}
}
