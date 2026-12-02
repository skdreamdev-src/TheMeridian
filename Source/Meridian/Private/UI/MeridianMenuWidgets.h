#pragma once

#include "CoreMinimal.h"
#include "Game/MeridianFrontEndSubsystem.h"
#include "Save/MeridianSaveTypes.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

class UMeridianMenuSubsystem;

/**
 * The shared look of the Slate menus (graybox stage; art direction later): fonts that follow the text-size setting,
 * buttons, centred panels. Used by the menus (MeridianMenuSubsystem.cpp) and the Field Book (MeridianFieldBookWidgets.cpp).
 */
namespace MeridianMenuWidgets
{
	using FMenuWeak = TWeakObjectPtr<UMeridianMenuSubsystem>;
	using FFrontEndWeak = TWeakObjectPtr<UMeridianFrontEndSubsystem>;

	inline const FLinearColor MenuText(0.92f, 0.93f, 0.95f);
	inline const FLinearColor MenuDim(0.62f, 0.66f, 0.72f);
	inline const FLinearColor MenuAccent(0.98f, 0.82f, 0.42f);

	/** Font scaled live by the player's text-size setting. */
	inline TAttribute<FSlateFontInfo> MenuFont(const FFrontEndWeak& FrontEnd, float Size, bool bBold = false)
	{
		return TAttribute<FSlateFontInfo>::CreateLambda([FrontEnd, Size, bBold]()
		{
			const float Scale = FrontEnd.IsValid() ? FMath::Clamp(FrontEnd->GetSettings().Accessibility.TextScale, 0.75f, 2.0f) : 1.0f;
			return FCoreStyle::GetDefaultFontStyle(bBold ? TEXT("Bold") : TEXT("Regular"), FMath::RoundToFloat(Size * Scale));
		});
	}

	inline TSharedRef<STextBlock> Label(const FFrontEndWeak& FrontEnd, const TAttribute<FText>& Text, float Size, const FLinearColor& Color = MenuText, bool bBold = false)
	{
		return SNew(STextBlock).Text(Text).Font(MenuFont(FrontEnd, Size, bBold)).ColorAndOpacity(Color).AutoWrapText(true);
	}

	inline TSharedRef<SButton> MenuButton(const FFrontEndWeak& FrontEnd, const TAttribute<FText>& Text, TFunction<void()> OnClick, bool bEnabled = true, float Size = 22.0f)
	{
		return SNew(SButton)
			.IsEnabled(bEnabled)
			.HAlign(HAlign_Center)
			.VAlign(VAlign_Center)
			.ContentPadding(FMargin(24.0f, 10.0f))
			.OnClicked_Lambda([OnClick]() { OnClick(); return FReply::Handled(); })
			[
				SNew(STextBlock).Text(Text).Font(MenuFont(FrontEnd, Size)).Justification(ETextJustify::Center)
			];
	}

	/** A vertical stack of fixed-width rows, centred on a dimmed full-screen backdrop. */
	inline TSharedRef<SWidget> Panel(TSharedRef<SVerticalBox> Rows, float BackdropOpacity, float Width = 560.0f)
	{
		return SNew(SBorder)
			.BorderImage(FCoreStyle::Get().GetBrush(TEXT("WhiteBrush")))
			.BorderBackgroundColor(FLinearColor(0.015f, 0.02f, 0.03f, BackdropOpacity))
			.HAlign(HAlign_Center)
			.VAlign(VAlign_Center)
			[
				SNew(SBox).WidthOverride(Width)[Rows]
			];
	}

	inline void AddRow(TSharedRef<SVerticalBox> Rows, TSharedRef<SWidget> Widget, float Gap = 8.0f)
	{
		Rows->AddSlot().AutoHeight().Padding(0.0f, Gap * 0.5f)[Widget];
	}

	/** The Field Book screen: tabs, the current tab's page, the last action's result (MeridianFieldBookWidgets.cpp). */
	TSharedRef<SWidget> MakeFieldBook(const FMenuWeak& Menu, const FFrontEndWeak& FrontEnd, TSharedPtr<SWidget>& OutFocus);
}
