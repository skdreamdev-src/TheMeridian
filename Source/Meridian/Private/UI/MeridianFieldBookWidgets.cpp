#include "UI/MeridianMenuWidgets.h"
#include "Engine/GameInstance.h"
#include "Game/MeridianControls.h"
#include "Game/MeridianFeedbackSubsystem.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "Rendering/DrawElements.h"
#include "Rendering/SlateRenderer.h"
#include "UI/MeridianFieldBook.h"
#include "UI/MeridianMenuSubsystem.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SSpacer.h"
#include "Widgets/SLeafWidget.h"

namespace
{
	using namespace MeridianMenuWidgets;

	const FLinearColor ObjectiveColour(1.0f, 0.72f, 0.25f);
	const FLinearColor GateColour(0.45f, 0.85f, 1.0f);
	const FLinearColor ArrivalColour(0.5f, 0.9f, 0.6f);
	const FLinearColor LandmarkColour(0.72f, 0.74f, 0.78f);

	float TextScaleOf(const FFrontEndWeak& FrontEnd)
	{
		return FrontEnd.IsValid() ? FMath::Clamp(FrontEnd->GetSettings().Accessibility.TextScale, 0.75f, 2.0f) : 1.0f;
	}

	/** A top-down sketch of the current map: north is up, east is right; markers keep their labels (no colour-only meaning). */
	class SMeridianFieldMap : public SLeafWidget
	{
	public:
		SLATE_BEGIN_ARGS(SMeridianFieldMap) {}
		SLATE_END_ARGS()

		void Construct(const FArguments&, const FMeridianMapView& InView, float InTextScale)
		{
			View = InView;
			TextScale = InTextScale;
		}

		virtual FVector2D ComputeDesiredSize(float) const override
		{
			return FVector2D(960.0f, 430.0f);
		}

		virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& Culling, FSlateWindowElementList& Out,
			int32 Layer, const FWidgetStyle& Style, bool bParentEnabled) const override
		{
			const FSlateBrush* White = FCoreStyle::Get().GetBrush(TEXT("WhiteBrush"));
			const FVector2D Size = Geometry.GetLocalSize();
			FSlateDrawElement::MakeBox(Out, Layer, Geometry.ToPaintGeometry(), White, ESlateDrawEffect::None, FLinearColor(0.04f, 0.06f, 0.08f, 0.95f));
			if (!View.Bounds.IsValid)
			{
				return Layer;
			}
			const FVector Min = View.Bounds.Min;
			const FVector Max = View.Bounds.Max;
			const double Across = FMath::Max(Max.Y - Min.Y, 1000.0); // west to east
			const double Up = FMath::Max(Max.X - Min.X, 1000.0);     // south to north
			const double Scale = FMath::Min((Size.X - 60.0) / Across, (Size.Y - 36.0) / Up);
			const FVector2D Centre((Min.Y + Max.Y) * 0.5, (Min.X + Max.X) * 0.5);
			auto ToLocal = [&](const FVector& Point)
			{
				return FVector2D((Point.Y - Centre.X) * Scale + Size.X * 0.5, -(Point.X - Centre.Y) * Scale + Size.Y * 0.5);
			};
			const FSlateFontInfo Font = FCoreStyle::GetDefaultFontStyle(TEXT("Regular"), FMath::RoundToInt(11.0f * TextScale));
			const FSlateFontInfo Bold = FCoreStyle::GetDefaultFontStyle(TEXT("Bold"), FMath::RoundToInt(12.0f * TextScale));

			// North and a 10 m scale bar.
			FSlateDrawElement::MakeText(Out, Layer + 1, Geometry.ToPaintGeometry(FVector2D(60.0f, 20.0f), FSlateLayoutTransform(FVector2D(Size.X - 46.0f, 8.0f))),
				FString(TEXT("N ^")), Bold, ESlateDrawEffect::None, MenuText);
			const float Bar = static_cast<float>(1000.0 * Scale);
			const TArray<FVector2D> BarLine = { FVector2D(16.0, Size.Y - 14.0), FVector2D(16.0 + Bar, Size.Y - 14.0) };
			FSlateDrawElement::MakeLines(Out, Layer + 1, Geometry.ToPaintGeometry(), BarLine, ESlateDrawEffect::None, MenuDim, true, 2.0f);
			FSlateDrawElement::MakeText(Out, Layer + 1, Geometry.ToPaintGeometry(FVector2D(80.0f, 18.0f), FSlateLayoutTransform(FVector2D(20.0f + Bar, Size.Y - 24.0f))),
				FString(TEXT("10 m")), Font, ESlateDrawEffect::None, MenuDim);

			// The player: an arrow along the view's heading (yaw 0 looks north, 90 east). Its place is taken first.
			const FVector2D Player = ToLocal(View.PlayerLocation);
			TArray<FSlateRect> Taken = { FSlateRect(Player.X - 16.0f, Player.Y - 16.0f, Player.X + 16.0f, Player.Y + 16.0f) };
			const TSharedRef<FSlateFontMeasure> Measure = FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
			auto Overlaps = [&Taken](const FSlateRect& Rect)
			{
				return Taken.ContainsByPredicate([&Rect](const FSlateRect& Other) { return FSlateRect::DoRectanglesIntersect(Rect, Other); });
			};
			auto Rank = [](EMeridianMapMarkerKind Kind)
			{
				return Kind == EMeridianMapMarkerKind::Objective ? 0 : Kind == EMeridianMapMarkerKind::Gate ? 1 : Kind == EMeridianMapMarkerKind::Arrival ? 2 : 3;
			};
			TArray<const FMeridianMapMarker*> Order;
			for (const FMeridianMapMarker& Marker : View.Markers)
			{
				Order.Add(&Marker);
			}
			Order.StableSort([&Rank](const FMeridianMapMarker& A, const FMeridianMapMarker& B) { return Rank(A.Kind) < Rank(B.Kind); });
			auto MarkerStyle = [](EMeridianMapMarkerKind Kind, float& Half, FLinearColor& Colour)
			{
				Half = 4.0f;
				Colour = LandmarkColour;
				switch (Kind)
				{
				case EMeridianMapMarkerKind::Objective: Half = 7.0f; Colour = ObjectiveColour; break;
				case EMeridianMapMarkerKind::Gate: Half = 6.0f; Colour = GateColour; break;
				case EMeridianMapMarkerKind::Arrival: Half = 5.0f; Colour = ArrivalColour; break;
				case EMeridianMapMarkerKind::Landmark: break;
				}
			};
			// Every marker first (found on the second rendered run: a dot drawn after a label could sit on its text).
			for (const FMeridianMapMarker* Marker : Order)
			{
				const FVector2D At = ToLocal(Marker->Location);
				float Half;
				FLinearColor Colour;
				MarkerStyle(Marker->Kind, Half, Colour);
				FSlateDrawElement::MakeBox(Out, Layer + 2, Geometry.ToPaintGeometry(FVector2D(Half * 2.0f, Half * 2.0f), FSlateLayoutTransform(At - FVector2D(Half, Half))),
					White, ESlateDrawEffect::None, Colour);
				Taken.Add(FSlateRect(At.X - Half, At.Y - Half, At.X + Half, At.Y + Half));
			}
			for (const FMeridianMapMarker* Marker : Order)
			{
				const FVector2D At = ToLocal(Marker->Location);
				float Half;
				FLinearColor Colour;
				MarkerStyle(Marker->Kind, Half, Colour);
				const bool bObjective = Marker->Kind == EMeridianMapMarkerKind::Objective;
				const FSlateFontInfo& LabelFont = bObjective ? Bold : Font;
				const FVector2D Text = Measure->Measure(Marker->Label, LabelFont);
				const FVector2D Places[] = { At + FVector2D(Half + 4.0f, -Text.Y * 0.5f), At - FVector2D(Half + 4.0f + Text.X, Text.Y * 0.5f),
					At + FVector2D(-Text.X * 0.5f, -Half - 2.0f - Text.Y), At + FVector2D(-Text.X * 0.5f, Half + 2.0f) };
				const FVector2D* Chosen = nullptr;
				for (const FVector2D& Place : Places)
				{
					const FSlateRect Rect(Place.X, Place.Y, Place.X + Text.X, Place.Y + Text.Y);
					if (Rect.Left >= 0.0f && Rect.Right <= Size.X && Rect.Top >= 0.0f && Rect.Bottom <= Size.Y && !Overlaps(Rect))
					{
						Chosen = &Place;
						break;
					}
				}
				if (!Chosen && bObjective)
				{
					Chosen = &Places[0]; // the tracked objective is always named (also listed under the map)
				}
				if (Chosen)
				{
					Taken.Add(FSlateRect(Chosen->X, Chosen->Y, Chosen->X + Text.X, Chosen->Y + Text.Y));
					FSlateDrawElement::MakeText(Out, Layer + 3, Geometry.ToPaintGeometry(Text, FSlateLayoutTransform(*Chosen)), Marker->Label, LabelFont,
						ESlateDrawEffect::None, Colour);
				}
			}

			const float Yaw = FMath::DegreesToRadians(View.PlayerYaw);
			const FVector2D Forward(FMath::Sin(Yaw), -FMath::Cos(Yaw));
			const FVector2D Side(-Forward.Y, Forward.X);
			const TArray<FVector2D> Arrow = { Player + Forward * 15.0, Player - Forward * 8.0 + Side * 9.0, Player - Forward * 3.0,
				Player - Forward * 8.0 - Side * 9.0, Player + Forward * 15.0 };
			FSlateDrawElement::MakeLines(Out, Layer + 4, Geometry.ToPaintGeometry(), Arrow, ESlateDrawEffect::None, FLinearColor::White, true, 3.0f);
			return Layer + 4;
		}

	private:
		FMeridianMapView View;
		float TextScale = 1.0f;
	};

	TSharedRef<SButton> TabButton(const FFrontEndWeak& FrontEnd, EMeridianFieldBookTab Tab, bool bCurrent, TFunction<void()> OnClick)
	{
		return SNew(SButton)
			.HAlign(HAlign_Center)
			.VAlign(VAlign_Center)
			.ContentPadding(FMargin(2.0f, 8.0f))
			.OnClicked_Lambda([OnClick]() { OnClick(); return FReply::Handled(); })
			[
				SNew(STextBlock)
					.Text(bCurrent ? FText::Format(NSLOCTEXT("Meridian", "CurrentTab", "[ {0} ]"), MeridianFieldBook::TabName(Tab)) : MeridianFieldBook::TabName(Tab))
					.Font(MenuFont(FrontEnd, 17.0f, bCurrent))
					.ColorAndOpacity(bCurrent ? MenuAccent : MenuText)
					.Justification(ETextJustify::Center)
			];
	}

	/** The pieces every page uses. */
	struct FPage
	{
		TSharedRef<SVerticalBox> List;
		FFrontEndWeak FrontEnd;

		void Section(const FText& Title) const
		{
			AddRow(List, Label(FrontEnd, Title, 22.0f, MenuAccent, true), 16.0f);
		}

		void Line(const FText& Text, float Size = 16.0f, const FLinearColor& Colour = MenuText, bool bBold = false, float Indent = 0.0f) const
		{
			AddRow(List, SNew(SBox).Padding(FMargin(Indent, 0.0f, 0.0f, 0.0f))[Label(FrontEnd, Text, Size, Colour, bBold)], 2.0f);
		}

		void Entry(const FMeridianJournalLine& Entry) const
		{
			Line(Entry.Title, 17.0f, MenuText, true);
			if (!Entry.Detail.IsEmpty())
			{
				Line(Entry.Detail, 15.0f, MenuDim, false, 16.0f);
			}
		}

		void Note(const FText& Text) const
		{
			Line(Text, 15.0f, MenuDim);
		}
	};

	FText ObjectiveMark(EMeridianObjectiveState State)
	{
		switch (State)
		{
		case EMeridianObjectiveState::Completed: return NSLOCTEXT("Meridian", "MarkDone", "[x]");
		case EMeridianObjectiveState::Skipped: return NSLOCTEXT("Meridian", "MarkSkipped", "[-]");
		case EMeridianObjectiveState::Failed: return NSLOCTEXT("Meridian", "MarkFailed", "[!]");
		default: return NSLOCTEXT("Meridian", "MarkOpen", "[ ]");
		}
	}

	void FillJournal(const FPage& Page, const FMenuWeak& Menu, UMeridianFieldBookSubsystem& Book)
	{
		const FMeridianJournalView View = Book.GetJournal();
		Page.Section(FText::Format(NSLOCTEXT("Meridian", "ActiveQuests", "Active ({0})"), View.Active.Num()));
		if (View.Active.Num() == 0)
		{
			Page.Note(NSLOCTEXT("Meridian", "NoActive", "No quest is active. The Hub console lists the leads."));
		}
		for (const FMeridianJournalQuest& Quest : View.Active)
		{
			const FName QuestId = Quest.QuestId;
			AddRow(Page.List, SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
				[
					Label(Page.FrontEnd, Quest.bTracked ? FText::Format(NSLOCTEXT("Meridian", "TrackedTitle", "{0}  (tracked)"), Quest.Title) : Quest.Title,
						20.0f, Quest.bTracked ? MenuAccent : MenuText, true)
				]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
				[
					MenuButton(Page.FrontEnd, Quest.bTracked ? NSLOCTEXT("Meridian", "Tracked", "Tracked") : NSLOCTEXT("Meridian", "Track", "Track"),
						[Menu, QuestId]() { if (Menu.IsValid()) { Menu->FieldBookTrack(QuestId); } }, !Quest.bTracked, 15.0f)
				], 12.0f);
			Page.Line(FText::Format(NSLOCTEXT("Meridian", "QuestWhere", "{0}. {1}"), Quest.WorldName,
				MeridianFieldBook::QuestCategoryName(Quest.Category)), 14.0f, MenuDim);
			if (!Quest.Summary.IsEmpty())
			{
				Page.Line(Quest.Summary, 16.0f);
			}
			for (const FMeridianJournalObjective& Objective : Quest.Objectives)
			{
				const bool bDone = Objective.State == EMeridianObjectiveState::Completed;
				Page.Line(FText::Format(Objective.bOptional ? NSLOCTEXT("Meridian", "OptionalObjective", "{0} {1} (optional)") : NSLOCTEXT("Meridian", "Objective", "{0} {1}"),
					ObjectiveMark(Objective.State), Objective.Text), 16.0f, bDone ? MenuDim : MenuText, false, 18.0f);
			}
		}

		Page.Section(FText::Format(NSLOCTEXT("Meridian", "EvidenceHeading", "Evidence ({0})"), View.Evidence.Num()));
		if (View.Evidence.Num() == 0)
		{
			Page.Note(NSLOCTEXT("Meridian", "NoEvidence", "No evidence yet. Clues you find are kept here."));
		}
		for (const FMeridianJournalLine& Entry : View.Evidence)
		{
			Page.Entry(Entry);
		}
		if (View.Decisions.Num() > 0)
		{
			Page.Section(NSLOCTEXT("Meridian", "DecisionsHeading", "Decisions"));
			for (const FMeridianJournalLine& Entry : View.Decisions)
			{
				Page.Entry(Entry);
			}
		}
		if (View.Dossiers.Num() > 0)
		{
			Page.Section(NSLOCTEXT("Meridian", "DossiersHeading", "Species dossiers"));
			for (const FMeridianJournalLine& Entry : View.Dossiers)
			{
				Page.Line(Entry.Detail, 16.0f);
			}
		}
		if (View.People.Num() > 0)
		{
			Page.Section(NSLOCTEXT("Meridian", "PeopleHeading", "People"));
			for (const FMeridianJournalLine& Entry : View.People)
			{
				Page.Line(FText::Format(NSLOCTEXT("Meridian", "PersonLine", "{0}: {1}"), Entry.Title, Entry.Detail), 16.0f);
			}
		}
		Page.Section(FText::Format(NSLOCTEXT("Meridian", "CompletedHeading", "Completed ({0})"), View.Completed.Num()));
		for (const FMeridianJournalQuest& Quest : View.Completed)
		{
			Page.Line(FText::Format(NSLOCTEXT("Meridian", "CompletedLine", "{0}  ({1})"), Quest.Title, Quest.WorldName), 15.0f, MenuDim);
		}
		if (View.Failed.Num() > 0)
		{
			Page.Section(NSLOCTEXT("Meridian", "FailedHeading", "Failed (can be retried)"));
			for (const FMeridianJournalQuest& Quest : View.Failed)
			{
				Page.Line(FText::Format(NSLOCTEXT("Meridian", "CompletedLine", "{0}  ({1})"), Quest.Title, Quest.WorldName), 15.0f, MenuDim);
			}
		}
	}

	void FillItems(const FPage& Page, const FMenuWeak& Menu, UMeridianFieldBookSubsystem& Book)
	{
		const FMeridianInventoryView View = Book.GetInventory(Menu->GetInventoryFilter());
		auto ItemRow = [&Page, &Menu, &View](const FMeridianInventoryRow& Row)
		{
			const FName ItemId = Row.ItemId;
			const bool bStore = !Row.bStored;
			TSharedRef<SVerticalBox> Text = SNew(SVerticalBox);
			AddRow(Text, Label(Page.FrontEnd, Row.MaxStack > 1 ? FText::Format(NSLOCTEXT("Meridian", "ItemCount", "{0}  x{1}"), Row.Name, Row.Quantity) : Row.Name,
				18.0f, MenuText, true), 0.0f);
			AddRow(Text, Label(Page.FrontEnd, Row.CategoryName, 14.0f, MenuDim), 0.0f);
			if (!Row.Description.IsEmpty())
			{
				AddRow(Text, Label(Page.FrontEnd, Row.Description, 15.0f), 2.0f);
			}
			AddRow(Page.List, SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(1.0f)[Text]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(12.0f, 0.0f, 0.0f, 0.0f)
				[
					MenuButton(Page.FrontEnd, bStore ? NSLOCTEXT("Meridian", "StoreItem", "Store") : NSLOCTEXT("Meridian", "TakeItem", "Take"),
						[Menu, ItemId, bStore]() { if (Menu.IsValid()) { Menu->FieldBookMoveItem(ItemId, bStore); } }, View.bAtStorage, 15.0f)
				], 10.0f);
		};
		const int32 Shown = View.Carried.Num() + View.Stored.Num();
		Page.Note(FText::Format(NSLOCTEXT("Meridian", "ItemsShown", "Showing {0} of {1}."), Shown, View.UnfilteredCount));
		Page.Section(FText::Format(NSLOCTEXT("Meridian", "CarriedHeading", "Carried ({0})"), View.Carried.Num()));
		if (View.Carried.Num() == 0)
		{
			Page.Note(NSLOCTEXT("Meridian", "NothingCarried", "Nothing here."));
		}
		for (const FMeridianInventoryRow& Row : View.Carried)
		{
			ItemRow(Row);
		}
		Page.Section(FText::Format(NSLOCTEXT("Meridian", "StoredHeading", "Kept in the Meridian ({0})"), View.Stored.Num()));
		if (!View.bAtStorage)
		{
			Page.Note(NSLOCTEXT("Meridian", "StorageAway", "Items are stored and taken in the Meridian. Nothing is ever lost at a gate."));
		}
		for (const FMeridianInventoryRow& Row : View.Stored)
		{
			ItemRow(Row);
		}
	}

	void FillInventory(const FPage& Page, const FMenuWeak& Menu, UMeridianFieldBookSubsystem& Book)
	{
		const FMeridianInventoryFilter& Filter = Menu->GetInventoryFilter();
		const FText Category = Filter.Category.IsSet()
			? MeridianFieldBook::CategoryName(Filter.Category.GetValue())
			: NSLOCTEXT("Meridian", "AllCategories", "All");
		TSharedRef<SVerticalBox> Items = SNew(SVerticalBox);
		const TWeakObjectPtr<UMeridianFieldBookSubsystem> WeakBook(&Book);
		const FFrontEndWeak FrontEnd = Page.FrontEnd;
		AddRow(Page.List, SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
			[
				MenuButton(FrontEnd, FText::Format(NSLOCTEXT("Meridian", "CategoryFilter", "Category: {0}"), Category),
					[Menu]() { if (Menu.IsValid()) { Menu->CycleInventoryCategory(); } }, true, 16.0f)
			]
			+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center).Padding(12.0f, 0.0f, 0.0f, 0.0f)
			[
				SNew(SEditableTextBox)
					.HintText(NSLOCTEXT("Meridian", "SearchItems", "Search items"))
					.Text(FText::FromString(Filter.Search))
					.Font(MenuFont(FrontEnd, 17.0f))
					.OnTextChanged_Lambda([Menu, WeakBook, Items, FrontEnd](const FText& Text)
					{
						if (!Menu.IsValid() || !WeakBook.IsValid())
						{
							return;
						}
						Menu->SetInventorySearch(Text.ToString());
						Items->ClearChildren(); // refill only the list, so the search box keeps the focus
						FillItems(FPage{ Items, FrontEnd }, Menu, *WeakBook);
					})
			], 6.0f);
		AddRow(Page.List, Items, 0.0f);
		FillItems(FPage{ Items, FrontEnd }, Menu, Book);
	}

	void FillMap(const FPage& Page, UMeridianFieldBookSubsystem& Book)
	{
		const FMeridianMapView View = Book.GetMap();
		Page.Line(FText::Format(NSLOCTEXT("Meridian", "MapHeading", "{0}. Landmarks found here: {1} of {2}."), View.WorldName, View.Discovered, View.Landmarks), 17.0f);
		AddRow(Page.List, SNew(SBox).HeightOverride(430.0f)[SNew(SMeridianFieldMap, View, TextScaleOf(Page.FrontEnd))], 6.0f);
		Page.Note(NSLOCTEXT("Meridian", "MapLegend", "North is up. Arrow: you. Large amber squares: the tracked quest's open objectives. Blue: gates. Green: arrival points. Grey: landmarks you have found (walk near a place to add it)."));
		Page.Section(NSLOCTEXT("Meridian", "DirectionsHeading", "Tracked objectives here"));
		if (View.Directions.Num() == 0)
		{
			Page.Note(NSLOCTEXT("Meridian", "NoDirections", "No open objective of the tracked quest is in this place. Check the Journal or the Hub console."));
		}
		for (const FText& Direction : View.Directions)
		{
			Page.Line(Direction, 17.0f, ObjectiveColour);
		}
	}

	void FillTrain(const FPage& Page, const FMenuWeak& Menu, UMeridianFieldBookSubsystem& Book)
	{
		const FMeridianTrainView View = Book.GetTrain();
		if (!View.bUnlocked)
		{
			Page.Note(NSLOCTEXT("Meridian", "NoTrain", "No train yet. The Last Train Home has a locomotive waiting in its yard."));
			return;
		}
		Page.Section(NSLOCTEXT("Meridian", "PowerHeading", "Power plan"));
		Page.Line(View.PresetText, 18.0f, MenuText, true);
		if (View.bCanCommand)
		{
			TSharedRef<SHorizontalBox> Presets = SNew(SHorizontalBox);
			for (int32 Index = 0; Index <= static_cast<int32>(EMeridianPowerPreset::Speed); ++Index)
			{
				const EMeridianPowerPreset Preset = static_cast<EMeridianPowerPreset>(Index);
				Presets->AddSlot().FillWidth(1.0f).Padding(2.0f, 0.0f)
				[
					MenuButton(Page.FrontEnd, MeridianFieldBook::PresetName(Preset),
						[Menu, Preset]() { if (Menu.IsValid()) { Menu->FieldBookSetPower(Preset); } }, Preset != View.Preset, 15.0f)
				];
			}
			AddRow(Page.List, Presets, 6.0f);
		}
		else
		{
			Page.Note(FText::Format(NSLOCTEXT("Meridian", "PowerAboard", "The power plan is set aboard: here, at the engine's power panel, or with Train Command [{0}]."),
				MeridianControls::PromptFor(Menu.Get(), TEXT("Ability"))));
		}
		Page.Section(FText::Format(NSLOCTEXT("Meridian", "CarriagesHeading", "Carriages ({0} of {1} coupled)"), View.CoupledCount, View.Carriages.Num()));
		for (const FMeridianJournalLine& Carriage : View.Carriages)
		{
			Page.Entry(Carriage);
		}
		Page.Section(NSLOCTEXT("Meridian", "PassengersHeading", "Passengers"));
		if (View.Passengers.Num() == 0)
		{
			Page.Note(NSLOCTEXT("Meridian", "NoPassengers", "No passengers yet."));
		}
		for (const FMeridianJournalLine& Passenger : View.Passengers)
		{
			Page.Line(FText::Format(NSLOCTEXT("Meridian", "PassengerLine", "{0}: {1}"), Passenger.Title, Passenger.Detail), 16.0f);
		}
		Page.Section(NSLOCTEXT("Meridian", "CrewHeading", "Crew"));
		Page.Line(FText::Format(NSLOCTEXT("Meridian", "CrewTrust", "Crew trust: {0} of 10"), View.CrewTrust), 16.0f);
		Page.Line(FText::Format(NSLOCTEXT("Meridian", "NextLine", "Next line: {0}"), View.Route), 16.0f);
	}

	void FillConsole(const FPage& Page, const FMenuWeak& Menu, UMeridianFieldBookSubsystem& Book)
	{
		const FMeridianConsoleView View = Book.GetConsole();
		Page.Section(NSLOCTEXT("Meridian", "RoutesHeading", "Routes"));
		for (const FMeridianConsoleRoute& Route : View.Routes)
		{
			const FText Name = Route.Chapter == 0 ? Route.Name
				: FText::Format(NSLOCTEXT("Meridian", "ChapterRoute", "Chapter {0}: {1}"), Route.Chapter, Route.Name);
			Page.Line(Name, 17.0f, Route.bHere ? MenuAccent : Route.bOpen ? MenuText : MenuDim, true);
			Page.Line(Route.Status, 15.0f, MenuDim, false, 16.0f);
		}
		Page.Section(NSLOCTEXT("Meridian", "LeadsHeading", "Leads"));
		if (View.Leads.Num() == 0)
		{
			Page.Note(NSLOCTEXT("Meridian", "NoLeads", "No new leads. Everything begun is in the Journal."));
		}
		for (const FMeridianJournalLine& Lead : View.Leads)
		{
			Page.Entry(Lead);
		}
		Page.Section(NSLOCTEXT("Meridian", "RoomsHeading", "Meridian rooms restored"));
		Page.Line(View.Rooms.Num() > 0 ? FText::Join(NSLOCTEXT("Meridian", "RoomSeparator", ", "), View.Rooms) : NSLOCTEXT("Meridian", "NoRooms", "None yet."), 16.0f);
		Page.Section(NSLOCTEXT("Meridian", "StationLog", "Station log"));
		for (const FMeridianJournalLine& Status : View.Status)
		{
			Page.Line(FText::Format(NSLOCTEXT("Meridian", "StatusLine", "{0}: {1}"), Status.Title, Status.Detail), 16.0f);
		}
		Page.Section(NSLOCTEXT("Meridian", "MessagesHeading", "Recent messages"));
		const TArray<FString>& History = Menu->GetGameInstance()->GetSubsystem<UMeridianFeedbackSubsystem>()->GetHistory();
		if (History.Num() == 0)
		{
			Page.Note(NSLOCTEXT("Meridian", "NoMessages", "No messages yet."));
		}
		for (int32 Index = History.Num() - 1; Index >= FMath::Max(0, History.Num() - 8); --Index)
		{
			Page.Line(FText::FromString(History[Index]), 15.0f, MenuDim);
		}
	}
}

namespace MeridianMenuWidgets
{
	TSharedRef<SWidget> MakeFieldBook(const FMenuWeak& Menu, const FFrontEndWeak& FrontEnd, TSharedPtr<SWidget>& OutFocus)
	{
		UMeridianFieldBookSubsystem* Book = Menu->GetGameInstance()->GetSubsystem<UMeridianFieldBookSubsystem>();
		const EMeridianFieldBookTab Current = Menu->GetFieldBookTab();
		const bool bPad = MeridianControls::IsGamepadInUse(Menu.Get());

		TSharedRef<SVerticalBox> Rows = SNew(SVerticalBox);
		AddRow(Rows, Label(FrontEnd, NSLOCTEXT("Meridian", "FieldBookTitle", "Field Book"), 36.0f, MenuText, true), 0.0f);

		TSharedRef<SHorizontalBox> Tabs = SNew(SHorizontalBox);
		for (int32 Index = 0; Index <= static_cast<int32>(EMeridianFieldBookTab::Console); ++Index)
		{
			const EMeridianFieldBookTab Tab = static_cast<EMeridianFieldBookTab>(Index);
			TSharedRef<SButton> Button = TabButton(FrontEnd, Tab, Tab == Current, [Menu, Tab]() { if (Menu.IsValid()) { Menu->SetFieldBookTab(Tab); } });
			Tabs->AddSlot().FillWidth(1.0f).Padding(2.0f, 0.0f)[Button];
			if (Tab == Current)
			{
				OutFocus = Button;
			}
		}
		AddRow(Rows, Tabs, 10.0f);

		const FPage Page{ SNew(SVerticalBox), FrontEnd };
		switch (Current)
		{
		case EMeridianFieldBookTab::Journal: FillJournal(Page, Menu, *Book); break;
		case EMeridianFieldBookTab::Inventory: FillInventory(Page, Menu, *Book); break;
		case EMeridianFieldBookTab::Map: FillMap(Page, *Book); break;
		case EMeridianFieldBookTab::Train: FillTrain(Page, Menu, *Book); break;
		case EMeridianFieldBookTab::Console: FillConsole(Page, Menu, *Book); break;
		}
		Rows->AddSlot().MaxHeight(560.0f).Padding(0.0f, 8.0f)[SNew(SScrollBox) + SScrollBox::Slot()[Page.List]];
		AddRow(Rows, Label(FrontEnd, TAttribute<FText>::CreateLambda([Menu]() { return Menu.IsValid() ? Menu->GetStatusText() : FText::GetEmpty(); }), 16.0f, MenuAccent), 4.0f);

		const FText Hint = bPad
			? FText::Format(NSLOCTEXT("Meridian", "BookHintPad", "{0} / {1}: change page.  {2} or B: close."),
				MeridianControls::PromptName(EKeys::Gamepad_LeftShoulder), MeridianControls::PromptName(EKeys::Gamepad_RightShoulder),
				MeridianControls::PromptName(EKeys::Gamepad_Special_Left))
			: FText::Format(NSLOCTEXT("Meridian", "BookHintKeys", "1-5: change page.  {0} or Escape: close."), MeridianControls::PromptFor(Menu.Get(), TEXT("FieldBook")));
		AddRow(Rows, SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)[Label(FrontEnd, Hint, 14.0f, MenuDim)]
			+ SHorizontalBox::Slot().AutoWidth()
			[
				MenuButton(FrontEnd, NSLOCTEXT("Meridian", "CloseBook", "Close"), [Menu]() { if (Menu.IsValid()) { Menu->CloseMenus(); } }, true, 18.0f)
			], 8.0f);
		return Panel(Rows, 0.9f, 1120.0f);
	}
}
