#include "Dev/MeridianSliceSpec.h"

#if WITH_EDITOR || WITH_DEV_AUTOMATION_TESTS

#include "Core/MeridianGameplayTags.h"
#include "UI/MeridianFieldBook.h"
#include "UObject/Package.h"

namespace
{
	template <typename T>
	T* SliceNewDef(const FMeridianDefFactory* Factory, const FString& AssetPath)
	{
		if (Factory && *Factory)
		{
			return CastChecked<T>((*Factory)(T::StaticClass(), AssetPath));
		}
		return NewObject<T>(GetTransientPackage());
	}
}

TArray<UMeridianQuestDefinition*> FMeridianSliceContent::MainChain() const
{
	return { StationBetween, RootsThroughStone, FloodedArchive, ObservatoryBelow, ReturnToMeridian,
		DistrictWithoutName, BlindTheWatchers, RelayTower, RouteThatShouldNotExist,
		TheInheritance, ThreeRoomsOneDoor, MissingOccupant, PlanBeneathThePlan,
		BrokenCorridor, QuietWater, FieldStation, PatternInTracks,
		DescentWindow, SilentCity, HullOfTheAncients, SignalBelow,
		TheYard, Passengers, BrokenInterchange, MovingSanctuary,
		FloatingSea, InvertedGarden, MirrorCity, ConvergenceInterface,
		BeforeTheMap, HerdsAtTheRiver, BasinStation, OldestAnchor, GuardianOfTheBasin, Convergence };
}

FMeridianContentCatalog FMeridianSliceContent::MakeCatalog() const
{
	FMeridianContentCatalog Catalog;
	Catalog.Worlds = { Hub, Echoes, LastSignal, House, WildEarth, DeepBlue, LastTrain, Dreamwalker, Primeval };
	Catalog.Items = { AnchorFragment, SurveyNotes, PowerCell };
	Catalog.Quests = { StationBetween, RootsThroughStone, FloodedArchive, ObservatoryBelow, ReturnToMeridian, MissingSurveyNotes,
		DistrictWithoutName, BlindTheWatchers, RelayTower, RouteThatShouldNotExist, SurvivorSignal,
		TheInheritance, ThreeRoomsOneDoor, MissingOccupant, PlanBeneathThePlan, RecordedMessages,
		BrokenCorridor, QuietWater, FieldStation, PatternInTracks, InjuredCurlew,
		DescentWindow, SilentCity, HullOfTheAncients, SignalBelow, LostProbe, RuinChamber,
		TheYard, Passengers, BrokenInterchange, MovingSanctuary, StationCache,
		FloatingSea, InvertedGarden, MirrorCity, ConvergenceInterface, SymbolicMemories, TurningRoom,
		BeforeTheMap, HerdsAtTheRiver, BasinStation, OldestAnchor, GuardianOfTheBasin, ResearchDrone, BasinRoster, Convergence,
		ArtifactProvenance, HiddenBroadcast, ObjectHistories, NestSurvey, SpecimenLog, DriversLog, CartographerSketches, FossilMap,
		ExpeditionCaches, DroneSalvage, ClockMechanism, HabitatRestoration, SubmersibleRepair, MaintenanceLog, EnvironmentTracks };
	Catalog.Abilities = { MemoryVision, SignalHijack, SpatialEcho, FieldEcology, EchoPulse, TrainCommand, DreamRules, FieldStudy };
	Catalog.Dialogues = { KeeperIntro, MaraIntro, RouteChoice, Reflection, StationChoice, ConvergenceDecision, ArchiveChoice, DistrictPower, MemoryThread };
	for (UMeridianAudioStateDefinition* State : { HubAudio, EchoesAudio, LastSignalAudio, LastSignalAlertAudio, HouseAudio, HousePressureAudio, WildEarthAudio, DeepBlueAudio, UnderwaterAudio, LastTrainAudio, DreamwalkerAudio, PrimevalAudio })
	{
		if (State) { Catalog.AudioStates.Add(State); }
	}
	return Catalog;
}

TArray<UObject*> FMeridianSliceContent::AllObjects() const
{
	TArray<UObject*> Objects = { Hub, Echoes, LastSignal, House, WildEarth, AnchorFragment, SurveyNotes, StationBetween, RootsThroughStone,
		FloodedArchive, ObservatoryBelow, ReturnToMeridian, MissingSurveyNotes, DistrictWithoutName, BlindTheWatchers, RelayTower,
		RouteThatShouldNotExist, SurvivorSignal, TheInheritance, ThreeRoomsOneDoor, MissingOccupant, PlanBeneathThePlan, RecordedMessages,
		BrokenCorridor, QuietWater, FieldStation, PatternInTracks, InjuredCurlew, DeepBlue,
		DescentWindow, SilentCity, HullOfTheAncients, SignalBelow, LostProbe, RuinChamber, LastTrain, PowerCell,
		TheYard, Passengers, BrokenInterchange, MovingSanctuary, StationCache, Dreamwalker, TrainCommand, MaraIntro, RouteChoice,
		Primeval, FloatingSea, InvertedGarden, MirrorCity, ConvergenceInterface, SymbolicMemories, TurningRoom, DreamRules, Reflection, DreamwalkerAudio,
		BeforeTheMap, HerdsAtTheRiver, BasinStation, OldestAnchor, GuardianOfTheBasin, ResearchDrone, BasinRoster, FieldStudy, StationChoice, PrimevalAudio,
		Convergence, ConvergenceDecision, ArchiveChoice, DistrictPower, MemoryThread,
		MemoryVision, SignalHijack, SpatialEcho, FieldEcology, EchoPulse, KeeperIntro, HubAudio, EchoesAudio, LastSignalAudio, LastSignalAlertAudio, HouseAudio,
		HousePressureAudio, WildEarthAudio, DeepBlueAudio, UnderwaterAudio, LastTrainAudio,
		ArtifactProvenance, HiddenBroadcast, ObjectHistories, NestSurvey, SpecimenLog, DriversLog, CartographerSketches, FossilMap,
		ExpeditionCaches, DroneSalvage, ClockMechanism, HabitatRestoration, SubmersibleRepair, MaintenanceLog, EnvironmentTracks };
	Objects.Remove(nullptr);
	return Objects;
}

namespace MeridianSlice
{
	FString ReadableTitle(const FString& Id)
	{
		return MeridianFieldBook::ReadableId(Id); // one implementation, shared with the game (the Field Book runs in Shipping)
	}

	/** The mission board's one-line summary of each quest (Chapter_Sequence_and_Mission_Board.md: "title, summary"). */
	FString QuestSummary(const TCHAR* QuestId)
	{
		static const TMap<FName, const TCHAR*> Summaries = {
			{ TEXT("Quest.W00.StationBetween"), TEXT("Find your footing in the damaged Meridian, meet the Station Keeper and bring power back to the first gate.") },
			{ TEXT("Quest.W01.RootsThroughStone"), TEXT("Reach the outer terrace of the canopy city and find a safe way in.") },
			{ TEXT("Quest.W01.FloodedArchive"), TEXT("Use Memory Vision to put two memories in order and open the flooded archive.") },
			{ TEXT("Quest.W01.ObservatoryBelow"), TEXT("Descend through the root galleries and recover the first Anchor fragment.") },
			{ TEXT("Quest.W01.ReturnToMeridian"), TEXT("Carry the fragment home, restore the archive wing and read what it reveals.") },
			{ TEXT("Quest.W01.MissingSurveyNotes"), TEXT("An expedition camp left its survey notes behind somewhere in Echoes.") },
			{ TEXT("Quest.W02.DistrictWithoutName"), TEXT("Enter the rain-dark city and trace the emergency signal that keeps repeating.") },
			{ TEXT("Quest.W02.BlindTheWatchers"), TEXT("Learn Signal Hijack on the cameras and drones, and find a way past them.") },
			{ TEXT("Quest.W02.RelayTower"), TEXT("Get inside the relay tower and recover the network recording.") },
			{ TEXT("Quest.W02.RouteThatShouldNotExist"), TEXT("Wake the transit relay, restore a Meridian wing and follow a train route no map shows.") },
			{ TEXT("Quest.W02.SurvivorSignal"), TEXT("Someone is still sending a distress beacon. Find it and answer from the antenna.") },
			{ TEXT("Quest.W03.TheInheritance"), TEXT("Enter the house and see whether its floor plan agrees with its rooms.") },
			{ TEXT("Quest.W03.ThreeRoomsOneDoor"), TEXT("Use Spatial Echo and three rooms' clues to find the door the house hides.") },
			{ TEXT("Quest.W03.MissingOccupant"), TEXT("Reconstruct who lived in the hidden room from the objects they left behind.") },
			{ TEXT("Quest.W03.PlanBeneathThePlan"), TEXT("Align the plan beneath the plan and file the coordinates it points to.") },
			{ TEXT("Quest.W03.RecordedMessages"), TEXT("Two wax cylinders still hold the family's voices. Play them.") },
			{ TEXT("Quest.W04.BrokenCorridor"), TEXT("Find out why the migration corridor collapsed.") },
			{ TEXT("Quest.W04.QuietWater"), TEXT("Something is wrong with the marsh. Observe first, then find the source.") },
			{ TEXT("Quest.W04.FieldStation"), TEXT("Restore the research post and confirm what uses the corridor at night.") },
			{ TEXT("Quest.W04.PatternInTracks"), TEXT("Reopen the corridor, watch the herd cross and compare the track casts.") },
			{ TEXT("Quest.W04.InjuredCurlew"), TEXT("A curlew is hurt near the forest edge. Find it and help it without harm.") },
			{ TEXT("Quest.W05.DescentWindow"), TEXT("Check the dive suit, reach the reef shelf and learn the air rules.") },
			{ TEXT("Quest.W05.SilentCity"), TEXT("Map the drowned city with Echo Pulse.") },
			{ TEXT("Quest.W05.HullOfTheAncients"), TEXT("Take the submersible down to the ancient hull and recover its power component.") },
			{ TEXT("Quest.W05.SignalBelow"), TEXT("Trace the energy signature below the city and bring its pattern home.") },
			{ TEXT("Quest.W05.LostProbe"), TEXT("A research probe went quiet on the reef. Recover it and its log.") },
			{ TEXT("Quest.W05.RuinChamber"), TEXT("A raised ruin chamber can only be reached by swimming. See what its walls show.") },
			{ TEXT("Quest.W06.TheYard"), TEXT("Find the expedition locomotive in the rail yard and wake its power core.") },
			{ TEXT("Quest.W06.Passengers"), TEXT("Take the train out, find the survivors and bring them aboard.") },
			{ TEXT("Quest.W06.BrokenInterchange"), TEXT("Repair the broken junction with what the House and Last Signal revealed.") },
			{ TEXT("Quest.W06.MovingSanctuary"), TEXT("Couple the field lab, choose the next line and bring the train home to the Meridian.") },
			{ TEXT("Quest.W06.StationCache"), TEXT("An old station still holds a cache of supplies.") },
			{ TEXT("Quest.W07.FloatingSea"), TEXT("Learn the floating sea's one rule: gravity, turned from a stable anchor.") },
			{ TEXT("Quest.W07.InvertedGarden"), TEXT("Read the time lens and climb into a garden that hangs upside down.") },
			{ TEXT("Quest.W07.MirrorCity"), TEXT("Two cities mirror each other. Study both and claim the original memory.") },
			{ TEXT("Quest.W07.ConvergenceInterface"), TEXT("Reach the interface and learn how the Anchors were damaged.") },
			{ TEXT("Quest.W07.SymbolicMemories"), TEXT("The dream keeps memories as symbols: a compass and a map.") },
			{ TEXT("Quest.W07.TurningRoom"), TEXT("An optional room where gravity really turns. Cross it, then beat the clock.") },
			{ TEXT("Quest.W08.BeforeTheMap"), TEXT("Enter the basin and learn Field Study from tracks, calls and feeding signs.") },
			{ TEXT("Quest.W08.HerdsAtTheRiver"), TEXT("Observe the herd's river crossing without turning it.") },
			{ TEXT("Quest.W08.FieldStation"), TEXT("Recover the station's equipment and find the gap in its fossil record.") },
			{ TEXT("Quest.W08.OldestAnchor"), TEXT("Follow the strata to the oldest Anchor and recover what is left of its core.") },
			{ TEXT("Quest.W08.GuardianOfTheBasin"), TEXT("Read the guardian's territory, cross it, and archive what the basin taught you.") },
			{ TEXT("Quest.W08.ResearchDrone"), TEXT("A research drone came down in the basin. Recover its log.") },
			{ TEXT("Quest.W08.BasinRoster"), TEXT("Three more species live in the basin. Observe each from a respectful distance.") },
			{ TEXT("Quest.W00.Convergence"), TEXT("Every gate is open at once. Decide what the network becomes.") },
			{ TEXT("Quest.W01.ArtifactProvenance"), TEXT("A carved tablet sits where it does not belong. Find out where it came from and put it back.") },
			{ TEXT("Quest.W02.HiddenBroadcast"), TEXT("An old junction box still carries a broadcast loop. Find its code and play it.") },
			{ TEXT("Quest.W03.ObjectHistories"), TEXT("Three ordinary things in the house remember the same evening.") },
			{ TEXT("Quest.W04.NestSurvey"), TEXT("Count the plover nests from the survey stakes, without going close enough to flush the birds.") },
			{ TEXT("Quest.W05.SpecimenLog"), TEXT("Log two reef specimens for the station's records.") },
			{ TEXT("Quest.W06.DriversLog"), TEXT("Ilya's father drove this line. His logbook may still be in the yard office.") },
			{ TEXT("Quest.W07.CartographerSketches"), TEXT("Sketches of one gate are hidden across the dream, each drawn from an impossible angle.") },
			{ TEXT("Quest.W08.FossilMap"), TEXT("Map three fossil outcrops across the floodplain and compare what they hold.") },
			{ TEXT("Quest.W01.ExpeditionCaches"), TEXT("An expedition left caches across Echoes. Find what they say about the team that never came back.") },
			{ TEXT("Quest.W02.DroneSalvage"), TEXT("Two downed drones still have good parts. Salvage them and build a repeater on the platform.") },
			{ TEXT("Quest.W03.ClockMechanism"), TEXT("The gallery clock has stopped. Its winding key is somewhere in the house.") },
			{ TEXT("Quest.W04.HabitatRestoration"), TEXT("Plant cover along the corridor banks where the fence came down, and log it at the station.") },
			{ TEXT("Quest.W05.SubmersibleRepair"), TEXT("The moored submersible has a bent dive plane. A spare is somewhere in the settlement.") },
			{ TEXT("Quest.W06.MaintenanceLog"), TEXT("A brake line in the yard has frozen solid. Thaw it with the train's own heat.") },
			{ TEXT("Quest.W08.EnvironmentTracks"), TEXT("The ground remembers the basin's last great day. Read three of its tracks.") },
		};
		const TCHAR* const* Summary = Summaries.Find(FName(QuestId));
		return Summary ? FString(*Summary) : FString();
	}

	FMeridianObjectiveDef Objective(const TCHAR* Id, bool bOptional)
	{
		FMeridianObjectiveDef Def;
		Def.ObjectiveId = FName(Id);
		Def.ObjectiveText = FText::FromString(ReadableTitle(Id));
		Def.bOptional = bOptional;
		return Def;
	}

	FMeridianQuestStageDef Stage(const TCHAR* StageId, TArray<FMeridianObjectiveDef> Objectives)
	{
		FMeridianQuestStageDef Def;
		Def.StageId = StageId;
		Def.Objectives = MoveTemp(Objectives);
		return Def;
	}

	UMeridianQuestDefinition* MakeQuestDef(const TCHAR* QuestId, FGameplayTag WorldId, EMeridianQuestCategory Category,
		TArray<FName> Prerequisites, TArray<FMeridianQuestStageDef> Stages, const FMeridianDefFactory* Factory)
	{
		const FString AssetName = FString(QuestId).Replace(TEXT("Quest."), TEXT("DA_Quest_")).Replace(TEXT("."), TEXT("_"));
		UMeridianQuestDefinition* Quest = SliceNewDef<UMeridianQuestDefinition>(Factory, TEXT("/Game/Core/Data/Quests/") + AssetName);
		Quest->QuestId = QuestId;
		Quest->WorldId = WorldId;
		Quest->Category = Category;
		static const TMap<FName, const TCHAR*> Titles = {
			{ TEXT("Quest.W06.DriversLog"), TEXT("The Driver's Logbook") },
			{ TEXT("Quest.W07.CartographerSketches"), TEXT("The Cartographer's Sketches") },
			{ TEXT("Quest.W03.ClockMechanism"), TEXT("The Clock Mechanism") },
		};
		const TCHAR* const* Title = Titles.Find(FName(QuestId));
		Quest->Title = FText::FromString(Title ? FString(*Title) : ReadableTitle(QuestId));
		Quest->Summary = FText::FromString(QuestSummary(QuestId));
		Quest->PrerequisiteQuestIds = MoveTemp(Prerequisites);
		Quest->Stages = MoveTemp(Stages);
		Quest->SaveMigrationKey = QuestId;
		return Quest;
	}

	UMeridianItemDefinition* MakeItemDef(const TCHAR* ItemId, const TCHAR* DisplayName, const TCHAR* Description, EMeridianItemCategory Category,
		int32 MaxStack, const FMeridianDefFactory* Factory)
	{
		const FString AssetName = FString(ItemId).Replace(TEXT("Item."), TEXT("DA_Item_")).Replace(TEXT("."), TEXT("_"));
		UMeridianItemDefinition* Item = SliceNewDef<UMeridianItemDefinition>(Factory, TEXT("/Game/Core/Data/Items/") + AssetName);
		Item->ItemId = FName(ItemId);
		Item->DisplayName = FText::FromString(DisplayName);
		Item->Description = FText::FromString(Description);
		Item->Category = Category;
		Item->MaxStack = MaxStack;
		return Item;
	}

	UMeridianItemDefinition* MakeItemDef(const TCHAR* ItemId, EMeridianItemCategory Category, int32 MaxStack, const FMeridianDefFactory* Factory)
	{
		return MakeItemDef(ItemId, *ReadableTitle(ItemId), TEXT(""), Category, MaxStack, Factory);
	}

	UMeridianWorldDefinition* MakeWorldDef(FGameplayTag WorldId, int32 Chapter, const TCHAR* DisplayName, const TCHAR* MapPath,
		FGameplayTag ArrivalId, const TCHAR* LockedExplanation, const FMeridianDefFactory* Factory)
	{
		const FString AssetName = WorldId.ToString().Replace(TEXT("World."), TEXT("DA_World_")).Replace(TEXT("."), TEXT("_"));
		UMeridianWorldDefinition* World = SliceNewDef<UMeridianWorldDefinition>(Factory, TEXT("/Game/Core/Data/Worlds/") + AssetName);
		World->WorldId = WorldId;
		World->ChapterNumber = Chapter;
		World->DisplayName = FText::FromString(DisplayName);
		World->Map = TSoftObjectPtr<UWorld>(FSoftObjectPath(MapPath));
		World->DefaultArrivalPointId = ArrivalId;
		World->LockedExplanation = FText::FromString(LockedExplanation);
		return World;
	}

	FMeridianDialogueNode Line(const TCHAR* NodeId, const TCHAR* Text, const TCHAR* Next, const TCHAR* Speaker)
	{
		FMeridianDialogueNode Node;
		Node.NodeId = NodeId;
		Node.SpeakerId = Speaker ? FName(Speaker) : NAME_None;
		Node.Text = FText::FromString(Text);
		Node.NextNodeId = Next ? FName(Next) : NAME_None;
		return Node;
	}

	FMeridianDialogueChoice Choice(const TCHAR* ChoiceId, const TCHAR* Next)
	{
		FMeridianDialogueChoice Result;
		Result.ChoiceId = ChoiceId;
		Result.Text = FText::FromString(ChoiceId);
		Result.NextNodeId = Next ? FName(Next) : NAME_None;
		return Result;
	}

	/** A choice-flag condition: Narrative.ChoiceFlags[Key] == Value (bNegate: anything else, including unset). */
	FMeridianDialogueCondition ChoiceFlagIs(const TCHAR* Key, const TCHAR* Value, bool bNegate = false)
	{
		FMeridianDialogueCondition Condition;
		Condition.Type = EMeridianDialogueConditionType::ChoiceFlagEquals;
		Condition.Key = Key;
		Condition.FlagValue = Value;
		Condition.bNegate = bNegate;
		return Condition;
	}

	/** A dialogue answer that records Choice flag Key = Value, then goes to Next. */
	FMeridianDialogueChoice FlagChoice(const TCHAR* ChoiceId, const TCHAR* Text, const TCHAR* Key, const TCHAR* Value, const TCHAR* Next)
	{
		FMeridianDialogueChoice Result = Choice(ChoiceId, Next);
		Result.Text = FText::FromString(Text);
		FMeridianDialogueConsequence Flag;
		Flag.Type = EMeridianDialogueConsequenceType::SetChoiceFlag;
		Flag.Key = Key;
		Flag.FlagValue = Value;
		Result.Consequences = { Flag };
		return Result;
	}

	UMeridianDialogueDefinition* MakeKeeperIntro(const FMeridianDefFactory* Factory)
	{
		UMeridianDialogueDefinition* Dialogue = SliceNewDef<UMeridianDialogueDefinition>(Factory, TEXT("/Game/Core/Data/Dialogue/DA_Dialogue_W00_KeeperIntro"));
		Dialogue->DialogueId = TEXT("Dialogue.W00.KeeperIntro");
		Dialogue->WorldId = MeridianTags::World_W00_Meridian;
		Dialogue->StartNodeId = TEXT("Greeting");

		FMeridianDialogueChoice AskGates = Choice(TEXT("AskGates"), TEXT("GatesAnswer"));
		AskGates.Text = FText::FromString(TEXT("What are these gates?"));
		FMeridianDialogueConsequence Flag;
		Flag.Type = EMeridianDialogueConsequenceType::SetChoiceFlag;
		Flag.Key = TEXT("Choice.W00.KeeperFirstTopic");
		Flag.FlagValue = TEXT("Gates");
		FMeridianDialogueConsequence Trust;
		Trust.Type = EMeridianDialogueConsequenceType::AdjustRelationship;
		Trust.Key = TEXT("Character.StationKeeper");
		Trust.RelationshipDelta = 1;
		AskGates.Consequences = { Flag, Trust };

		FMeridianDialogueCondition Restored;
		Restored.Type = EMeridianDialogueConditionType::WorldStateBoolIs;
		Restored.Key = TEXT("Anchor_Echoes_Restored");
		Restored.bBoolValue = true;
		FMeridianDialogueConsequence Evidence;
		Evidence.Type = EMeridianDialogueConsequenceType::RecordEvidence;
		Evidence.Key = TEXT("Evidence.W00.KeeperArchiveAccount");
		// The archive topic: the Keeper's answer follows what the Wayfinder protected in Echoes (decision 0016 O1).
		// "AskArchive" is offered when no choice was recorded (a save from before the choice existed).
		auto ArchiveTopic = [&Restored, &Evidence](const TCHAR* ChoiceId, const TCHAR* Priority, const TCHAR* Next)
		{
			FMeridianDialogueChoice Result = Choice(ChoiceId, Next);
			Result.Text = FText::FromString(TEXT("The archive wing is open again."));
			Result.Conditions = { Restored };
			if (Priority)
			{
				Result.Conditions.Add(ChoiceFlagIs(TEXT("Choice.W01.ArchivePriority"), Priority));
			}
			else
			{
				for (const TCHAR* Value : { TEXT("Preserved"), TEXT("Extracted"), TEXT("Stabilized") })
				{
					Result.Conditions.Add(ChoiceFlagIs(TEXT("Choice.W01.ArchivePriority"), Value, /*bNegate*/ true));
				}
			}
			Result.Consequences = { Evidence };
			return Result;
		};
		// The House topic, once chapter 3 is done: the Keeper reacts to the memory-thread outcome (decision 0016 O3).
		auto HouseTopic = [](const TCHAR* ChoiceId, const TCHAR* Outcome, const TCHAR* Next)
		{
			FMeridianDialogueChoice Result = Choice(ChoiceId, Next);
			Result.Text = FText::FromString(TEXT("I went to the House."));
			FMeridianDialogueCondition Done;
			Done.Type = EMeridianDialogueConditionType::QuestStateIs;
			Done.Key = TEXT("Quest.W03.PlanBeneathThePlan");
			Done.QuestState = EMeridianQuestState::Completed;
			Result.Conditions = { Done, ChoiceFlagIs(TEXT("Choice.W03.MemoryThread"), Outcome) };
			return Result;
		};

		FMeridianDialogueChoice Leave = Choice(TEXT("Leave"));
		Leave.Text = FText::FromString(TEXT("Later."));

		FMeridianDialogueNode Question = Line(TEXT("Question"), TEXT("What do you want to know first?"));
		Question.Choices = { AskGates,
			ArchiveTopic(TEXT("AskArchivePreserved"), TEXT("Preserved"), TEXT("ArchivePreservedAnswer")),
			ArchiveTopic(TEXT("AskArchiveExtracted"), TEXT("Extracted"), TEXT("ArchiveExtractedAnswer")),
			ArchiveTopic(TEXT("AskArchiveStabilized"), TEXT("Stabilized"), TEXT("ArchiveStabilizedAnswer")),
			ArchiveTopic(TEXT("AskArchive"), nullptr, nullptr),
			HouseTopic(TEXT("AskHousePreserved"), TEXT("Preserved"), TEXT("HousePreservedAnswer")),
			HouseTopic(TEXT("AskHouseReleased"), TEXT("Released"), TEXT("HouseReleasedAnswer")),
			Leave };

		Dialogue->Nodes = {
			Line(TEXT("Greeting"), TEXT("You made it through. Few do."), TEXT("Question")),
			Question,
			Line(TEXT("GatesAnswer"), TEXT("Only one gate answers right now.")),
			Line(TEXT("ArchivePreservedAnswer"), TEXT("You left the records where they were written. Good. An archive carried away is only a souvenir.")),
			Line(TEXT("ArchiveExtractedAnswer"), TEXT("A star plate, here, in our own wing. People will come a long way to see it. I hope Echoes can spare it.")),
			Line(TEXT("ArchiveStabilizedAnswer"), TEXT("You saved the room instead of the things in it. That is a keeper's choice. The forest will be grateful.")),
			Line(TEXT("HousePreservedAnswer"), TEXT("And you left it remembering. Some places should. Just don't let it remember you too well.")),
			Line(TEXT("HouseReleasedAnswer"), TEXT("Then it is only a house now. Strange. I think I will miss the way it watched the gate."))
		};
		return Dialogue;
	}

	/**
	 * Chapter 1 outcome (decision 0016 O1; 01_Echoes_of_the_Forgotten.md "World-state outcomes"): taking the fragment
	 * sets the flooded archive moving again, and the Wayfinder protects one thing. Every answer completes the chapter.
	 */
	UMeridianDialogueDefinition* MakeArchiveChoice(const FMeridianDefFactory* Factory)
	{
		UMeridianDialogueDefinition* Dialogue = SliceNewDef<UMeridianDialogueDefinition>(Factory, TEXT("/Game/Core/Data/Dialogue/DA_Dialogue_W01_ArchiveChoice"));
		Dialogue->DialogueId = TEXT("Dialogue.W01.ArchiveChoice");
		Dialogue->WorldId = MeridianTags::World_W01_Echoes;
		Dialogue->StartNodeId = TEXT("Flood");
		auto Protect = [](const TCHAR* ChoiceId, const TCHAR* Text, const TCHAR* Value, const TCHAR* Next)
		{
			return FlagChoice(ChoiceId, Text, TEXT("Choice.W01.ArchivePriority"), Value, Next);
		};
		FMeridianDialogueNode Question = Line(TEXT("Question"), TEXT("There is time to protect one thing. What do you protect?"));
		Question.Choices = {
			Protect(TEXT("PreserveArchive"), TEXT("Seal the record vaults. The sequence stays where its people left it."), TEXT("Preserved"), TEXT("PreservedAnswer")),
			Protect(TEXT("ExtractArtifact"), TEXT("Take the star plate from the instrument. It will be safe in the Meridian."), TEXT("Extracted"), TEXT("ExtractedAnswer")),
			Protect(TEXT("StabilizeChamber"), TEXT("Shore up the flooded chamber, so the site itself survives."), TEXT("Stabilized"), TEXT("StabilizedAnswer")) };
		Dialogue->Nodes = {
			Line(TEXT("Flood"), TEXT("As the fragment comes free, the observatory shudders. Above you, water starts moving through the flooded archive again. The fragment was holding it back."), TEXT("Question")),
			Question,
			Line(TEXT("PreservedAnswer"), TEXT("The vault doors close on dry shelves. The records will wait here, as they were meant to.")),
			Line(TEXT("ExtractedAnswer"), TEXT("The star plate comes away in your hands, still cold from the deep. The Meridian's archive wing will keep it.")),
			Line(TEXT("StabilizedAnswer"), TEXT("Roots and stone take the weight, and the water settles. The archive is wet, but the chamber will stand."))
		};
		return Dialogue;
	}

	/**
	 * Chapter 2 outcome (decision 0016 O2; 02_Last_Signal.md "World-state outcomes"): the relay can carry the district's
	 * last power to the survivors or to the Meridian gate. The relay works either way; neither removes progression.
	 */
	UMeridianDialogueDefinition* MakeDistrictPower(const FMeridianDefFactory* Factory)
	{
		UMeridianDialogueDefinition* Dialogue = SliceNewDef<UMeridianDialogueDefinition>(Factory, TEXT("/Game/Core/Data/Dialogue/DA_Dialogue_W02_DistrictPower"));
		Dialogue->DialogueId = TEXT("Dialogue.W02.DistrictPower");
		Dialogue->WorldId = MeridianTags::World_W02_LastSignal;
		Dialogue->StartNodeId = TEXT("Greeting");
		const TCHAR* Engineer = TEXT("Character.SignalEngineer");
		auto Route = [](const TCHAR* ChoiceId, const TCHAR* Text, const TCHAR* Value, const TCHAR* Next)
		{
			return FlagChoice(ChoiceId, Text, TEXT("Choice.W02.DistrictPower"), Value, Next);
		};
		FMeridianDialogueNode Question = Line(TEXT("Question"),
			TEXT("Light the market for the people still living here, or send it all to the gate you came through. The relay runs either way. Your call."), nullptr, Engineer);
		Question.Choices = {
			Route(TEXT("PowerDistrict"), TEXT("Light the market. People live here."), TEXT("Survivors"), TEXT("SurvivorsAnswer")),
			Route(TEXT("RerouteToGate"), TEXT("Send it to the gate. The network needs it to hold."), TEXT("Gate"), TEXT("GateAnswer")) };
		Dialogue->Nodes = {
			Line(TEXT("Greeting"), TEXT("You woke the relay. I can hear it from the market. Listen: it can carry the district's last power one way, not both."), TEXT("Question"), Engineer),
			Question,
			Line(TEXT("SurvivorsAnswer"), TEXT("Lamps on the balconies, first time in a year. We'll keep this channel open for you."), nullptr, Engineer),
			Line(TEXT("GateAnswer"), TEXT("Dark again, then. Your gate will hold better for it. We'll manage. We always have."), nullptr, Engineer)
		};
		return Dialogue;
	}

	/**
	 * Chapter 3 outcome (decision 0016 O3; 03_The_House_That_Remembers.md: "memory can preserve, distort or imprison"):
	 * at the hidden plan, the occupant asks whether the House may keep its last memory.
	 */
	UMeridianDialogueDefinition* MakeMemoryThread(const FMeridianDefFactory* Factory)
	{
		UMeridianDialogueDefinition* Dialogue = SliceNewDef<UMeridianDialogueDefinition>(Factory, TEXT("/Game/Core/Data/Dialogue/DA_Dialogue_W03_MemoryThread"));
		Dialogue->DialogueId = TEXT("Dialogue.W03.MemoryThread");
		Dialogue->WorldId = MeridianTags::World_W03_House;
		Dialogue->StartNodeId = TEXT("Greeting");
		const TCHAR* Occupant = TEXT("Character.Occupant");
		auto Outcome = [](const TCHAR* ChoiceId, const TCHAR* Text, const TCHAR* Value, const TCHAR* Next)
		{
			return FlagChoice(ChoiceId, Text, TEXT("Choice.W03.MemoryThread"), Value, Next);
		};
		FMeridianDialogueNode Question = Line(TEXT("Question"), TEXT("It holds on to me because it is afraid to forget. Will you let it?"), nullptr, Occupant);
		Question.Choices = {
			Outcome(TEXT("PreserveMemory"), TEXT("The House should remember you. Let it keep the record."), TEXT("Preserved"), TEXT("PreservedAnswer")),
			Outcome(TEXT("ReleaseOccupant"), TEXT("You have been held long enough. Let it go."), TEXT("Released"), TEXT("ReleasedAnswer")) };
		Dialogue->Nodes = {
			Line(TEXT("Greeting"), TEXT("You found the plan they measured the rooms for. Then you know why the House never let me leave."), TEXT("Question"), Occupant),
			Question,
			Line(TEXT("PreservedAnswer"), TEXT("Then I will stay in the walls a while longer, and the rooms will keep their shape for me. Visit sometimes."), nullptr, Occupant),
			Line(TEXT("ReleasedAnswer"), TEXT("Listen. The clocks have stopped arguing. Thank you. Close the door gently on your way out."), nullptr, Occupant)
		};
		return Dialogue;
	}

	UMeridianAbilityDefinition* MakeMemoryVision(const FMeridianDefFactory* Factory)
	{
		UMeridianAbilityDefinition* Def = SliceNewDef<UMeridianAbilityDefinition>(Factory, TEXT("/Game/Core/Data/Abilities/DA_Ability_MemoryVision"));
		Def->AbilityId = MeridianTags::Ability_MemoryVision;
		Def->HomeWorldId = MeridianTags::World_W01_Echoes;
		Def->DisplayName = FText::FromString(TEXT("Memory Vision"));
		Def->Description = FText::FromString(TEXT("At a memory anchor, briefly see how this place looked in the past."));
		Def->Activation = EMeridianAbilityActivation::Timed;
		Def->ActiveDurationSeconds = 8.0f;
		Def->CooldownSeconds = 2.0f;
		Def->MaxCharges = 2;
		Def->ChargeRechargeSeconds = 0.0f;
		Def->bRequiresTarget = true;
		Def->RequiredTargetTags.AddTag(MeridianTags::AbilityTarget_MemoryAnchor);
		Def->UsableInWorlds.AddTag(MeridianTags::World_W01_Echoes);
		return Def;
	}

	FString SoundPath(const TCHAR* SoundName, const TCHAR* Folder)
	{
		return FString::Printf(TEXT("/Game/Core/Audio/%s/%s.%s"), Folder, SoundName, SoundName);
	}

	UMeridianDialogueDefinition* MakeMaraIntro(const FMeridianDefFactory* Factory)
	{
		UMeridianDialogueDefinition* Dialogue = SliceNewDef<UMeridianDialogueDefinition>(Factory, TEXT("/Game/Core/Data/Dialogue/DA_Dialogue_W06_MaraIntro"));
		Dialogue->DialogueId = TEXT("Dialogue.W06.MaraIntro");
		Dialogue->WorldId = MeridianTags::World_W06_LastTrain;
		Dialogue->StartNodeId = TEXT("Greeting");
		const TCHAR* Mara = TEXT("Character.Mara");
		auto Trust = [](int32 Value)
		{
			FMeridianDialogueConsequence Consequence;
			Consequence.Type = EMeridianDialogueConsequenceType::SetWorldState;
			Consequence.StateEffect.Key = TEXT("Train_Crew_Trust");
			Consequence.StateEffect.Type = EMeridianStateType::Int;
			Consequence.StateEffect.IntValue = Value;
			return Consequence;
		};
		FMeridianDialogueChoice Warmth = Choice(TEXT("OfferWarmth"), TEXT("WarmthAnswer"));
		Warmth.Text = FText::FromString(TEXT("There's a heated carriage. Come aboard, all of you."));
		FMeridianDialogueConsequence Bond;
		Bond.Type = EMeridianDialogueConsequenceType::AdjustRelationship;
		Bond.Key = Mara;
		Bond.RelationshipDelta = 1;
		Warmth.Consequences = { Trust(6), Bond };
		FMeridianDialogueChoice Skills = Choice(TEXT("AskSkills"), TEXT("SkillsAnswer"));
		Skills.Text = FText::FromString(TEXT("What can you do for the train?"));
		Skills.Consequences = { Trust(4) };
		FMeridianDialogueChoice Leave = Choice(TEXT("Leave"));
		Leave.Text = FText::FromString(TEXT("Wait here."));
		FMeridianDialogueNode Question = Line(TEXT("Question"), TEXT("Four of us left. We kept the signal box running."), nullptr, Mara);
		Question.Choices = { Warmth, Skills, Leave };
		Dialogue->Nodes = {
			Line(TEXT("Greeting"), TEXT("You came for the signal? It has been calling for weeks."), TEXT("Question"), Mara),
			Question,
			Line(TEXT("WarmthAnswer"), TEXT("Warm. I'd almost forgotten. We'll come."), nullptr, Mara),
			Line(TEXT("SkillsAnswer"), TEXT("I know every switch on this line. That's what you need, isn't it?"), nullptr, Mara)
		};
		return Dialogue;
	}

	UMeridianDialogueDefinition* MakeRouteChoice(const FMeridianDefFactory* Factory)
	{
		UMeridianDialogueDefinition* Dialogue = SliceNewDef<UMeridianDialogueDefinition>(Factory, TEXT("/Game/Core/Data/Dialogue/DA_Dialogue_W06_RouteChoice"));
		Dialogue->DialogueId = TEXT("Dialogue.W06.RouteChoice");
		Dialogue->WorldId = MeridianTags::World_W06_LastTrain;
		Dialogue->StartNodeId = TEXT("Map");
		const TCHAR* Mara = TEXT("Character.Mara");
		auto Route = [](const TCHAR* ChoiceId, const TCHAR* Text, const TCHAR* Value, const TCHAR* Next)
		{
			FMeridianDialogueChoice Result = Choice(ChoiceId, Next);
			Result.Text = FText::FromString(Text);
			FMeridianDialogueConsequence Flag;
			Flag.Type = EMeridianDialogueConsequenceType::SetChoiceFlag;
			Flag.Key = TEXT("Choice.W06.NextRoute");
			Flag.FlagValue = Value;
			Result.Consequences = { Flag };
			return Result;
		};
		FMeridianDialogueNode MapNode = Line(TEXT("Map"), TEXT("The points can hold one line for the next run. Which way?"), nullptr, Mara);
		MapNode.Choices = { Route(TEXT("FollowSignal"), TEXT("Follow the signal toward the floating sea."), TEXT("Signal"), TEXT("SignalAnswer")),
			Route(TEXT("FollowTracks"), TEXT("Follow the deep-time tracks."), TEXT("Tracks"), TEXT("TracksAnswer")) };
		Dialogue->Nodes = {
			MapNode,
			Line(TEXT("SignalAnswer"), TEXT("Then we run east, toward the sound that isn't there."), nullptr, Mara),
			Line(TEXT("TracksAnswer"), TEXT("Then we run south, where the prints get bigger."), nullptr, Mara)
		};
		return Dialogue;
	}

	UMeridianDialogueDefinition* MakeReflection(const FMeridianDefFactory* Factory)
	{
		UMeridianDialogueDefinition* Dialogue = SliceNewDef<UMeridianDialogueDefinition>(Factory, TEXT("/Game/Core/Data/Dialogue/DA_Dialogue_W07_Reflection"));
		Dialogue->DialogueId = TEXT("Dialogue.W07.Reflection");
		Dialogue->WorldId = MeridianTags::World_W07_Dreamwalker;
		Dialogue->StartNodeId = TEXT("Greeting");
		const TCHAR* Speaker = TEXT("Character.Reflection");
		auto Answer = [](const TCHAR* ChoiceId, const TCHAR* Text, const TCHAR* Value, const TCHAR* Next)
		{
			FMeridianDialogueChoice Result = Choice(ChoiceId, Next);
			Result.Text = FText::FromString(Text);
			FMeridianDialogueConsequence Flag;
			Flag.Type = EMeridianDialogueConsequenceType::SetChoiceFlag;
			Flag.Key = TEXT("Choice.W07.Reflection");
			Flag.FlagValue = Value;
			Result.Consequences = { Flag };
			return Result;
		};
		FMeridianDialogueNode Question = Line(TEXT("Question"), TEXT("Will you let me fade, now that you have the real memory?"), nullptr, Speaker);
		Question.Choices = { Answer(TEXT("KeepReflection"), TEXT("Stay. You are part of the memory too."), TEXT("Kept"), TEXT("KeptAnswer")),
			Answer(TEXT("ReleaseReflection"), TEXT("You can rest now."), TEXT("Released"), TEXT("ReleasedAnswer")) };
		Dialogue->Nodes = {
			Line(TEXT("Greeting"), TEXT("You found the original. Then you know what I am: the reflection it left behind."), TEXT("Question"), Speaker),
			Question,
			Line(TEXT("KeptAnswer"), TEXT("Then I will keep the door while you go on. Memories are not mistakes to be erased."), nullptr, Speaker),
			Line(TEXT("ReleasedAnswer"), TEXT("Thank you. Remember the Cartographer kindly. I was only ever their reflection."), nullptr, Speaker)
		};
		return Dialogue;
	}

	UMeridianDialogueDefinition* MakeConvergenceDecision(const FMeridianDefFactory* Factory)
	{
		UMeridianDialogueDefinition* Dialogue = SliceNewDef<UMeridianDialogueDefinition>(Factory, TEXT("/Game/Core/Data/Dialogue/DA_Dialogue_W00_Convergence"));
		Dialogue->DialogueId = TEXT("Dialogue.W00.Convergence");
		Dialogue->WorldId = MeridianTags::World_W00_Meridian;
		Dialogue->StartNodeId = TEXT("Greeting");
		auto Decide = [](const TCHAR* ChoiceId, const TCHAR* Text, const TCHAR* Value, const TCHAR* Next)
		{
			FMeridianDialogueChoice Result = Choice(ChoiceId, Next);
			Result.Text = FText::FromString(Text);
			FMeridianDialogueConsequence Set;
			Set.Type = EMeridianDialogueConsequenceType::SetWorldState;
			Set.StateEffect.Key = TEXT("Convergence_Choice");
			Set.StateEffect.Type = EMeridianStateType::Enum;
			Set.StateEffect.EnumValue = Value;
			Result.Consequences = { Set };
			return Result;
		};
		FMeridianDialogueChoice NotYet = Choice(TEXT("NotYet"));
		NotYet.Text = FText::FromString(TEXT("Not yet. I need to think."));
		FMeridianDialogueNode Question = Line(TEXT("Question"),
			TEXT("Whatever we choose, something is kept and something is given up. What should the Meridian become?"));
		Question.Choices = {
			Decide(TEXT("SeparatePaths"), TEXT("Let each world keep its own shape. Travel stays possible, but rare and careful."), TEXT("SeparatePaths"), TEXT("SeparateAnswer")),
			Decide(TEXT("SharedThreshold"), TEXT("Open a threshold between them, only where both sides agree."), TEXT("SharedThreshold"), TEXT("SharedAnswer")),
			Decide(TEXT("UnifiedControl"), TEXT("Hold the network steady from here, as the Cartographer planned."), TEXT("UnifiedControl"), TEXT("UnifiedAnswer")),
			NotYet };
		Dialogue->Nodes = {
			Line(TEXT("Greeting"), TEXT("Every gate is open at once. The worlds are leaning into each other, and the network will settle whichever way we push it."), TEXT("Question")),
			Question,
			Line(TEXT("SeparateAnswer"), TEXT("Then the gates go quiet, one by one. Safer. Lonelier. Commit it at the core when you are sure.")),
			Line(TEXT("SharedAnswer"), TEXT("A door both sides must agree to open. Slower, and it will need tending. Commit it at the core when you are sure.")),
			Line(TEXT("UnifiedAnswer"), TEXT("Stable, and ours to steer. Every world will feel our hand on the wheel. Commit it at the core when you are sure."))
		};
		return Dialogue;
	}

	UMeridianDialogueDefinition* MakeStationChoice(const FMeridianDefFactory* Factory)
	{
		UMeridianDialogueDefinition* Dialogue = SliceNewDef<UMeridianDialogueDefinition>(Factory, TEXT("/Game/Core/Data/Dialogue/DA_Dialogue_W08_StationChoice"));
		Dialogue->DialogueId = TEXT("Dialogue.W08.StationChoice");
		Dialogue->WorldId = MeridianTags::World_W08_Primeval;
		Dialogue->StartNodeId = TEXT("Greeting");
		const TCHAR* Speaker = TEXT("Character.Imre");
		auto Priority = [](const TCHAR* ChoiceId, const TCHAR* Text, const TCHAR* Value, const TCHAR* Next)
		{
			FMeridianDialogueChoice Result = Choice(ChoiceId, Next);
			Result.Text = FText::FromString(Text);
			FMeridianDialogueConsequence Flag;
			Flag.Type = EMeridianDialogueConsequenceType::SetChoiceFlag;
			Flag.Key = TEXT("Choice.W08.BasinPriority");
			Flag.FlagValue = Value;
			Result.Consequences = { Flag };
			return Result;
		};
		FMeridianDialogueNode Question = Line(TEXT("Question"),
			TEXT("The basin can't keep everything. The herds need their river, the nests need quiet, and the instrument in the ash field is still drawing power. What do we protect first?"),
			nullptr, Speaker);
		Question.Choices = { Priority(TEXT("ProtectNests"), TEXT("Cordon the nesting grounds. They come first."), TEXT("Nests"), TEXT("NestsAnswer")),
			Priority(TEXT("MoveStation"), TEXT("Move the station off the herd's route."), TEXT("Station"), TEXT("StationAnswer")),
			Priority(TEXT("RecoverInstrument"), TEXT("Recover the time instrument before it does more damage."), TEXT("Artifact"), TEXT("ArtifactAnswer")) };
		Dialogue->Nodes = {
			Line(TEXT("Greeting"), TEXT("You found the column, so you've seen the glass band. I've been alone with it for a long time."), TEXT("Question"), Speaker),
			Question,
			Line(TEXT("NestsAnswer"), TEXT("Then I'll stake the cordon tonight. The station stays noisy, but the nests stay quiet."), nullptr, Speaker),
			Line(TEXT("StationAnswer"), TEXT("We'll pack the tents and move up to the ridge. The herd can have its river back."), nullptr, Speaker),
			Line(TEXT("ArtifactAnswer"), TEXT("Bring it here and I'll shield it. Mind the ash field: that is the guardian's ground."), nullptr, Speaker)
		};
		return Dialogue;
	}

	UMeridianAbilityDefinition* MakeFieldStudy(const FMeridianDefFactory* Factory)
	{
		UMeridianAbilityDefinition* Def = SliceNewDef<UMeridianAbilityDefinition>(Factory, TEXT("/Game/Core/Data/Abilities/DA_Ability_FieldStudy"));
		Def->AbilityId = MeridianTags::Ability_FieldStudy;
		Def->HomeWorldId = MeridianTags::World_W08_Primeval;
		Def->DisplayName = FText::FromString(TEXT("Field Study"));
		Def->Description = FText::FromString(TEXT("Observe without intruding: record the animal you can see, or the call you hear, and keep the uncertainty honest."));
		Def->Activation = EMeridianAbilityActivation::Instant;
		Def->CooldownSeconds = 1.5f;
		Def->MaxCharges = 0;
		Def->bRequiresTarget = false;
		Def->UsableInWorlds.AddTag(MeridianTags::World_W08_Primeval);
		return Def;
	}

	UMeridianAbilityDefinition* MakeDreamRules(const FMeridianDefFactory* Factory)
	{
		UMeridianAbilityDefinition* Def = SliceNewDef<UMeridianAbilityDefinition>(Factory, TEXT("/Game/Core/Data/Abilities/DA_Ability_DreamRules"));
		Def->AbilityId = MeridianTags::Ability_DreamRules;
		Def->HomeWorldId = MeridianTags::World_W07_Dreamwalker;
		Def->DisplayName = FText::FromString(TEXT("Dream Rules"));
		Def->Description = FText::FromString(TEXT("Turn the local dream rule: gravity from a stable anchor, time at a time lens. Works only inside a rule field."));
		Def->Activation = EMeridianAbilityActivation::Instant;
		Def->CooldownSeconds = 0.75f;
		Def->MaxCharges = 0;
		Def->bRequiresTarget = false;
		Def->UsableInWorlds.AddTag(MeridianTags::World_W07_Dreamwalker);
		return Def;
	}

	UMeridianAbilityDefinition* MakeTrainCommand(const FMeridianDefFactory* Factory)
	{
		UMeridianAbilityDefinition* Def = SliceNewDef<UMeridianAbilityDefinition>(Factory, TEXT("/Game/Core/Data/Abilities/DA_Ability_TrainCommand"));
		Def->AbilityId = MeridianTags::Ability_TrainCommand;
		Def->HomeWorldId = MeridianTags::World_W06_LastTrain;
		Def->DisplayName = FText::FromString(TEXT("Train Command"));
		Def->Description = FText::FromString(TEXT("Switch the train's power plan: speed, light, heat or workshop capacity."));
		Def->Activation = EMeridianAbilityActivation::Instant;
		Def->CooldownSeconds = 0.5f;
		Def->MaxCharges = 0;
		Def->bRequiresTarget = false;
		Def->UsableInWorlds.AddTag(MeridianTags::World_W06_LastTrain);
		return Def;
	}

	UMeridianAbilityDefinition* MakeEchoPulse(const FMeridianDefFactory* Factory)
	{
		UMeridianAbilityDefinition* Def = SliceNewDef<UMeridianAbilityDefinition>(Factory, TEXT("/Game/Core/Data/Abilities/DA_Ability_EchoPulse"));
		Def->AbilityId = MeridianTags::Ability_EchoPulse;
		Def->HomeWorldId = MeridianTags::World_W05_DeepBlue;
		Def->DisplayName = FText::FromString(TEXT("Echo Pulse"));
		Def->Description = FText::FromString(TEXT("A directional sonar pulse: returns tell structure from creature from clutter, but never through walls."));
		Def->Activation = EMeridianAbilityActivation::Instant;
		Def->CooldownSeconds = 1.0f;
		Def->MaxCharges = 3;              // the visible energy cost
		Def->ChargeRechargeSeconds = 6.0f;
		Def->bRequiresTarget = false;
		Def->UsableInWorlds.AddTag(MeridianTags::World_W05_DeepBlue);
		return Def;
	}

	UMeridianAbilityDefinition* MakeFieldEcology(const FMeridianDefFactory* Factory)
	{
		UMeridianAbilityDefinition* Def = SliceNewDef<UMeridianAbilityDefinition>(Factory, TEXT("/Game/Core/Data/Abilities/DA_Ability_FieldEcology"));
		Def->AbilityId = MeridianTags::Ability_FieldEcology;
		Def->HomeWorldId = MeridianTags::World_W04_WildEarth;
		Def->DisplayName = FText::FromString(TEXT("Field Ecology"));
		Def->Description = FText::FromString(TEXT("Observe without disturbing: note the animal in your binoculars, or the call you hear, with an honest confidence."));
		Def->Activation = EMeridianAbilityActivation::Instant;
		Def->CooldownSeconds = 1.5f;
		Def->MaxCharges = 0;
		Def->bRequiresTarget = false;
		Def->UsableInWorlds.AddTag(MeridianTags::World_W04_WildEarth);
		return Def;
	}

	UMeridianAbilityDefinition* MakeSpatialEcho(const FMeridianDefFactory* Factory)
	{
		UMeridianAbilityDefinition* Def = SliceNewDef<UMeridianAbilityDefinition>(Factory, TEXT("/Game/Core/Data/Abilities/DA_Ability_SpatialEcho"));
		Def->AbilityId = MeridianTags::Ability_SpatialEcho;
		Def->HomeWorldId = MeridianTags::World_W03_House;
		Def->DisplayName = FText::FromString(TEXT("Spatial Echo"));
		Def->Description = FText::FromString(TEXT("Pulse the room's memory: hidden connections nearby show their outlines."));
		Def->Activation = EMeridianAbilityActivation::Instant;
		Def->CooldownSeconds = 4.0f;
		Def->MaxCharges = 0;
		Def->bRequiresTarget = false; // a pulse around the player, not aimed at an object
		Def->UsableInWorlds.AddTag(MeridianTags::World_W03_House);
		return Def;
	}

	UMeridianAbilityDefinition* MakeSignalHijack(const FMeridianDefFactory* Factory)
	{
		UMeridianAbilityDefinition* Def = SliceNewDef<UMeridianAbilityDefinition>(Factory, TEXT("/Game/Core/Data/Abilities/DA_Ability_SignalHijack"));
		Def->AbilityId = MeridianTags::Ability_SignalHijack;
		Def->HomeWorldId = MeridianTags::World_W02_LastSignal;
		Def->DisplayName = FText::FromString(TEXT("Signal Hijack"));
		Def->Description = FText::FromString(TEXT("Take over an exposed, powered network node for a short, bounded effect."));
		Def->Activation = EMeridianAbilityActivation::Instant;
		Def->CooldownSeconds = 2.0f;
		Def->MaxCharges = 0; // unlimited; the node's own duration and cooldown bound it
		Def->bRequiresTarget = true;
		Def->RequiredTargetTags.AddTag(MeridianTags::AbilityTarget_SignalNode);
		Def->UsableInWorlds.AddTag(MeridianTags::World_W02_LastSignal);
		return Def;
	}

	FMeridianAudioLayerDef Layer(const TCHAR* LayerId, EMeridianAudioBus Bus, const TCHAR* SoundName, float Volume)
	{
		FMeridianAudioLayerDef Def;
		Def.LayerId = LayerId;
		Def.Bus = Bus;
		Def.Sound = TSoftObjectPtr<USoundBase>(FSoftObjectPath(SoundPath(SoundName)));
		Def.Volume = Volume;
		return Def;
	}

	UMeridianAudioStateDefinition* MakeAudioState(const TCHAR* StateId, FGameplayTag WorldId, TArray<FMeridianAudioLayerDef> Layers,
		float FadeIn, float FadeOut, const FMeridianDefFactory* Factory)
	{
		const FString AssetName = FString(StateId).Replace(TEXT("Audio."), TEXT("DA_Audio_")).Replace(TEXT("."), TEXT("_"));
		UMeridianAudioStateDefinition* State = SliceNewDef<UMeridianAudioStateDefinition>(Factory, TEXT("/Game/Core/Audio/") + AssetName);
		State->AudioStateId = StateId;
		State->WorldId = WorldId;
		State->Layers = MoveTemp(Layers);
		State->FadeInSeconds = FadeIn;
		State->FadeOutSeconds = FadeOut;
		return State;
	}

	UMeridianAudioStateDefinition* MakeHubAudio(const FMeridianDefFactory* Factory)
	{
		return MakeAudioState(TEXT("Audio.W00.Concourse"), MeridianTags::World_W00_Meridian,
			{ Layer(TEXT("Bed"), EMeridianAudioBus::Ambience, TEXT("SW_HubBed"), 0.8f),
			  Layer(TEXT("Theme"), EMeridianAudioBus::Music, TEXT("SW_MeridianTheme"), 0.6f) }, 2.0f, 3.0f, Factory);
	}

	UMeridianAudioStateDefinition* MakeEchoesAudio(const FMeridianDefFactory* Factory)
	{
		return MakeAudioState(TEXT("Audio.W01.CanopyApproach"), MeridianTags::World_W01_Echoes,
			{ Layer(TEXT("Canopy"), EMeridianAudioBus::Ambience, TEXT("SW_CanopyBed"), 1.0f),
			  Layer(TEXT("Theme"), EMeridianAudioBus::Music, TEXT("SW_MeridianTheme"), 0.4f) }, 4.0f, 2.0f, Factory);
	}

	FMeridianSliceContent BuildSlice(const FMeridianDefFactory* Factory, bool bIncludeAudio)
	{
		const FGameplayTag W00 = MeridianTags::World_W00_Meridian;
		const FGameplayTag W01 = MeridianTags::World_W01_Echoes;
		FMeridianSliceContent S;

		S.Hub = MakeWorldDef(W00, 0, TEXT("The Meridian"), TEXT("/Game/Hub_Meridian/L_Meridian_Hub.L_Meridian_Hub"),
			MeridianTags::Arrival_Hub_Main, TEXT(""), Factory);
		S.Echoes = MakeWorldDef(W01, 1, TEXT("Echoes of the Forgotten"), TEXT("/Game/Worlds/W01_Echoes/L_W01_Echoes.L_W01_Echoes"),
			MeridianTags::Arrival_W01_CanopyApproach, TEXT("Restore power to the gate rotunda to open this gate."), Factory);
		S.LastSignal = MakeWorldDef(MeridianTags::World_W02_LastSignal, 2, TEXT("Last Signal"), TEXT("/Game/Worlds/W02_LastSignal/L_W02_LastSignal.L_W02_LastSignal"),
			MeridianTags::Arrival_W02_Entry, TEXT("The signal is too weak. Restore the first Anchor to stabilise this gate."), Factory);
		S.House = MakeWorldDef(MeridianTags::World_W03_House, 3, TEXT("The House That Remembers"), TEXT("/Game/Worlds/W03_House/L_W03_House.L_W03_House"),
			MeridianTags::Arrival_W03_Entry, TEXT("The gate shows a house, then nothing. The transit network must be restored first."), Factory);
		S.WildEarth = MakeWorldDef(MeridianTags::World_W04_WildEarth, 4, TEXT("Wild Earth"), TEXT("/Game/Worlds/W04_WildEarth/L_W04_WildEarth.L_W04_WildEarth"),
			MeridianTags::Arrival_W04_Entry, TEXT("Wind and birdsong through the gate, but no path yet. The House still holds a coordinate the gate needs."), Factory);
		S.DeepBlue = MakeWorldDef(MeridianTags::World_W05_DeepBlue, 5, TEXT("Project Deep Blue"), TEXT("/Game/Worlds/W05_DeepBlue/L_W05_DeepBlue.L_W05_DeepBlue"),
			MeridianTags::Arrival_W05_Entry, TEXT("Pressure frost on the gate's rim. It needs the migration data from Wild Earth to find the depth."), Factory);
		S.LastTrain = MakeWorldDef(MeridianTags::World_W06_LastTrain, 6, TEXT("The Last Train Home"), TEXT("/Game/Worlds/W06_LastTrain/L_W06_LastTrain.L_W06_LastTrain"),
			MeridianTags::Arrival_W06_Entry, TEXT("A whistle, very far away. The gate needs the deep signal's pattern to lock onto the line."), Factory);
		S.Dreamwalker = MakeWorldDef(MeridianTags::World_W07_Dreamwalker, 7, TEXT("Dreamwalker"), TEXT("/Game/Worlds/W07_Dreamwalker/L_W07_Dreamwalker.L_W07_Dreamwalker"),
			MeridianTags::Arrival_W07_Entry, TEXT("Through the gate, the floor is the sky. The train has not found the line there yet."), Factory);
		S.Primeval = MakeWorldDef(MeridianTags::World_W08_Primeval, 8, TEXT("Primeval: The Lost Kingdom"), TEXT("/Game/Worlds/W08_Primeval/L_W08_Primeval.L_W08_Primeval"),
			MeridianTags::Arrival_W08_Entry, TEXT("Warm air and the smell of ferns through the gate. It needs the Convergence map to find a world this old."), Factory);

		S.AnchorFragment = MakeItemDef(TEXT("Item.AnchorFragment.W01"), TEXT("Anchor Fragment"),
			TEXT("A shard of the Echoes Anchor, recovered from the observatory below the canopy city. It belongs in the Meridian."),
			EMeridianItemCategory::KeyCredential, 1, Factory);
		S.SurveyNotes = MakeItemDef(TEXT("Item.SurveyNotes.W01"), TEXT("Survey Notes"),
			TEXT("An expedition's field notes from Echoes, water-stained but readable: routes, sketches and a gate symbol."),
			EMeridianItemCategory::QuestEvidence, 1, Factory);
		S.PowerCell = MakeItemDef(TEXT("Item.PowerCell.W05"), TEXT("Ancient Power Cell"),
			TEXT("The power component from the hull of the ancients. It still hums against the hand."),
			EMeridianItemCategory::KeyCredential, 1, Factory);

		S.StationBetween = MakeQuestDef(TEXT("Quest.W00.StationBetween"), W00, EMeridianQuestCategory::Tutorial, {}, {
			Stage(TEXT("Arrival"), { Objective(TEXT("ReachConcourse")), Objective(TEXT("MeetStationKeeper")) }),
			Stage(TEXT("PowerPath"), { Objective(TEXT("InspectBrokenGate")), Objective(TEXT("RestorePowerPath")), Objective(TEXT("ReviewJournal"), true) }),
			Stage(TEXT("FirstGate"), { Objective(TEXT("ActivateEchoesGate")) }) }, Factory);

		S.RootsThroughStone = MakeQuestDef(TEXT("Quest.W01.RootsThroughStone"), W01, EMeridianQuestCategory::Main, { S.StationBetween->QuestId }, {
			Stage(TEXT("Approach"), { Objective(TEXT("ReachOuterTerrace")), Objective(TEXT("InspectExpeditionMarker"), true) }),
			Stage(TEXT("Entrance"), { Objective(TEXT("FindOuterEntrance")) }) }, Factory);
		S.RootsThroughStone->RewardAbilities.AddTag(MeridianTags::Ability_MemoryVision);

		S.FloodedArchive = MakeQuestDef(TEXT("Quest.W01.FloodedArchive"), W01, EMeridianQuestCategory::Main, { S.RootsThroughStone->QuestId }, {
			Stage(TEXT("Observe"), { Objective(TEXT("ObserveSealingMemory")), Objective(TEXT("ObserveWaterLevelMemory")) }),
			Stage(TEXT("Open"), { Objective(TEXT("OpenArchiveSeal")) }) }, Factory);
		S.FloodedArchive->RewardEvidenceIds = { TEXT("Evidence.W01.ArchiveSequence") };

		S.ObservatoryBelow = MakeQuestDef(TEXT("Quest.W01.ObservatoryBelow"), W01, EMeridianQuestCategory::Main, { S.FloodedArchive->QuestId }, {
			Stage(TEXT("Descend"), { Objective(TEXT("CrossRootGalleries")) }),
			Stage(TEXT("Align"), { Objective(TEXT("AlignInstrument")) }),
			Stage(TEXT("Recover"), { Objective(TEXT("RecoverAnchorFragment")) }) }, Factory);
		S.ObservatoryBelow->RewardItems = { { S.AnchorFragment, 1 } };

		S.ReturnToMeridian = MakeQuestDef(TEXT("Quest.W01.ReturnToMeridian"), W01, EMeridianQuestCategory::Main, { S.ObservatoryBelow->QuestId }, {
			Stage(TEXT("Return"), { Objective(TEXT("ReturnThroughGate")), Objective(TEXT("InstallAnchorFragment")) }) }, Factory);
		FMeridianStateEffect Restore;
		Restore.Key = TEXT("Anchor_Echoes_Restored");
		Restore.Type = EMeridianStateType::Bool;
		Restore.BoolValue = true;
		S.ReturnToMeridian->CompletionStateEffects = { Restore };
		S.ReturnToMeridian->UnlockHubRoomIds = { TEXT("Hub.ArchiveWing") };
		S.ReturnToMeridian->RewardEvidenceIds = { TEXT("Evidence.W01.LastSignalSymbol") };
		S.ReturnToMeridian->UnlockWorldIds.AddTag(MeridianTags::World_W02_LastSignal);

		S.MissingSurveyNotes = MakeQuestDef(TEXT("Quest.W01.MissingSurveyNotes"), W01, EMeridianQuestCategory::Side, { S.RootsThroughStone->QuestId }, {
			Stage(TEXT("Search"), { Objective(TEXT("FindSurveyCamp")), Objective(TEXT("RecoverSurveyNotes")) }) }, Factory);
		S.MissingSurveyNotes->RewardItems = { { S.SurveyNotes, 1 } };

		// Chapter 2 — Last Signal (Docs/Design/W02_LastSignal_Data.md)
		const FGameplayTag W02 = MeridianTags::World_W02_LastSignal;
		S.DistrictWithoutName = MakeQuestDef(TEXT("Quest.W02.DistrictWithoutName"), W02, EMeridianQuestCategory::Main, { S.ReturnToMeridian->QuestId }, {
			Stage(TEXT("Arrive"), { Objective(TEXT("ReachMarketCanyon")), Objective(TEXT("ReadPatrolNotice"), true) }),
			Stage(TEXT("Signal"), { Objective(TEXT("TraceRepeatingSignal")) }) }, Factory);
		S.DistrictWithoutName->RewardAbilities.AddTag(MeridianTags::Ability_SignalHijack);

		S.BlindTheWatchers = MakeQuestDef(TEXT("Quest.W02.BlindTheWatchers"), W02, EMeridianQuestCategory::Main, { S.DistrictWithoutName->QuestId }, {
			Stage(TEXT("Hijack"), { Objective(TEXT("HijackCamera")) }),
			Stage(TEXT("Route"), { Objective(TEXT("ReachServiceYard")) }) }, Factory);

		S.RelayTower = MakeQuestDef(TEXT("Quest.W02.RelayTower"), W02, EMeridianQuestCategory::Main, { S.BlindTheWatchers->QuestId }, {
			Stage(TEXT("Infiltrate"), { Objective(TEXT("EnterRelayTower")) }),
			Stage(TEXT("Recover"), { Objective(TEXT("RecoverNetworkRecording")) }) }, Factory);
		S.RelayTower->RewardEvidenceIds = { TEXT("Evidence.W02.NetworkRecording") };

		S.RouteThatShouldNotExist = MakeQuestDef(TEXT("Quest.W02.RouteThatShouldNotExist"), W02, EMeridianQuestCategory::Main, { S.RelayTower->QuestId }, {
			Stage(TEXT("Relay"), { Objective(TEXT("ActivateTransitRelay")) }),
			Stage(TEXT("Return"), { Objective(TEXT("ReturnThroughGate")), Objective(TEXT("RestoreTransitWing")) }) }, Factory);
		FMeridianStateEffect SignalRestored;
		SignalRestored.Key = TEXT("Anchor_LastSignal_Restored");
		SignalRestored.Type = EMeridianStateType::Bool;
		SignalRestored.BoolValue = true;
		S.RouteThatShouldNotExist->CompletionStateEffects = { SignalRestored };
		S.RouteThatShouldNotExist->UnlockHubRoomIds = { TEXT("Hub.TransitWing") };
		S.RouteThatShouldNotExist->RewardEvidenceIds = { TEXT("Evidence.W02.TrainRoute") };
		S.RouteThatShouldNotExist->UnlockWorldIds.AddTag(MeridianTags::World_W03_House);

		S.SurvivorSignal = MakeQuestDef(TEXT("Quest.W02.SurvivorSignal"), W02, EMeridianQuestCategory::Side, { S.DistrictWithoutName->QuestId }, {
			Stage(TEXT("Answer"), { Objective(TEXT("FindSurvivorBeacon")), Objective(TEXT("AnswerFromAntenna")) }) }, Factory);
		S.SurvivorSignal->RewardEvidenceIds = { TEXT("Evidence.W02.SurvivorLog") };

		// Chapter 3 — The House That Remembers (Docs/Design/W03_House_Data.md)
		const FGameplayTag W03 = MeridianTags::World_W03_House;
		S.TheInheritance = MakeQuestDef(TEXT("Quest.W03.TheInheritance"), W03, EMeridianQuestCategory::Main, { S.RouteThatShouldNotExist->QuestId }, {
			Stage(TEXT("Enter"), { Objective(TEXT("EnterFrontHall")), Objective(TEXT("InspectFloorPlan")) }),
			Stage(TEXT("Mismatch"), { Objective(TEXT("CompareWindowView")) }) }, Factory);
		S.TheInheritance->RewardAbilities.AddTag(MeridianTags::Ability_SpatialEcho);

		S.ThreeRoomsOneDoor = MakeQuestDef(TEXT("Quest.W03.ThreeRoomsOneDoor"), W03, EMeridianQuestCategory::Main, { S.TheInheritance->QuestId }, {
			Stage(TEXT("Clues"), { Objective(TEXT("ClueDrawingRoom")), Objective(TEXT("ClueDiningRoom")), Objective(TEXT("ClueLibrary")) }),
			Stage(TEXT("Door"), { Objective(TEXT("RevealHiddenDoor")), Objective(TEXT("OpenHiddenDoor")) }) }, Factory);

		S.MissingOccupant = MakeQuestDef(TEXT("Quest.W03.MissingOccupant"), W03, EMeridianQuestCategory::Main, { S.ThreeRoomsOneDoor->QuestId }, {
			Stage(TEXT("Reconstruct"), { Objective(TEXT("StopTheClock")), Objective(TEXT("StudyPhotograph")), Objective(TEXT("FindPersonalObject")) }) }, Factory);
		S.MissingOccupant->RewardEvidenceIds = { TEXT("Evidence.W03.OccupantRecord") };

		S.PlanBeneathThePlan = MakeQuestDef(TEXT("Quest.W03.PlanBeneathThePlan"), W03, EMeridianQuestCategory::Main, { S.MissingOccupant->QuestId }, {
			Stage(TEXT("Align"), { Objective(TEXT("AlignHiddenPlan")) }),
			Stage(TEXT("Return"), { Objective(TEXT("ReturnThroughGate")), Objective(TEXT("FileCoordinates")) }) }, Factory);
		FMeridianStateEffect ThreadResolved;
		ThreadResolved.Key = TEXT("House_MemoryThread_Resolved");
		ThreadResolved.Type = EMeridianStateType::Enum;
		ThreadResolved.EnumValue = TEXT("Resolved");
		S.PlanBeneathThePlan->CompletionStateEffects = { ThreadResolved };
		S.PlanBeneathThePlan->UnlockHubRoomIds = { TEXT("Hub.CrewQuarters") };
		S.PlanBeneathThePlan->RewardEvidenceIds = { TEXT("Evidence.W03.CoordinatePattern") };
		S.PlanBeneathThePlan->UnlockWorldIds.AddTag(MeridianTags::World_W04_WildEarth);

		S.RecordedMessages = MakeQuestDef(TEXT("Quest.W03.RecordedMessages"), W03, EMeridianQuestCategory::Side, { S.TheInheritance->QuestId }, {
			Stage(TEXT("Listen"), { Objective(TEXT("PlayDrawingRoomCylinder")), Objective(TEXT("PlayNurseryCylinder")) }) }, Factory);
		S.RecordedMessages->RewardEvidenceIds = { TEXT("Evidence.W03.RecordedVoices") };

		// Chapter 4 — Wild Earth (Docs/Design/W04_WildEarth_Data.md)
		const FGameplayTag W04 = MeridianTags::World_W04_WildEarth;
		S.BrokenCorridor = MakeQuestDef(TEXT("Quest.W04.BrokenCorridor"), W04, EMeridianQuestCategory::Main, { S.PlanBeneathThePlan->QuestId }, {
			Stage(TEXT("Arrive"), { Objective(TEXT("ReachForestEdge")), Objective(TEXT("ReadDeerTracks")) }),
			Stage(TEXT("Corridor"), { Objective(TEXT("InspectBlockage")) }) }, Factory);
		S.BrokenCorridor->RewardAbilities.AddTag(MeridianTags::Ability_FieldEcology);

		S.QuietWater = MakeQuestDef(TEXT("Quest.W04.QuietWater"), W04, EMeridianQuestCategory::Main, { S.BrokenCorridor->QuestId }, {
			Stage(TEXT("Observe"), { Objective(TEXT("ObserveHeron")), Objective(TEXT("SampleWater")) }),
			Stage(TEXT("Source"), { Objective(TEXT("CloseOutflowValve")) }) }, Factory);
		S.QuietWater->RewardEvidenceIds = { TEXT("Evidence.W04.WaterReport") };

		S.FieldStation = MakeQuestDef(TEXT("Quest.W04.FieldStation"), W04, EMeridianQuestCategory::Main, { S.QuietWater->QuestId }, {
			Stage(TEXT("Restore"), { Objective(TEXT("RestoreStationPower")), Objective(TEXT("PlaceCameraTrap")) }),
			Stage(TEXT("Chain"), { Objective(TEXT("ConfirmLynx")) }) }, Factory);
		S.FieldStation->RewardEvidenceIds = { TEXT("Evidence.W04.StationLog") };

		S.PatternInTracks = MakeQuestDef(TEXT("Quest.W04.PatternInTracks"), W04, EMeridianQuestCategory::Main, { S.FieldStation->QuestId }, {
			Stage(TEXT("Restore"), { Objective(TEXT("ClearCorridor")), Objective(TEXT("HerdCrossesCorridor")) }),
			Stage(TEXT("Compare"), { Objective(TEXT("CompareTrackCasts")) }),
			Stage(TEXT("Return"), { Objective(TEXT("ReturnThroughGate")), Objective(TEXT("ReportFindings")) }) }, Factory);
		FMeridianStateEffect CorridorRestored;
		CorridorRestored.Key = TEXT("WildEarth_Corridor_Status");
		CorridorRestored.Type = EMeridianStateType::Enum;
		CorridorRestored.EnumValue = TEXT("Restored");
		S.PatternInTracks->CompletionStateEffects = { CorridorRestored };
		S.PatternInTracks->UnlockHubRoomIds = { TEXT("Hub.ResearchLab") };
		S.PatternInTracks->RewardEvidenceIds = { TEXT("Evidence.W04.MigrationAnomaly") };
		S.PatternInTracks->UnlockWorldIds.AddTag(MeridianTags::World_W05_DeepBlue);

		S.InjuredCurlew = MakeQuestDef(TEXT("Quest.W04.InjuredCurlew"), W04, EMeridianQuestCategory::Side, { S.BrokenCorridor->QuestId }, {
			Stage(TEXT("Rescue"), { Objective(TEXT("FindInjuredBird")), Objective(TEXT("SplintWing")) }) }, Factory);
		S.InjuredCurlew->RewardEvidenceIds = { TEXT("Evidence.W04.RescueLog") };

		// Chapter 5 — Project Deep Blue (Docs/Design/W05_DeepBlue_Data.md)
		const FGameplayTag W05 = MeridianTags::World_W05_DeepBlue;
		S.DescentWindow = MakeQuestDef(TEXT("Quest.W05.DescentWindow"), W05, EMeridianQuestCategory::Main, { S.PatternInTracks->QuestId }, {
			Stage(TEXT("Prepare"), { Objective(TEXT("CheckSuit")), Objective(TEXT("ReachReefShelf")), Objective(TEXT("RefillAtAirBell")) }) }, Factory);
		S.DescentWindow->RewardAbilities.AddTag(MeridianTags::Ability_EchoPulse);

		S.SilentCity = MakeQuestDef(TEXT("Quest.W05.SilentCity"), W05, EMeridianQuestCategory::Main, { S.DescentWindow->QuestId }, {
			Stage(TEXT("Map"), { Objective(TEXT("PingNorthArch")), Objective(TEXT("PingSunkenGate")), Objective(TEXT("PingCanyonMouth")),
				Objective(TEXT("ObserveLanternRay")) }) }, Factory);

		S.HullOfTheAncients = MakeQuestDef(TEXT("Quest.W05.HullOfTheAncients"), W05, EMeridianQuestCategory::Main, { S.SilentCity->QuestId }, {
			Stage(TEXT("Descend"), { Objective(TEXT("RideTheSubmersible")), Objective(TEXT("RecoverPowerComponent")) }) }, Factory);
		S.HullOfTheAncients->RewardItems = { { S.PowerCell, 1 } };

		S.SignalBelow = MakeQuestDef(TEXT("Quest.W05.SignalBelow"), W05, EMeridianQuestCategory::Main, { S.HullOfTheAncients->QuestId }, {
			Stage(TEXT("Trace"), { Objective(TEXT("TraceTheSignal")) }),
			Stage(TEXT("Return"), { Objective(TEXT("ReturnThroughGate")), Objective(TEXT("InstallResonator")) }) }, Factory);
		FMeridianStateEffect StationRestored;
		StationRestored.Key = TEXT("DeepBlue_Station_Status");
		StationRestored.Type = EMeridianStateType::Enum;
		StationRestored.EnumValue = TEXT("Restored");
		S.SignalBelow->CompletionStateEffects = { StationRestored };
		S.SignalBelow->UnlockHubRoomIds = { TEXT("Hub.ObservationRing") };
		S.SignalBelow->RewardEvidenceIds = { TEXT("Evidence.W05.SignalPattern") };
		S.SignalBelow->UnlockWorldIds.AddTag(MeridianTags::World_W06_LastTrain);

		S.LostProbe = MakeQuestDef(TEXT("Quest.W05.LostProbe"), W05, EMeridianQuestCategory::Side, { S.DescentWindow->QuestId }, {
			Stage(TEXT("Recover"), { Objective(TEXT("FindProbe")), Objective(TEXT("RecoverProbe")) }) }, Factory);
		S.LostProbe->RewardEvidenceIds = { TEXT("Evidence.W05.ProbeLog") };

		// Optional ruin chamber (05_Project_Deep_Blue.md "optional ruin chambers"): a raised room only a swimmer can reach.
		S.RuinChamber = MakeQuestDef(TEXT("Quest.W05.RuinChamber"), W05, EMeridianQuestCategory::Side, { S.DescentWindow->QuestId }, {
			Stage(TEXT("Explore"), { Objective(TEXT("ReachUpperChamber")), Objective(TEXT("ReadChamberMural")) }) }, Factory);
		S.RuinChamber->RewardEvidenceIds = { TEXT("Evidence.W05.ChamberMural") };

		// Chapter 6 — The Last Train Home (Docs/Design/W06_LastTrain_Data.md)
		const FGameplayTag W06 = MeridianTags::World_W06_LastTrain;
		S.TheYard = MakeQuestDef(TEXT("Quest.W06.TheYard"), W06, EMeridianQuestCategory::Main, { S.SignalBelow->QuestId }, {
			Stage(TEXT("Yard"), { Objective(TEXT("EnterRailYard")), Objective(TEXT("InspectLocomotive")), Objective(TEXT("RestorePowerCore")) }) }, Factory);
		S.TheYard->RewardAbilities.AddTag(MeridianTags::Ability_TrainCommand);

		S.Passengers = MakeQuestDef(TEXT("Quest.W06.Passengers"), W06, EMeridianQuestCategory::Main, { S.TheYard->QuestId }, {
			Stage(TEXT("Depart"), { Objective(TEXT("DepartYard")) }),
			Stage(TEXT("Rescue"), { Objective(TEXT("FindSurvivors")), Objective(TEXT("TalkToMara")), Objective(TEXT("BringSurvivorsAboard")) }) }, Factory);

		S.BrokenInterchange = MakeQuestDef(TEXT("Quest.W06.BrokenInterchange"), W06, EMeridianQuestCategory::Main, { S.Passengers->QuestId }, {
			Stage(TEXT("Repair"), { Objective(TEXT("ReachJunction")), Objective(TEXT("RepairJunction")), Objective(TEXT("ThrowTheSwitch")) }) }, Factory);
		S.BrokenInterchange->RewardEvidenceIds = { TEXT("Evidence.W06.JunctionLog") };

		S.MovingSanctuary = MakeQuestDef(TEXT("Quest.W06.MovingSanctuary"), W06, EMeridianQuestCategory::Main, { S.BrokenInterchange->QuestId }, {
			Stage(TEXT("Lab"), { Objective(TEXT("InstallFieldLab")), Objective(TEXT("CommitRoute")) }),
			Stage(TEXT("Return"), { Objective(TEXT("ReturnThroughGate")), Objective(TEXT("DockTheTrain")) }) }, Factory);
		S.MovingSanctuary->UnlockHubRoomIds = { TEXT("Hub.RailPlatform") };
		S.MovingSanctuary->RewardEvidenceIds = { TEXT("Evidence.W06.RouteLedger") };
		S.MovingSanctuary->UnlockWorldIds.AddTag(MeridianTags::World_W07_Dreamwalker);

		S.StationCache = MakeQuestDef(TEXT("Quest.W06.StationCache"), W06, EMeridianQuestCategory::Side, { S.TheYard->QuestId }, {
			Stage(TEXT("Search"), { Objective(TEXT("FindStationCache")), Objective(TEXT("RecoverSupplies")) }) }, Factory);
		S.StationCache->RewardEvidenceIds = { TEXT("Evidence.W06.CacheManifest") };

		// Chapter 7 — Dreamwalker (Docs/Design/W07_Dreamwalker_Data.md)
		const FGameplayTag W07 = MeridianTags::World_W07_Dreamwalker;
		S.FloatingSea = MakeQuestDef(TEXT("Quest.W07.FloatingSea"), W07, EMeridianQuestCategory::Main, { S.MovingSanctuary->QuestId }, {
			Stage(TEXT("Learn"), { Objective(TEXT("EnterDreamSea")), Objective(TEXT("ReadTheRule")), Objective(TEXT("AttuneToAnchor")) }),
			Stage(TEXT("Turn"), { Objective(TEXT("TurnGravity")), Objective(TEXT("CrossTheSky")), Objective(TEXT("StabilizeArchipelago")) }) }, Factory);
		// The anchor pillar unlocks Dream Rules the moment the rule is taught (UnlockAbility); the quest lists it too, as its reward.
		S.FloatingSea->RewardAbilities.AddTag(MeridianTags::Ability_DreamRules);

		S.InvertedGarden = MakeQuestDef(TEXT("Quest.W07.InvertedGarden"), W07, EMeridianQuestCategory::Main, { S.FloatingSea->QuestId }, {
			Stage(TEXT("Garden"), { Objective(TEXT("EnterGarden")), Objective(TEXT("ReadTheLens")), Objective(TEXT("CrossTheVine")),
				Objective(TEXT("ReachInvertedGarden")), Objective(TEXT("OpenTheBloom")) }) }, Factory);
		S.InvertedGarden->RewardEvidenceIds = { TEXT("Evidence.W07.GardenMemory") };

		S.MirrorCity = MakeQuestDef(TEXT("Quest.W07.MirrorCity"), W07, EMeridianQuestCategory::Main, { S.InvertedGarden->QuestId }, {
			Stage(TEXT("Compare"), { Objective(TEXT("EnterMirrorCity")), Objective(TEXT("StudyLowerCity")), Objective(TEXT("StudyUpperCity")) }),
			Stage(TEXT("Claim"), { Objective(TEXT("ClaimTheOriginal")) }) }, Factory);
		S.MirrorCity->RewardEvidenceIds = { TEXT("Evidence.W07.CartographerMemory") };

		S.ConvergenceInterface = MakeQuestDef(TEXT("Quest.W07.ConvergenceInterface"), W07, EMeridianQuestCategory::Main, { S.MirrorCity->QuestId }, {
			Stage(TEXT("Cathedral"), { Objective(TEXT("EnterCathedral")), Objective(TEXT("ReachTheVault")), Objective(TEXT("CrossTheBell")) }),
			Stage(TEXT("Observatory"), { Objective(TEXT("ReadTheInterface")) }),
			Stage(TEXT("Return"), { Objective(TEXT("ReturnThroughGate")), Objective(TEXT("InstallInterface")) }) }, Factory);
		FMeridianStateEffect Mastery;
		Mastery.Key = TEXT("Dreamwalker_RuleMastery");
		Mastery.Type = EMeridianStateType::Enum;
		Mastery.EnumValue = TEXT("Mastered");
		S.ConvergenceInterface->CompletionStateEffects = { Mastery };
		S.ConvergenceInterface->UnlockHubRoomIds = { TEXT("Hub.NavigationGallery") };
		S.ConvergenceInterface->RewardEvidenceIds = { TEXT("Evidence.W07.ConvergencePlan") };
		S.ConvergenceInterface->UnlockWorldIds.AddTag(MeridianTags::World_W08_Primeval);

		S.SymbolicMemories = MakeQuestDef(TEXT("Quest.W07.SymbolicMemories"), W07, EMeridianQuestCategory::Side, { S.FloatingSea->QuestId }, {
			Stage(TEXT("Collect"), { Objective(TEXT("FindCompassMemory")), Objective(TEXT("FindMapMemory")) }) }, Factory);
		S.SymbolicMemories->RewardEvidenceIds = { TEXT("Evidence.W07.SymbolicMemories") };

		// The Turning Room (decision 0018 G1-G4): an optional challenge room with real gravity, and a time trial over it.
		S.TurningRoom = MakeQuestDef(TEXT("Quest.W07.TurningRoom"), W07, EMeridianQuestCategory::Side, { S.FloatingSea->QuestId }, {
			Stage(TEXT("Room"), { Objective(TEXT("CrossTheRoom")) }),
			Stage(TEXT("Trial"), { Objective(TEXT("BeatTheTrial")) }) }, Factory);
		S.TurningRoom->RewardEvidenceIds = { TEXT("Evidence.W07.TurningShard") };

		// Chapter 8 — Primeval: The Lost Kingdom (Docs/Design/W08_Primeval_Data.md)
		const FGameplayTag W08 = MeridianTags::World_W08_Primeval;
		S.BeforeTheMap = MakeQuestDef(TEXT("Quest.W08.BeforeTheMap"), W08, EMeridianQuestCategory::Main, { S.ConvergenceInterface->QuestId }, {
			Stage(TEXT("Signs"), { Objective(TEXT("EnterBasin")), Objective(TEXT("ReadTracks")), Objective(TEXT("ReadFeedingSign")) }),
			Stage(TEXT("Study"), { Objective(TEXT("OpenFieldKit")), Objective(TEXT("FileFirstDossier")) }) }, Factory);
		// The field kit unlocks Field Study when it is taught (UnlockAbility); the quest lists it too, as its reward.
		S.BeforeTheMap->RewardAbilities.AddTag(MeridianTags::Ability_FieldStudy);

		S.HerdsAtTheRiver = MakeQuestDef(TEXT("Quest.W08.HerdsAtTheRiver"), W08, EMeridianQuestCategory::Main, { S.BeforeTheMap->QuestId }, {
			Stage(TEXT("River"), { Objective(TEXT("ReachRiver")), Objective(TEXT("LogTheHerd")), Objective(TEXT("PlaceCameraTrap")),
				Objective(TEXT("PhotographTheCrossing")) }) }, Factory);
		S.HerdsAtTheRiver->RewardEvidenceIds = { TEXT("Evidence.W08.MigrationRoute") };

		S.BasinStation = MakeQuestDef(TEXT("Quest.W08.FieldStation"), W08, EMeridianQuestCategory::Main, { S.HerdsAtTheRiver->QuestId }, {
			Stage(TEXT("Station"), { Objective(TEXT("ReachStation")), Objective(TEXT("RecoverEquipment")), Objective(TEXT("StudyFossilRecord")),
				Objective(TEXT("CallTheResearcher")) }) }, Factory);
		S.BasinStation->RewardEvidenceIds = { TEXT("Evidence.W08.FossilAnomaly") };

		S.OldestAnchor = MakeQuestDef(TEXT("Quest.W08.OldestAnchor"), W08, EMeridianQuestCategory::Main, { S.BasinStation->QuestId }, {
			Stage(TEXT("Corridor"), { Objective(TEXT("EnterFossilCorridor")), Objective(TEXT("MapTheStrata")), Objective(TEXT("ReachTheOldestAnchor")),
				Objective(TEXT("RecoverAnchorCore")) }) }, Factory);
		S.OldestAnchor->RewardEvidenceIds = { TEXT("Evidence.W08.FirstFracture") };

		S.GuardianOfTheBasin = MakeQuestDef(TEXT("Quest.W08.GuardianOfTheBasin"), W08, EMeridianQuestCategory::Main, { S.OldestAnchor->QuestId }, {
			Stage(TEXT("Territory"), { Objective(TEXT("ReadTheTerritory")), Objective(TEXT("CrossTheTerritory")) }),
			Stage(TEXT("Return"), { Objective(TEXT("ReturnThroughGate")), Objective(TEXT("ArchiveTheBasin")) }) }, Factory);
		S.GuardianOfTheBasin->UnlockHubRoomIds = { TEXT("Hub.Workshop") };
		S.GuardianOfTheBasin->RewardEvidenceIds = { TEXT("Evidence.W08.BasinDossier") };

		S.ResearchDrone = MakeQuestDef(TEXT("Quest.W08.ResearchDrone"), W08, EMeridianQuestCategory::Side, { S.BeforeTheMap->QuestId }, {
			Stage(TEXT("Drone"), { Objective(TEXT("FindDrone")), Objective(TEXT("RecoverDroneLog")) }) }, Factory);
		S.ResearchDrone->RewardEvidenceIds = { TEXT("Evidence.W08.DroneLog") };

		// The basin roster (decision 0019; Dinosaur_Species_Bible.md): the sauropods, the armoured herbivore and the
		// river-edge theropod, each observed with Field Study from a respectful distance.
		S.BasinRoster = MakeQuestDef(TEXT("Quest.W08.BasinRoster"), W08, EMeridianQuestCategory::Side, { S.BeforeTheMap->QuestId }, {
			Stage(TEXT("Observe"), { Objective(TEXT("ObserveBrachiosaurus")), Objective(TEXT("ObserveStegosaurus")), Objective(TEXT("ObserveSpinosaurus")) }) }, Factory);
		S.BasinRoster->RewardEvidenceIds = { TEXT("Evidence.W08.BasinRoster") };

		// One more side mission per world, from each world's optional-content list (decision 0022; Docs/Design/W0N data docs).
		S.ArtifactProvenance = MakeQuestDef(TEXT("Quest.W01.ArtifactProvenance"), W01, EMeridianQuestCategory::Side, { S.RootsThroughStone->QuestId }, {
			Stage(TEXT("Provenance"), { Objective(TEXT("FindTheTablet")), Objective(TEXT("ReadItsPast")), Objective(TEXT("ReturnItToItsPlinth")) }) }, Factory);
		S.ArtifactProvenance->RewardEvidenceIds = { TEXT("Evidence.W01.TabletProvenance") };
		S.HiddenBroadcast = MakeQuestDef(TEXT("Quest.W02.HiddenBroadcast"), W02, EMeridianQuestCategory::Side, { S.DistrictWithoutName->QuestId }, {
			Stage(TEXT("Broadcast"), { Objective(TEXT("FindTheJunction")), Objective(TEXT("FindTheCodeCache")), Objective(TEXT("PlayTheBroadcast")) }) }, Factory);
		S.HiddenBroadcast->RewardEvidenceIds = { TEXT("Evidence.W02.HiddenBroadcast") };
		S.ObjectHistories = MakeQuestDef(TEXT("Quest.W03.ObjectHistories"), W03, EMeridianQuestCategory::Side, { S.TheInheritance->QuestId }, {
			Stage(TEXT("Histories"), { Objective(TEXT("TouchTheCoatStand")), Objective(TEXT("TouchTheReadingLamp")), Objective(TEXT("TouchTheSideboard")) }) }, Factory);
		S.ObjectHistories->RewardEvidenceIds = { TEXT("Evidence.W03.ObjectHistories") };
		S.NestSurvey = MakeQuestDef(TEXT("Quest.W04.NestSurvey"), W04, EMeridianQuestCategory::Side, { S.BrokenCorridor->QuestId }, {
			Stage(TEXT("Survey"), { Objective(TEXT("CountFromFirstStake")), Objective(TEXT("CountFromSecondStake")), Objective(TEXT("FileTheSurvey")) }) }, Factory);
		S.NestSurvey->RewardEvidenceIds = { TEXT("Evidence.W04.NestSurvey") };
		S.SpecimenLog = MakeQuestDef(TEXT("Quest.W05.SpecimenLog"), W05, EMeridianQuestCategory::Side, { S.DescentWindow->QuestId }, {
			Stage(TEXT("Specimens"), { Objective(TEXT("LogTheCoralFan")), Objective(TEXT("LogTheTubeWorms")), Objective(TEXT("FileTheSpecimenLog")) }) }, Factory);
		S.SpecimenLog->RewardEvidenceIds = { TEXT("Evidence.W05.SpecimenLog") };
		S.DriversLog = MakeQuestDef(TEXT("Quest.W06.DriversLog"), W06, EMeridianQuestCategory::Side, { S.Passengers->QuestId }, {
			Stage(TEXT("Logbook"), { Objective(TEXT("TalkToIlya")), Objective(TEXT("FindTheLogbook")), Objective(TEXT("GiveIlyaTheLogbook")) }) }, Factory);
		S.DriversLog->RewardEvidenceIds = { TEXT("Evidence.W06.DriversLog") };
		S.CartographerSketches = MakeQuestDef(TEXT("Quest.W07.CartographerSketches"), W07, EMeridianQuestCategory::Side, { S.MovingSanctuary->QuestId }, {
			Stage(TEXT("Sketches"), { Objective(TEXT("FindFirstSketch")), Objective(TEXT("FindSecondSketch")), Objective(TEXT("FindThirdSketch")) }) }, Factory);
		S.CartographerSketches->RewardEvidenceIds = { TEXT("Evidence.W07.CartographerSketches") };
		S.FossilMap = MakeQuestDef(TEXT("Quest.W08.FossilMap"), W08, EMeridianQuestCategory::Side, { S.BeforeTheMap->QuestId }, {
			Stage(TEXT("Outcrops"), { Objective(TEXT("MapFirstOutcrop")), Objective(TEXT("MapSecondOutcrop")), Objective(TEXT("MapThirdOutcrop")), Objective(TEXT("CompareTheLayers")) }) }, Factory);
		S.FossilMap->RewardEvidenceIds = { TEXT("Evidence.W08.FossilMap") };
		// The rest of the worlds' optional-content lists (decision 0024).
		S.ExpeditionCaches = MakeQuestDef(TEXT("Quest.W01.ExpeditionCaches"), W01, EMeridianQuestCategory::Side, { S.RootsThroughStone->QuestId }, {
			Stage(TEXT("Caches"), { Objective(TEXT("FindTheFirstCache")), Objective(TEXT("FindTheSecondCache")), Objective(TEXT("FindTheLastCache")) }) }, Factory);
		S.ExpeditionCaches->RewardEvidenceIds = { TEXT("Evidence.W01.AbsentTeam") };
		S.DroneSalvage = MakeQuestDef(TEXT("Quest.W02.DroneSalvage"), W02, EMeridianQuestCategory::Side, { S.DistrictWithoutName->QuestId }, {
			Stage(TEXT("Salvage"), { Objective(TEXT("SalvageTheMarketDrone")), Objective(TEXT("SalvageTheYardDrone")), Objective(TEXT("BuildTheRepeater")) }) }, Factory);
		S.DroneSalvage->RewardEvidenceIds = { TEXT("Evidence.W02.DroneSalvage") };
		S.ClockMechanism = MakeQuestDef(TEXT("Quest.W03.ClockMechanism"), W03, EMeridianQuestCategory::Side, { S.TheInheritance->QuestId }, {
			Stage(TEXT("Clock"), { Objective(TEXT("FindTheWindingKey")), Objective(TEXT("WindTheGalleryClock")) }) }, Factory);
		S.ClockMechanism->RewardEvidenceIds = { TEXT("Evidence.W03.ClockMechanism") };
		S.HabitatRestoration = MakeQuestDef(TEXT("Quest.W04.HabitatRestoration"), W04, EMeridianQuestCategory::Side, { S.BrokenCorridor->QuestId }, {
			Stage(TEXT("Restore"), { Objective(TEXT("PlantTheFirstSapling")), Objective(TEXT("PlantTheSecondSapling")), Objective(TEXT("LogTheRestoration")) }) }, Factory);
		S.HabitatRestoration->RewardEvidenceIds = { TEXT("Evidence.W04.HabitatRestoration") };
		S.SubmersibleRepair = MakeQuestDef(TEXT("Quest.W05.SubmersibleRepair"), W05, EMeridianQuestCategory::Side, { S.DescentWindow->QuestId }, {
			Stage(TEXT("Repair"), { Objective(TEXT("FindTheSpareDivePlane")), Objective(TEXT("FitTheDivePlane")) }) }, Factory);
		S.SubmersibleRepair->RewardEvidenceIds = { TEXT("Evidence.W05.SubmersibleRepair") };
		S.MaintenanceLog = MakeQuestDef(TEXT("Quest.W06.MaintenanceLog"), W06, EMeridianQuestCategory::Side, { S.TheYard->QuestId }, {
			Stage(TEXT("Maintenance"), { Objective(TEXT("InspectTheBrakeLine")), Objective(TEXT("ThawTheBrakeLine")) }) }, Factory);
		S.MaintenanceLog->RewardEvidenceIds = { TEXT("Evidence.W06.MaintenanceLog") };
		S.EnvironmentTracks = MakeQuestDef(TEXT("Quest.W08.EnvironmentTracks"), W08, EMeridianQuestCategory::Side, { S.BeforeTheMap->QuestId }, {
			Stage(TEXT("Tracks"), { Objective(TEXT("ReadTheFloodLine")), Objective(TEXT("ReadTheBurntFerns")), Objective(TEXT("ReadTheAshDrift")) }) }, Factory);
		S.EnvironmentTracks->RewardEvidenceIds = { TEXT("Evidence.W08.EnvironmentTracks") };
		// Finale — The Convergence (Docs/Design/Finale_Convergence_Data.md): in The Meridian, after chapters 7 and 8.
		S.Convergence = MakeQuestDef(TEXT("Quest.W00.Convergence"), W00, EMeridianQuestCategory::Main,
			{ S.ConvergenceInterface->QuestId, S.GuardianOfTheBasin->QuestId }, {
			Stage(TEXT("Overlap"), { Objective(TEXT("SeeTheOverlap")) }),
			Stage(TEXT("Decide"), { Objective(TEXT("OpenTheConvergence")), Objective(TEXT("CommitTheChoice")) }) }, Factory);

		S.MemoryVision = MakeMemoryVision(Factory);
		S.SignalHijack = MakeSignalHijack(Factory);
		S.SpatialEcho = MakeSpatialEcho(Factory);
		S.FieldEcology = MakeFieldEcology(Factory);
		S.EchoPulse = MakeEchoPulse(Factory);
		S.TrainCommand = MakeTrainCommand(Factory);
		S.DreamRules = MakeDreamRules(Factory);
		S.FieldStudy = MakeFieldStudy(Factory);
		S.KeeperIntro = MakeKeeperIntro(Factory);
		S.MaraIntro = MakeMaraIntro(Factory);
		S.RouteChoice = MakeRouteChoice(Factory);
		S.Reflection = MakeReflection(Factory);
		S.StationChoice = MakeStationChoice(Factory);
		S.ConvergenceDecision = MakeConvergenceDecision(Factory);
		S.ArchiveChoice = MakeArchiveChoice(Factory);
		S.DistrictPower = MakeDistrictPower(Factory);
		S.MemoryThread = MakeMemoryThread(Factory);
		for (UMeridianAbilityDefinition* Ability : { S.MemoryVision, S.SignalHijack, S.SpatialEcho, S.FieldEcology, S.EchoPulse, S.TrainCommand, S.DreamRules, S.FieldStudy })
		{
			Ability->ActivateSound.Reset();
			Ability->FailSound.Reset();
		}
		if (bIncludeAudio)
		{
			S.HubAudio = MakeHubAudio(Factory);
			S.EchoesAudio = MakeEchoesAudio(Factory);
			// Last Signal: rain under the shared theme. Detection adds the tension pulse and lowers the theme (never
			// stopping it, so it does not restart after the escape: 02_Last_Signal.md "adds a rhythmic tension layer").
			S.LastSignalAudio = MakeAudioState(TEXT("Audio.W02.TransitUnderpass"), W02,
				{ Layer(TEXT("Rain"), EMeridianAudioBus::Ambience, TEXT("SW_RainBed"), 0.9f),
				  Layer(TEXT("Theme"), EMeridianAudioBus::Music, TEXT("SW_MeridianTheme"), 0.3f) }, 3.0f, 2.0f, Factory);
			S.LastSignalAudio->Layers[0].Sound = TSoftObjectPtr<USoundBase>(FSoftObjectPath(SoundPath(TEXT("SW_RainBed"), TEXT("W02"))));
			S.LastSignalAudio->AlertStateId = TEXT("Audio.W02.Alert");
			S.LastSignalAlertAudio = MakeAudioState(TEXT("Audio.W02.Alert"), W02,
				{ Layer(TEXT("Rain"), EMeridianAudioBus::Ambience, TEXT("SW_RainBed"), 0.9f),
				  Layer(TEXT("Theme"), EMeridianAudioBus::Music, TEXT("SW_MeridianTheme"), 0.12f),
				  Layer(TEXT("Tension"), EMeridianAudioBus::Music, TEXT("SW_TensionPulse"), 0.7f) }, 0.8f, 2.5f, Factory);
			S.LastSignalAlertAudio->Layers[0].Sound = S.LastSignalAudio->Layers[0].Sound;
			S.LastSignalAlertAudio->Layers[2].Sound = TSoftObjectPtr<USoundBase>(FSoftObjectPath(SoundPath(TEXT("SW_TensionPulse"), TEXT("W02"))));
			S.LastSignalAlertAudio->bWorldDefault = false;
			S.SignalHijack->ActivateSound = TSoftObjectPtr<USoundBase>(FSoftObjectPath(SoundPath(TEXT("SW_SignalHijack"), TEXT("Abilities"))));
			S.SignalHijack->FailSound = TSoftObjectPtr<USoundBase>(FSoftObjectPath(SoundPath(TEXT("SW_Ability_Fail"), TEXT("Abilities"))));
			// The House: room tone under a barely-there theme; the presence adds a heartbeat (no constant horror drone).
			S.HouseAudio = MakeAudioState(TEXT("Audio.W03.FrontHall"), W03,
				{ Layer(TEXT("Room"), EMeridianAudioBus::Ambience, TEXT("SW_HouseTone"), 1.0f),
				  Layer(TEXT("Theme"), EMeridianAudioBus::Music, TEXT("SW_MeridianTheme"), 0.1f) }, 3.0f, 2.0f, Factory);
			S.HouseAudio->Layers[0].Sound = TSoftObjectPtr<USoundBase>(FSoftObjectPath(SoundPath(TEXT("SW_HouseTone"), TEXT("W03"))));
			S.HouseAudio->AlertStateId = TEXT("Audio.W03.Pressure");
			S.HousePressureAudio = MakeAudioState(TEXT("Audio.W03.Pressure"), W03,
				{ Layer(TEXT("Room"), EMeridianAudioBus::Ambience, TEXT("SW_HouseTone"), 0.8f),
				  Layer(TEXT("Theme"), EMeridianAudioBus::Music, TEXT("SW_MeridianTheme"), 0.05f),
				  Layer(TEXT("Dread"), EMeridianAudioBus::Music, TEXT("SW_HouseDread"), 0.8f) }, 1.0f, 3.0f, Factory);
			S.HousePressureAudio->Layers[0].Sound = S.HouseAudio->Layers[0].Sound;
			S.HousePressureAudio->Layers[2].Sound = TSoftObjectPtr<USoundBase>(FSoftObjectPath(SoundPath(TEXT("SW_HouseDread"), TEXT("W03"))));
			S.HousePressureAudio->bWorldDefault = false;
			S.SpatialEcho->ActivateSound = TSoftObjectPtr<USoundBase>(FSoftObjectPath(SoundPath(TEXT("SW_SpatialEcho"), TEXT("Abilities"))));
			S.SpatialEcho->FailSound = TSoftObjectPtr<USoundBase>(FSoftObjectPath(SoundPath(TEXT("SW_Ability_Fail"), TEXT("Abilities"))));
			// Wild Earth: the forest bed under the theme (no alert variant: animals are not a threat system).
			S.WildEarthAudio = MakeAudioState(TEXT("Audio.W04.ForestEdge"), W04,
				{ Layer(TEXT("Forest"), EMeridianAudioBus::Ambience, TEXT("SW_ForestBed"), 1.0f),
				  Layer(TEXT("Theme"), EMeridianAudioBus::Music, TEXT("SW_MeridianTheme"), 0.35f) }, 4.0f, 2.0f, Factory);
			S.WildEarthAudio->Layers[0].Sound = TSoftObjectPtr<USoundBase>(FSoftObjectPath(SoundPath(TEXT("SW_ForestBed"), TEXT("W04"))));
			S.FieldEcology->ActivateSound = TSoftObjectPtr<USoundBase>(FSoftObjectPath(SoundPath(TEXT("SW_FieldEcology"), TEXT("Abilities"))));
			S.FieldEcology->FailSound = TSoftObjectPtr<USoundBase>(FSoftObjectPath(SoundPath(TEXT("SW_Ability_Fail"), TEXT("Abilities"))));
			// Deep Blue: the dock above water; under water a low-passed bed and a quieter theme (never restarting).
			S.DeepBlueAudio = MakeAudioState(TEXT("Audio.W05.Dock"), W05,
				{ Layer(TEXT("Dock"), EMeridianAudioBus::Ambience, TEXT("SW_DockBed"), 1.0f),
				  Layer(TEXT("Theme"), EMeridianAudioBus::Music, TEXT("SW_MeridianTheme"), 0.35f) }, 3.0f, 2.0f, Factory);
			S.DeepBlueAudio->Layers[0].Sound = TSoftObjectPtr<USoundBase>(FSoftObjectPath(SoundPath(TEXT("SW_DockBed"), TEXT("W05"))));
			S.UnderwaterAudio = MakeAudioState(TEXT("Audio.W05.Underwater"), W05,
				{ Layer(TEXT("Underwater"), EMeridianAudioBus::Ambience, TEXT("SW_UnderwaterBed"), 1.0f),
				  Layer(TEXT("Theme"), EMeridianAudioBus::Music, TEXT("SW_MeridianTheme"), 0.18f) }, 1.5f, 1.5f, Factory);
			S.UnderwaterAudio->Layers[0].Sound = TSoftObjectPtr<USoundBase>(FSoftObjectPath(SoundPath(TEXT("SW_UnderwaterBed"), TEXT("W05"))));
			S.UnderwaterAudio->bWorldDefault = false;
			S.EchoPulse->ActivateSound = TSoftObjectPtr<USoundBase>(FSoftObjectPath(SoundPath(TEXT("SW_EchoPulse"), TEXT("Abilities"))));
			S.EchoPulse->FailSound = TSoftObjectPtr<USoundBase>(FSoftObjectPath(SoundPath(TEXT("SW_Ability_Fail"), TEXT("Abilities"))));
			// The Last Train: the snowy yard under the theme.
			S.LastTrainAudio = MakeAudioState(TEXT("Audio.W06.RailYard"), W06,
				{ Layer(TEXT("Yard"), EMeridianAudioBus::Ambience, TEXT("SW_YardBed"), 1.0f),
				  Layer(TEXT("Theme"), EMeridianAudioBus::Music, TEXT("SW_MeridianTheme"), 0.35f) }, 3.0f, 2.0f, Factory);
			S.LastTrainAudio->Layers[0].Sound = TSoftObjectPtr<USoundBase>(FSoftObjectPath(SoundPath(TEXT("SW_YardBed"), TEXT("W06"))));
			S.TrainCommand->ActivateSound = TSoftObjectPtr<USoundBase>(FSoftObjectPath(SoundPath(TEXT("SW_TrainCommand"), TEXT("Abilities"))));
			// Dreamwalker: an airy tonal bed under the theme. Dream Rules has no single cue: each rule's anchor plays its own.
			S.DreamwalkerAudio = MakeAudioState(TEXT("Audio.W07.FloatingSea"), W07,
				{ Layer(TEXT("Dream"), EMeridianAudioBus::Ambience, TEXT("SW_DreamBed"), 1.0f),
				  Layer(TEXT("Theme"), EMeridianAudioBus::Music, TEXT("SW_MeridianTheme"), 0.35f) }, 4.0f, 2.0f, Factory);
			S.DreamwalkerAudio->Layers[0].Sound = TSoftObjectPtr<USoundBase>(FSoftObjectPath(SoundPath(TEXT("SW_DreamBed"), TEXT("W07"))));
			S.DreamRules->FailSound = TSoftObjectPtr<USoundBase>(FSoftObjectPath(SoundPath(TEXT("SW_Ability_Fail"), TEXT("Abilities"))));
			// Primeval: the floodplain bed under the theme (the guardian is heard through its footfalls, not a music sting).
			S.PrimevalAudio = MakeAudioState(TEXT("Audio.W08.Floodplain"), W08,
				{ Layer(TEXT("Basin"), EMeridianAudioBus::Ambience, TEXT("SW_BasinBed"), 1.0f),
				  Layer(TEXT("Theme"), EMeridianAudioBus::Music, TEXT("SW_MeridianTheme"), 0.3f) }, 4.0f, 2.0f, Factory);
			S.PrimevalAudio->Layers[0].Sound = TSoftObjectPtr<USoundBase>(FSoftObjectPath(SoundPath(TEXT("SW_BasinBed"), TEXT("W08"))));
			S.FieldStudy->ActivateSound = TSoftObjectPtr<USoundBase>(FSoftObjectPath(SoundPath(TEXT("SW_FieldStudy"), TEXT("Abilities"))));
			S.FieldStudy->FailSound = TSoftObjectPtr<USoundBase>(FSoftObjectPath(SoundPath(TEXT("SW_Ability_Fail"), TEXT("Abilities"))));
			// Generated placeholder cues (Tools/Audio/generate_placeholder_audio.py, decision 0004).
			S.MemoryVision->ActivateSound = TSoftObjectPtr<USoundBase>(FSoftObjectPath(TEXT("/Game/Core/Audio/Abilities/SW_MemoryVision_Activate.SW_MemoryVision_Activate")));
			S.MemoryVision->FailSound = TSoftObjectPtr<USoundBase>(FSoftObjectPath(TEXT("/Game/Core/Audio/Abilities/SW_Ability_Fail.SW_Ability_Fail")));
		}
		return S;
	}
}

#endif // WITH_EDITOR || WITH_DEV_AUTOMATION_TESTS
