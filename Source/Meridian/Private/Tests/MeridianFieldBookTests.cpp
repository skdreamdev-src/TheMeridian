#include "Tests/MeridianSliceFixture.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Dialogue/MeridianDialogueDefinition.h"
#include "Game/MeridianControls.h"
#include "Game/MeridianGameplayActions.h"
#include "Inventory/MeridianInventoryTypes.h"
#include "Quest/MeridianQuestTypes.h"
#include "Save/MeridianSaveTypes.h"
#include "Train/MeridianTrainTypes.h"
#include "UI/MeridianFieldBook.h"
#include "World/MeridianWorldStateTypes.h"

/**
 * The Field Book (decision 0021): the Journal, Inventory, Train and Hub-console pages are built from the save and the
 * authored definitions; the Map's direction text and objective targeting; and prompts that name the player's own keys.
 */
namespace
{
	void CompleteAll(FAutomationTestBase& Test, FMeridianQuestLog& Log, const UMeridianQuestDefinition& Quest, const TArray<const TCHAR*>& Objectives)
	{
		for (const TCHAR* Objective : Objectives)
		{
			FMeridianObjectiveUpdate Update;
			MeridianTest::ExpectResult(Test, Objective, MeridianQuest::CompleteObjective(Log, Quest, Objective, Update), EMeridianReason::None);
		}
	}

	FMeridianGameplayAction CompleteAction(UMeridianQuestDefinition* Quest, const TCHAR* Objective)
	{
		FMeridianGameplayAction Action;
		Action.Type = EMeridianActionType::CompleteObjective;
		Action.Quest = Quest;
		Action.ObjectiveId = Objective;
		return Action;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMeridianFieldBookJournalTest, "Meridian.UI.FieldBook.Journal", MERIDIAN_TEST_FLAGS)
bool FMeridianFieldBookJournalTest::RunTest(const FString& Parameters)
{
	const FMeridianSliceFixture Slice;
	const FMeridianContentCatalog Catalog = Slice.MakeCatalog();
	FMeridianSaveData Save;
	FMeridianQuestLog& Log = Save.WorldProgress.QuestLog;

	MeridianTest::ExpectResult(*this, TEXT("start the prologue"), MeridianQuest::Start(Log, *Slice.StationBetween), EMeridianReason::None);
	CompleteAll(*this, Log, *Slice.StationBetween, { TEXT("ReachConcourse"), TEXT("MeetStationKeeper"), TEXT("InspectBrokenGate"), TEXT("RestorePowerPath"), TEXT("ActivateEchoesGate") });
	MeridianTest::ExpectResult(*this, TEXT("start 1.1"), MeridianQuest::Start(Log, *Slice.RootsThroughStone), EMeridianReason::None);
	CompleteAll(*this, Log, *Slice.RootsThroughStone, { TEXT("ReachOuterTerrace"), TEXT("FindOuterEntrance") });
	MeridianTest::ExpectResult(*this, TEXT("start 1.2"), MeridianQuest::Start(Log, *Slice.FloodedArchive), EMeridianReason::None);
	MeridianTest::ExpectResult(*this, TEXT("start the side quest"), MeridianQuest::Start(Log, *Slice.MissingSurveyNotes), EMeridianReason::None);
	Save.WorldProgress.TrackedQuestId = Slice.MissingSurveyNotes->QuestId;

	Save.Journal.EvidenceIds = { TEXT("Evidence.W01.ArchiveSequence"), TEXT("Evidence.W04.Sign.RedDeer.Track"), TEXT("Evidence.W04.Sign.RedDeer.Call"),
		TEXT("Evidence.W03.FloorPlan") };
	Save.Narrative.ChoiceFlags.Add(TEXT("Choice.W01.ArchivePriority"), TEXT("Preserved"));
	Save.Narrative.ChoiceFlags.Add(TEXT("Choice.W99.Mystery"), TEXT("SomeValue"));
	Save.Narrative.RelationshipStates.Add(TEXT("Character.StationKeeper"), 1);

	const FMeridianJournalView View = MeridianFieldBook::BuildJournal(Save, Catalog);

	// Quests: the tracked one first (even a side quest), then the main chain; finished ones in campaign order.
	if (TestEqual(TEXT("two active quests"), View.Active.Num(), 2))
	{
		TestEqual(TEXT("the tracked quest comes first"), View.Active[0].QuestId, Slice.MissingSurveyNotes->QuestId);
		TestTrue(TEXT("and is marked tracked"), View.Active[0].bTracked);
		const FMeridianJournalQuest& Archive = View.Active[1];
		TestEqual(TEXT("then the main quest"), Archive.QuestId, Slice.FloodedArchive->QuestId);
		TestEqual(TEXT("readable title"), Archive.Title.ToString(), FString(TEXT("Flooded Archive")));
		TestFalse(TEXT("the mission board's summary"), Archive.Summary.IsEmpty());
		TestEqual(TEXT("world name"), Archive.WorldName.ToString(), Slice.Echoes->DisplayName.ToString());
		if (TestEqual(TEXT("the current stage's two objectives"), Archive.Objectives.Num(), 2))
		{
			TestEqual(TEXT("objective text"), Archive.Objectives[0].Text.ToString(), FString(TEXT("Observe Sealing Memory")));
			TestTrue(TEXT("still open"), Archive.Objectives[0].State != EMeridianObjectiveState::Completed);
		}
	}
	if (TestEqual(TEXT("two completed quests"), View.Completed.Num(), 2))
	{
		TestEqual(TEXT("the prologue first"), View.Completed[0].QuestId, Slice.StationBetween->QuestId);
		TestEqual(TEXT("then 1.1"), View.Completed[1].QuestId, Slice.RootsThroughStone->QuestId);
		TestEqual(TEXT("finished quests list no objectives"), View.Completed[0].Objectives.Num(), 0);
	}

	// Evidence: newest first, in words, with the world it came from; field signs go to the dossiers.
	if (TestEqual(TEXT("two clues (signs excluded)"), View.Evidence.Num(), 2))
	{
		TestEqual(TEXT("newest first"), View.Evidence[0].Title.ToString(), FString(TEXT("The Floor Plan")));
		TestTrue(TEXT("names its world"), View.Evidence[0].Detail.ToString().StartsWith(Slice.House->DisplayName.ToString()));
		TestTrue(TEXT("and says what it shows"), View.Evidence[0].Detail.ToString().Contains(TEXT("seventh")));
		TestEqual(TEXT("older clue"), View.Evidence[1].Title.ToString(), FString(TEXT("Archive Sequence")));
	}
	if (TestEqual(TEXT("one species dossier"), View.Dossiers.Num(), 1))
	{
		TestEqual(TEXT("species name"), View.Dossiers[0].Title.ToString(), FString(TEXT("Red deer")));
		TestTrue(TEXT("confidence line names the species"), View.Dossiers[0].Detail.ToString().Contains(TEXT("Red deer")));
	}

	// Decisions: in the player's own words (the line they chose); an unknown flag still reads as words.
	if (TestEqual(TEXT("two decisions"), View.Decisions.Num(), 2))
	{
		TestEqual(TEXT("decision title"), View.Decisions[0].Title.ToString(), FString(TEXT("Echoes: what the Wayfinder protected")));
		TestTrue(TEXT("the chosen line, quoted"), View.Decisions[0].Detail.ToString().StartsWith(TEXT("\"Seal the record vaults")));
		TestEqual(TEXT("unknown flag title"), View.Decisions[1].Title.ToString(), FString(TEXT("Mystery")));
		TestEqual(TEXT("unknown flag value"), View.Decisions[1].Detail.ToString(), FString(TEXT("Some Value")));
	}
	if (TestEqual(TEXT("one person"), View.People.Num(), 1))
	{
		TestEqual(TEXT("person"), View.People[0].Title.ToString(), FString(TEXT("Station Keeper")));
		TestEqual(TEXT("relationship in words"), View.People[0].Detail.ToString(), FString(TEXT("Warm")));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMeridianFieldBookInventoryTest, "Meridian.UI.FieldBook.Inventory", MERIDIAN_TEST_FLAGS)
bool FMeridianFieldBookInventoryTest::RunTest(const FString& Parameters)
{
	const FMeridianSliceFixture Slice;
	const FMeridianContentCatalog Catalog = Slice.MakeCatalog();
	FMeridianSaveData Save;
	Save.Player.CurrentWorldId = MeridianTags::World_W01_Echoes;
	FMeridianInventoryData& Inventory = Save.Player.Inventory;
	MeridianInventory::Add(Inventory.Carried, TEXT("Item.AnchorFragment.W01"), 1, 1);
	MeridianInventory::Add(Inventory.Carried, TEXT("Item.SurveyNotes.W01"), 1, 1);
	MeridianInventory::Add(Inventory.Carried, TEXT("Item.Unknown.Thing"), 2, 5);
	MeridianInventory::Add(Inventory.Stored, TEXT("Item.PowerCell.W05"), 1, 1);

	FMeridianInventoryView View = MeridianFieldBook::BuildInventory(Save, Catalog, FMeridianInventoryFilter());
	TestEqual(TEXT("every row before filtering"), View.UnfilteredCount, 4);
	TestFalse(TEXT("storage only in the Meridian"), View.bAtStorage);
	if (TestEqual(TEXT("three carried"), View.Carried.Num(), 3) && TestEqual(TEXT("one stored"), View.Stored.Num(), 1))
	{
		TestEqual(TEXT("sorted by name, readable"), View.Carried[0].Name.ToString(), FString(TEXT("Anchor Fragment")));
		TestEqual(TEXT("category in words"), View.Carried[0].CategoryName.ToString(), FString(TEXT("Key item")));
		TestFalse(TEXT("item description"), View.Carried[0].Description.IsEmpty());
		TestEqual(TEXT("an item without a definition still reads as words"), View.Carried[2].Name.ToString(), FString(TEXT("Thing")));
		TestEqual(TEXT("quantity"), View.Carried[2].Quantity, 2);
		TestEqual(TEXT("stored item"), View.Stored[0].Name.ToString(), FString(TEXT("Ancient Power Cell")));
		TestTrue(TEXT("stored flag"), View.Stored[0].bStored);
	}

	FMeridianInventoryFilter KeyItems;
	KeyItems.Category = EMeridianItemCategory::KeyCredential;
	View = MeridianFieldBook::BuildInventory(Save, Catalog, KeyItems);
	TestEqual(TEXT("category filter: carried"), View.Carried.Num(), 1);
	TestEqual(TEXT("category filter: stored"), View.Stored.Num(), 1);
	TestEqual(TEXT("filtering keeps the total"), View.UnfilteredCount, 4);

	FMeridianInventoryFilter Search;
	Search.Search = TEXT("  NOTES ");
	View = MeridianFieldBook::BuildInventory(Save, Catalog, Search);
	TestTrue(TEXT("search by name, any case"), View.Carried.Num() == 1 && View.Stored.Num() == 0 && View.Carried[0].ItemId == FName(TEXT("Item.SurveyNotes.W01")));
	Search.Search = TEXT("hums");
	View = MeridianFieldBook::BuildInventory(Save, Catalog, Search);
	TestTrue(TEXT("search by description"), View.Carried.Num() == 0 && View.Stored.Num() == 1);

	Save.Player.CurrentWorldId = MeridianTags::World_W00_Meridian;
	TestTrue(TEXT("in the Meridian, items can move"), MeridianFieldBook::BuildInventory(Save, Catalog, FMeridianInventoryFilter()).bAtStorage);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMeridianFieldBookTrainConsoleTest, "Meridian.UI.FieldBook.TrainAndConsole", MERIDIAN_TEST_FLAGS)
bool FMeridianFieldBookTrainConsoleTest::RunTest(const FString& Parameters)
{
	const FMeridianSliceFixture Slice;
	const FMeridianContentCatalog Catalog = Slice.MakeCatalog();
	const FMeridianWorldStateRegistry& Registry = FMeridianWorldStateRegistry::Project();

	// Train panel.
	FMeridianSaveData Save;
	FMeridianTrainView Train = MeridianFieldBook::BuildTrain(Save);
	TestFalse(TEXT("no train at first"), Train.bUnlocked);
	TestEqual(TEXT("every carriage is listed"), Train.Carriages.Num(), MeridianTrain::KnownCarriages().Num());
	TestEqual(TEXT("none coupled"), Train.CoupledCount, 0);
	MeridianTest::ExpectResult(*this, TEXT("couple the engine"), MeridianTrain::InstallCarriage(Save.Train, TEXT("Carriage.Engine")), EMeridianReason::None);
	Save.Train.PassengerStates.Add(TEXT("Passenger.Mara"), TEXT("Aboard"));
	Save.Narrative.ChoiceFlags.Add(TEXT("Choice.W06.NextRoute"), TEXT("Signal"));
	Save.Player.CurrentWorldId = MeridianTags::World_W06_LastTrain;
	Train = MeridianFieldBook::BuildTrain(Save);
	TestTrue(TEXT("unlocked by the first carriage"), Train.bUnlocked);
	TestEqual(TEXT("one coupled"), Train.CoupledCount, 1);
	TestEqual(TEXT("carriage name"), Train.Carriages[0].Title.ToString(), FString(TEXT("Engine")));
	TestTrue(TEXT("carriage state"), Train.Carriages[0].Detail.ToString().StartsWith(TEXT("Coupled")));
	TestTrue(TEXT("a passenger in words"), Train.Passengers.Num() == 1 && Train.Passengers[0].Title.ToString() == TEXT("Mara") && Train.Passengers[0].Detail.ToString() == TEXT("Aboard"));
	TestEqual(TEXT("crew trust starts at its default"), Train.CrewTrust, 3);
	TestTrue(TEXT("the chosen line"), Train.Route.ToString().Contains(TEXT("floating sea")));
	TestTrue(TEXT("power can be set aboard"), Train.bCanCommand);
	Save.Player.CurrentWorldId = MeridianTags::World_W00_Meridian;
	TestFalse(TEXT("but not from the Meridian"), MeridianFieldBook::BuildTrain(Save).bCanCommand);

	// Hub console.
	FMeridianSaveData Hub;
	Hub.Player.CurrentWorldId = MeridianTags::World_W00_Meridian;
	Hub.WorldProgress.UnlockedWorldIds.AddTag(MeridianTags::World_W01_Echoes);
	FMeridianConsoleView Console = MeridianFieldBook::BuildConsole(Hub, Catalog);
	if (TestEqual(TEXT("a route per world"), Console.Routes.Num(), Catalog.Worlds.Num()))
	{
		TestTrue(TEXT("the Meridian first, and here"), Console.Routes[0].Chapter == 0 && Console.Routes[0].bHere && Console.Routes[0].bOpen);
		TestTrue(TEXT("Echoes open"), Console.Routes[1].Chapter == 1 && Console.Routes[1].bOpen && !Console.Routes[1].bHere);
		TestEqual(TEXT("Echoes' main missions"), Console.Routes[1].MainTotal, 4);
		TestFalse(TEXT("Last Signal locked"), Console.Routes[2].bOpen);
		TestTrue(TEXT("a locked route says why"), Console.Routes[2].Status.ToString().Contains(Slice.LastSignal->LockedExplanation.ToString()));
	}
	auto HasLead = [&Console](const TCHAR* Title) { return Console.Leads.ContainsByPredicate([Title](const FMeridianJournalLine& Lead) { return Lead.Title.ToString() == Title; }); };
	TestTrue(TEXT("the prologue is a lead"), HasLead(TEXT("Station Between")));
	TestFalse(TEXT("1.1 is not a lead before the prologue is done"), HasLead(TEXT("Roots Through Stone")));
	FMeridianQuestRecord Done;
	Done.State = EMeridianQuestState::Completed;
	Hub.WorldProgress.QuestLog.Quests.Add(Slice.StationBetween->QuestId, Done);
	Hub.Hub.UnlockedRoomIds = { TEXT("Hub.ArchiveWing") };
	Hub.WorldProgress.WorldState.SetBool(Registry, TEXT("Anchor_Echoes_Restored"), true);
	Hub.WorldProgress.WorldState.SetInt(Registry, TEXT("Dream_TrialBestTenths"), 123);
	Console = MeridianFieldBook::BuildConsole(Hub, Catalog);
	TestTrue(TEXT("then 1.1 is"), HasLead(TEXT("Roots Through Stone")));
	TestFalse(TEXT("and the prologue is not"), HasLead(TEXT("Station Between")));
	TestTrue(TEXT("a lead says where and what"), Console.Leads.Num() > 0 && Console.Leads[0].Detail.ToString().Contains(Slice.Echoes->DisplayName.ToString()));
	TestTrue(TEXT("restored rooms in words"), Console.Rooms.Num() == 1 && Console.Rooms[0].ToString() == TEXT("Archive Wing"));
	auto Status = [&Console](const TCHAR* Title) -> FString
	{
		const FMeridianJournalLine* Line = Console.Status.FindByPredicate([Title](const FMeridianJournalLine& Each) { return Each.Title.ToString() == Title; });
		return Line ? Line->Detail.ToString() : FString(TEXT("(missing)"));
	};
	TestEqual(TEXT("anchor restored"), Status(TEXT("Echoes Anchor")), FString(TEXT("Restored")));
	TestEqual(TEXT("anchor not yet"), Status(TEXT("Last Signal Anchor")), FString(TEXT("Not yet")));
	TestEqual(TEXT("crew trust of its range"), Status(TEXT("The train crew's trust")), FString(TEXT("3 of 10")));
	TestEqual(TEXT("trial time in seconds"), Status(TEXT("Turning Room best time")), FString(TEXT("12.3 s")));
	TestEqual(TEXT("an enum outcome reads as words"), Status(TEXT("The Convergence")), FString(TEXT("Undecided")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMeridianFieldBookMapTest, "Meridian.UI.FieldBook.MapDirections", MERIDIAN_TEST_FLAGS)
bool FMeridianFieldBookMapTest::RunTest(const FString& Parameters)
{
	const FVector Origin(0.0f, 0.0f, 0.0f);
	TestEqual(TEXT("north is +X"), MeridianFieldBook::DirectionText(Origin, FVector(1000.0f, 0.0f, 0.0f)).ToString(), FString(TEXT("10 m north")));
	TestEqual(TEXT("east is +Y"), MeridianFieldBook::DirectionText(Origin, FVector(0.0f, 1000.0f, 0.0f)).ToString(), FString(TEXT("10 m east")));
	TestEqual(TEXT("diagonal"), MeridianFieldBook::DirectionText(Origin, FVector(-1000.0f, -1000.0f, 0.0f)).ToString(), FString(TEXT("14 m south-west")));
	TestEqual(TEXT("close by"), MeridianFieldBook::DirectionText(Origin, FVector(50.0f, 0.0f, 0.0f)).ToString(), FString(TEXT("right here")));
	TestEqual(TEXT("height"), MeridianFieldBook::DirectionText(Origin, FVector(0.0f, 1000.0f, 500.0f)).ToString(), FString(TEXT("10 m east, above")));
	TestEqual(TEXT("depth"), MeridianFieldBook::DirectionText(Origin, FVector(0.0f, -1000.0f, -900.0f)).ToString(), FString(TEXT("10 m west, below")));

	// Objective markers: only an open objective of the tracked quest's current stage.
	const FMeridianSliceFixture Slice;
	FMeridianSaveData Save;
	MeridianTest::ExpectResult(*this, TEXT("start the prologue"), MeridianQuest::Start(Save.WorldProgress.QuestLog, *Slice.StationBetween), EMeridianReason::None);
	const TArray<FMeridianGameplayAction> Concourse = { CompleteAction(Slice.StationBetween, TEXT("ReachConcourse")) };
	const TArray<FMeridianGameplayAction> Gate = { CompleteAction(Slice.StationBetween, TEXT("InspectBrokenGate")) };
	const TArray<FMeridianGameplayAction> Other = { CompleteAction(Slice.RootsThroughStone, TEXT("ReachOuterTerrace")) };
	TestEqual(TEXT("open objective in the current stage"), MeridianFieldBook::OpenObjectiveIn(Concourse, Save, Slice.StationBetween), FName(TEXT("ReachConcourse")));
	TestEqual(TEXT("a later stage is not marked yet"), MeridianFieldBook::OpenObjectiveIn(Gate, Save, Slice.StationBetween), FName());
	TestEqual(TEXT("another quest's objective is not marked"), MeridianFieldBook::OpenObjectiveIn(Other, Save, Slice.StationBetween), FName());
	TestEqual(TEXT("nothing tracked: nothing marked"), MeridianFieldBook::OpenObjectiveIn(Concourse, Save, nullptr), FName());
	FMeridianObjectiveUpdate Update;
	MeridianQuest::CompleteObjective(Save.WorldProgress.QuestLog, *Slice.StationBetween, TEXT("ReachConcourse"), Update);
	TestEqual(TEXT("a done objective is no longer marked"), MeridianFieldBook::OpenObjectiveIn(Concourse, Save, Slice.StationBetween), FName());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMeridianFieldBookWordsTest, "Meridian.Content.FieldBookWords", MERIDIAN_TEST_FLAGS)
bool FMeridianFieldBookWordsTest::RunTest(const FString& Parameters)
{
	const FMeridianSliceFixture Slice;
	const FMeridianContentCatalog Catalog = Slice.MakeCatalog();
	int32 Clues = 0;
	for (const UMeridianQuestDefinition* Quest : Catalog.Quests)
	{
		TestFalse(*FString::Printf(TEXT("%s has a summary"), *Quest->QuestId.ToString()), Quest->Summary.IsEmpty());
		for (const FName Evidence : Quest->RewardEvidenceIds)
		{
			TestTrue(*FString::Printf(TEXT("%s has words"), *Evidence.ToString()), MeridianFieldBook::HasEvidenceText(Evidence));
			++Clues;
		}
	}
	for (const UMeridianDialogueDefinition* Dialogue : Catalog.Dialogues)
	{
		for (const FMeridianDialogueNode& Node : Dialogue->Nodes)
		{
			for (const FMeridianDialogueChoice& Choice : Node.Choices)
			{
				for (const FMeridianDialogueConsequence& Consequence : Choice.Consequences)
				{
					if (Consequence.Type == EMeridianDialogueConsequenceType::RecordEvidence)
					{
						TestTrue(*FString::Printf(TEXT("%s has words"), *Consequence.Key.ToString()), MeridianFieldBook::HasEvidenceText(Consequence.Key));
						++Clues;
					}
				}
			}
		}
	}
	// Clues granted by the maps' own objects (MeridianSliceMaps.cpp, GrantEvidence).
	for (const TCHAR* Evidence : { TEXT("Evidence.W03.FloorPlan"), TEXT("Evidence.W03.PortraitGap"), TEXT("Evidence.W03.FifthPlace"),
		TEXT("Evidence.W03.LedgerPage"), TEXT("Evidence.W04.ThreeToedPrint") })
	{
		TestTrue(*FString::Printf(TEXT("%s has words"), Evidence), MeridianFieldBook::HasEvidenceText(Evidence));
		++Clues;
	}
	TestTrue(TEXT("clues checked"), Clues >= 35);
	for (const UMeridianItemDefinition* Item : Catalog.Items)
	{
		TestNotEqual(*FString::Printf(TEXT("%s has a name, not its ID"), *Item->ItemId.ToString()), Item->DisplayName.ToString(), Item->ItemId.ToString());
		TestFalse(*FString::Printf(TEXT("%s has a description"), *Item->ItemId.ToString()), Item->Description.IsEmpty());
	}
	for (int32 Tab = 0; Tab <= static_cast<int32>(EMeridianFieldBookTab::Console); ++Tab)
	{
		TestFalse(TEXT("tab name"), MeridianFieldBook::TabName(static_cast<EMeridianFieldBookTab>(Tab)).IsEmpty());
	}
	for (int32 Category = 0; Category <= static_cast<int32>(EMeridianItemCategory::WorldEquipment); ++Category)
	{
		TestFalse(TEXT("item category name"), MeridianFieldBook::CategoryName(static_cast<EMeridianItemCategory>(Category)).IsEmpty());
	}
	for (int32 Preset = 0; Preset <= static_cast<int32>(EMeridianPowerPreset::Speed); ++Preset)
	{
		TestFalse(TEXT("power preset name"), MeridianFieldBook::PresetName(static_cast<EMeridianPowerPreset>(Preset)).IsEmpty());
	}
	TestEqual(TEXT("TabName"), MeridianFieldBook::TabName(EMeridianFieldBookTab::Console).ToString(), FString(TEXT("Hub console")));
	TestEqual(TEXT("ReadableId splits underscores"), MeridianFieldBook::ReadableId(TEXT("Anchor_Echoes_Restored")), FString(TEXT("Anchor Echoes Restored")));
	TestEqual(TEXT("ReadableId of a carriage"), MeridianFieldBook::ReadableId(TEXT("Carriage.FieldLab")), FString(TEXT("Field Lab")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMeridianPromptTokensTest, "Meridian.Input.PromptTokens", MERIDIAN_TEST_FLAGS)
bool FMeridianPromptTokensTest::RunTest(const FString& Parameters)
{
	using namespace MeridianControls;
	FMeridianControlSettings Controls;
	auto Resolve = [&Controls](const TCHAR* Text, bool bPad) { return ResolvePrompts(FText::FromString(Text), Controls, bPad).ToString(); };

	TestEqual(TEXT("keyboard"), Resolve(TEXT("Use it with [Ability]."), false), FString(TEXT("Use it with [Q].")));
	TestEqual(TEXT("gamepad"), Resolve(TEXT("Use it with [Ability]."), true), FString(TEXT("Use it with [Y].")));
	TestEqual(TEXT("several tokens"), Resolve(TEXT("[Jump]: rise. [Descend]: sink."), true), FString(TEXT("[A]: rise. [LB]: sink.")));
	TestEqual(TEXT("the Field Book key"), Resolve(TEXT("[FieldBook]"), false), FString(TEXT("[Tab]")));
	TestEqual(TEXT("the Field Book on a pad"), Resolve(TEXT("[FieldBook]"), true), FString(TEXT("[View]")));
	TestEqual(TEXT("no pad binding: the keyboard key"), Resolve(TEXT("[QuickSave]"), true), FString(TEXT("[F5]")));
	TestEqual(TEXT("other brackets are left alone"), Resolve(TEXT("Route plate [3-7]"), false), FString(TEXT("Route plate [3-7]")));

	FText Message;
	MeridianTest::ExpectResult(*this, TEXT("rebind the ability"), Rebind(Controls, TEXT("Ability"), EKeys::R, Message), EMeridianReason::None);
	TestEqual(TEXT("prompts follow the rebinding"), Resolve(TEXT("Use it with [Ability]."), false), FString(TEXT("Use it with [R].")));

	TestTrue(TEXT("the Field Book is a keyboard slot"), Slots().Contains(FName(TEXT("FieldBook"))) && !IsGamepadSlot(TEXT("FieldBook")));
	TestTrue(TEXT("Tab by default"), DefaultKey(TEXT("FieldBook")) == EKeys::Tab);
	TestFalse(TEXT("Tab is not reserved"), IsReserved(EKeys::Tab));
	MeridianTest::ExpectResult(*this, TEXT("rebind the Field Book"), Rebind(Controls, TEXT("FieldBook"), EKeys::J, Message), EMeridianReason::None);
	TestEqual(TEXT("its prompt follows"), Resolve(TEXT("[FieldBook]"), false), FString(TEXT("[J]")));
	MeridianTest::ExpectResult(*this, TEXT("the rebound controls are valid"), Validate(Controls), EMeridianReason::None);
	TestEqual(TEXT("pad names"), PromptName(EKeys::Gamepad_RightShoulder).ToString(), FString(TEXT("RB")));
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
