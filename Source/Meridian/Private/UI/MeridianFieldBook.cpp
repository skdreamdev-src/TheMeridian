#include "UI/MeridianFieldBook.h"
#include "Algo/AllOf.h"
#include "Core/MeridianGameplayTags.h"
#include "Core/MeridianProfileAccess.h"
#include "Dialogue/MeridianDialogueDefinition.h"
#include "Ecology/MeridianEcologyTypes.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Game/MeridianArrivalPoint.h"
#include "Game/MeridianCharacter.h"
#include "Game/MeridianGameplayActions.h"
#include "Game/MeridianInteractableActor.h"
#include "Game/MeridianObjectiveVolume.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Inventory/MeridianInventoryComponent.h"
#include "Inventory/MeridianInventoryTypes.h"
#include "Meridian.h"
#include "Quest/MeridianQuestSubsystem.h"
#include "Save/MeridianSaveTypes.h"
#include "Train/MeridianTrainActors.h"
#include "World/MeridianWorldDefinition.h"
#include "World/MeridianWorldStateTypes.h"

namespace MeridianFieldBook
{
	namespace
	{
		struct FTextPair
		{
			const TCHAR* Title;
			const TCHAR* Detail;
		};

		/** Every clue the campaign grants, in words (titles and one sentence each, from the clue's own scene). */
		const TMap<FName, FTextPair>& EvidenceTable()
		{
			static const TMap<FName, FTextPair> Table = {
				{ TEXT("Evidence.W00.KeeperArchiveAccount"), { TEXT("The Keeper's Account"), TEXT("What the Station Keeper remembers of the archive wing, told once the Echoes Anchor was back in place.") } },
				{ TEXT("Evidence.W01.ArchiveSequence"), { TEXT("Archive Sequence"), TEXT("Two memories in the right order: the archive was sealed first, and the water rose after.") } },
				{ TEXT("Evidence.W01.LastSignalSymbol"), { TEXT("The Last Signal Symbol"), TEXT("A mark in the restored archive wing that matches the emergency signal repeating from Last Signal.") } },
				{ TEXT("Evidence.W02.NetworkRecording"), { TEXT("Network Recording"), TEXT("A recording from the relay tower: the city's network was told to forget a whole district.") } },
				{ TEXT("Evidence.W02.TrainRoute"), { TEXT("A Route That Should Not Exist"), TEXT("The transit relay shows a train line that no current map has, running to an old railway.") } },
				{ TEXT("Evidence.W02.SurvivorLog"), { TEXT("Survivor Log"), TEXT("The log of whoever kept the distress beacon running, answered from the rooftop antenna.") } },
				{ TEXT("Evidence.W03.FloorPlan"), { TEXT("The Floor Plan"), TEXT("The plan shows six rooms. Someone pencilled a seventh, then rubbed it out.") } },
				{ TEXT("Evidence.W03.PortraitGap"), { TEXT("A Gap in the Portraits"), TEXT("A family of four, in a frame made for five.") } },
				{ TEXT("Evidence.W03.FifthPlace"), { TEXT("The Fifth Place"), TEXT("Five places set at the table, and one chair faces the library wall.") } },
				{ TEXT("Evidence.W03.LedgerPage"), { TEXT("Ledger Page"), TEXT("A cut-out page whose stub lists an east room with linen, toys and a clock. The library has no east room.") } },
				{ TEXT("Evidence.W03.OccupantRecord"), { TEXT("The Missing Occupant"), TEXT("The stopped clock, the photograph and a personal object agree on who lived in the hidden room.") } },
				{ TEXT("Evidence.W03.CoordinatePattern"), { TEXT("Coordinate Pattern"), TEXT("Coordinates under the house's plan that point toward the old railway network.") } },
				{ TEXT("Evidence.W03.RecordedVoices"), { TEXT("Recorded Voices"), TEXT("Two wax cylinders: the family's voices from the drawing room and the nursery.") } },
				{ TEXT("Evidence.W04.WaterReport"), { TEXT("Water Report"), TEXT("The marsh's trouble traced to an open outflow valve, now closed.") } },
				{ TEXT("Evidence.W04.StationLog"), { TEXT("Station Log"), TEXT("The field station's camera trap confirms a lynx using the corridor.") } },
				{ TEXT("Evidence.W04.ThreeToedPrint"), { TEXT("Three-Toed Print"), TEXT("Among the deer casts, one print has three toes and no business being in this forest.") } },
				{ TEXT("Evidence.W04.MigrationAnomaly"), { TEXT("Migration Anomaly"), TEXT("The restored herd route bends around something that is not there: a pattern older than this world's animals.") } },
				{ TEXT("Evidence.W04.RescueLog"), { TEXT("Rescue Log"), TEXT("The curlew's splinted wing, and where it limped back into the reeds.") } },
				{ TEXT("Evidence.W05.ProbeLog"), { TEXT("Probe Log"), TEXT("The lost probe's log ends mid-sentence: 'the current is running uphill'.") } },
				{ TEXT("Evidence.W05.ChamberMural"), { TEXT("Chamber Mural"), TEXT("The city sinking, and above it a ring of lit gates exactly like the Meridian's.") } },
				{ TEXT("Evidence.W05.SignalPattern"), { TEXT("Signal Pattern"), TEXT("An energy signature below the city: the same one the Meridian's gates carry.") } },
				{ TEXT("Evidence.W06.JunctionLog"), { TEXT("Junction Log"), TEXT("How the broken interchange was set, using the House's coordinates and Last Signal's route.") } },
				{ TEXT("Evidence.W06.CacheManifest"), { TEXT("Cache Manifest"), TEXT("A station cache's list of supplies, now aboard the train.") } },
				{ TEXT("Evidence.W06.RouteLedger"), { TEXT("Route Ledger"), TEXT("The lines the train has run and the one it will run next: the train is a moving base now.") } },
				{ TEXT("Evidence.W07.GardenMemory"), { TEXT("Garden Memory"), TEXT("A memory the inverted garden kept, opened in its bloom.") } },
				{ TEXT("Evidence.W07.CartographerMemory"), { TEXT("The Cartographer's Memory"), TEXT("The original memory, claimed in the Mirror City: the Cartographer's study, where the compass names west as north.") } },
				{ TEXT("Evidence.W07.ConvergencePlan"), { TEXT("Convergence Plan"), TEXT("Eight worlds held apart by eight Anchors, and every fracture running back to the Convergence Attempt. Beneath it, an older crack.") } },
				{ TEXT("Evidence.W07.SymbolicMemories"), { TEXT("Symbolic Memories"), TEXT("A compass and a map, kept by the dream as symbols.") } },
				{ TEXT("Evidence.W07.TurningShard"), { TEXT("Turning Shard"), TEXT("A shard from the Turning Room, carried out across its walls and ceiling.") } },
				{ TEXT("Evidence.W08.MigrationRoute"), { TEXT("Migration Route"), TEXT("The herd's river crossing, logged and photographed without turning it.") } },
				{ TEXT("Evidence.W08.FossilAnomaly"), { TEXT("Fossil Anomaly"), TEXT("The station's fossil record has a gap that should not exist.") } },
				{ TEXT("Evidence.W08.FirstFracture"), { TEXT("The First Fracture"), TEXT("A cracked Anchor core fused into stone far older than the Convergence Attempt: the first fracture came before anyone's experiment.") } },
				{ TEXT("Evidence.W08.BasinDossier"), { TEXT("Basin Dossier"), TEXT("Everything learned about the basin and its guardian, archived in the Meridian.") } },
				{ TEXT("Evidence.W08.DroneLog"), { TEXT("Drone Log"), TEXT("The research drone's last frames: the guardian, crossing the ash field, looking straight at it.") } },
				{ TEXT("Evidence.W08.BasinRoster"), { TEXT("Basin Roster"), TEXT("The sauropods, the armoured herbivore and the river-edge hunter, each observed from a respectful distance.") } },
				// Side missions added in decisions 0022 and 0024.
				{ TEXT("Evidence.W01.AbsentTeam"), { TEXT("The Absent Team"), TEXT("Three caches, one expedition: they moved the index up, sealed the archive and went down to the instrument. The last note stops mid-sentence.") } },
				{ TEXT("Evidence.W02.DroneSalvage"), { TEXT("Drone Salvage"), TEXT("Two downed drones stripped for a repeater: the platform can hear the market channel now.") } },
				{ TEXT("Evidence.W03.ClockMechanism"), { TEXT("The Clock Mechanism"), TEXT("Wound with its own key, the gallery clock strikes five at four o'clock: the house keeps one more hour than it admits.") } },
				{ TEXT("Evidence.W04.HabitatRestoration"), { TEXT("Habitat Restoration"), TEXT("Two saplings on the corridor banks, logged at the station: cover for the herd where the fence came down.") } },
				{ TEXT("Evidence.W05.SubmersibleRepair"), { TEXT("Submersible Repair"), TEXT("A bent dive plane replaced from the settlement's stores; the submersible trims level again.") } },
				{ TEXT("Evidence.W06.MaintenanceLog"), { TEXT("Maintenance Log"), TEXT("The yard's frozen brake line, thawed on the Cold plan's heat: the train stops clean now.") } },
				{ TEXT("Evidence.W08.EnvironmentTracks"), { TEXT("Environment Tracks"), TEXT("A flood line, burnt ferns and drifted ash: the basin's last great day, read from the ground.") } },
				{ TEXT("Evidence.W01.TabletProvenance"), { TEXT("Tablet Provenance"), TEXT("A researcher carried the archive's index tablet up to the terrace as the water rose, then went back down for the others.") } },
				{ TEXT("Evidence.W02.HiddenBroadcast"), { TEXT("Hidden Broadcast"), TEXT("A loop kept alive in an old junction: a calm announcer reading out the streets the network was told to forget.") } },
				{ TEXT("Evidence.W03.ObjectHistories"), { TEXT("Object Histories"), TEXT("A coat stand, a reading lamp and a sideboard remember the same evening: someone packed for a long journey and never left.") } },
				{ TEXT("Evidence.W04.NestSurvey"), { TEXT("Nest Survey"), TEXT("Two plover nests counted from the survey stakes: seven eggs, and no bird flushed by the count.") } },
				{ TEXT("Evidence.W05.SpecimenLog"), { TEXT("Specimen Log"), TEXT("A coral fan and a tube-worm colony on the reef, both leaning toward the drowned city, against the current.") } },
				{ TEXT("Evidence.W06.DriversLog"), { TEXT("The Driver's Logbook"), TEXT("Ilya's father's logbook from the yard office: the line's last run, and a junction marked 'do not trust the points'.") } },
				{ TEXT("Evidence.W07.CartographerSketches"), { TEXT("The Cartographer's Sketches"), TEXT("Three sketches of the same gate, drawn from below, from above and from inside itself. 'All three are true.'") } },
				{ TEXT("Evidence.W08.FossilMap"), { TEXT("Fossil Map"), TEXT("One thin layer of ash under the whole floodplain, laid down in a single day.") } },
			};
			return Table;
		}

		/** What each recorded choice was about (the decision's title in the journal). */
		const TMap<FName, const TCHAR*>& DecisionTitles()
		{
			static const TMap<FName, const TCHAR*> Titles = {
				{ TEXT("Choice.W00.KeeperFirstTopic"), TEXT("What you asked the Station Keeper first") },
				{ TEXT("Choice.W01.ArchivePriority"), TEXT("Echoes: what the Wayfinder protected") },
				{ TEXT("Choice.W02.DistrictPower"), TEXT("Last Signal: where the district's power went") },
				{ TEXT("Choice.W03.MemoryThread"), TEXT("The House: its last memory") },
				{ TEXT("Choice.W06.NextRoute"), TEXT("The Last Train: the next line") },
				{ TEXT("Choice.W07.Reflection"), TEXT("Dreamwalker: the reflection") },
				{ TEXT("Choice.W08.BasinPriority"), TEXT("Primeval: what came first in the basin") },
				{ TEXT("Convergence_Choice"), TEXT("The Convergence") },
			};
			return Titles;
		}

		const TMap<FName, const TCHAR*>& SpeciesNames()
		{
			static const TMap<FName, const TCHAR*> Names = {
				{ TEXT("RedDeer"), TEXT("Red deer") },
				{ TEXT("Lynx"), TEXT("Eurasian lynx") },
				{ TEXT("Tyrannosaurus"), TEXT("Tyrannosaurus rex") },
			};
			return Names;
		}

		const TMap<FName, const TCHAR*>& CarriageNotes()
		{
			static const TMap<FName, const TCHAR*> Notes = {
				{ TEXT("Carriage.Engine"), TEXT("The cab, the power core and the power panel.") },
				{ TEXT("Carriage.Passenger"), TEXT("Seats and heat for the people the train carries.") },
				{ TEXT("Carriage.Workshop"), TEXT("Repairs and jobs that need workshop power.") },
				{ TEXT("Carriage.Cargo"), TEXT("Supplies from the station caches.") },
				{ TEXT("Carriage.FieldLab"), TEXT("Research on the move: the carriage that makes the train a moving base.") },
			};
			return Notes;
		}

		/** "Evidence.W03.FloorPlan" -> "W03" (empty when the ID has no chapter segment). */
		FString ChapterSegment(FName Id)
		{
			TArray<FString> Parts;
			Id.ToString().ParseIntoArray(Parts, TEXT("."));
			for (const FString& Part : Parts)
			{
				if (Part.Len() == 3 && Part[0] == TEXT('W') && FChar::IsDigit(Part[1]) && FChar::IsDigit(Part[2]))
				{
					return Part;
				}
			}
			return FString();
		}

		FString WorldSegmentOf(FGameplayTag WorldId)
		{
			return WorldId.IsValid() ? ChapterSegment(WorldId.GetTagName()) : FString();
		}

		const UMeridianWorldDefinition* FindWorld(const FMeridianContentCatalog& Catalog, FGameplayTag WorldId)
		{
			for (const UMeridianWorldDefinition* World : Catalog.Worlds)
			{
				if (World && World->WorldId == WorldId)
				{
					return World;
				}
			}
			return nullptr;
		}

		const UMeridianQuestDefinition* FindQuest(const FMeridianContentCatalog& Catalog, FName QuestId)
		{
			for (const UMeridianQuestDefinition* Quest : Catalog.Quests)
			{
				if (Quest && Quest->QuestId == QuestId)
				{
					return Quest;
				}
			}
			return nullptr;
		}

		const UMeridianItemDefinition* FindItemDef(const FMeridianContentCatalog& Catalog, FName ItemId)
		{
			for (const UMeridianItemDefinition* Item : Catalog.Items)
			{
				if (Item && Item->ItemId == ItemId)
				{
					return Item;
				}
			}
			return nullptr;
		}

		FText WorldName(const FMeridianContentCatalog& Catalog, FGameplayTag WorldId)
		{
			const UMeridianWorldDefinition* World = FindWorld(Catalog, WorldId);
			return World ? World->DisplayName : FText::FromString(ReadableId(WorldId.ToString()));
		}

		/**
		 * Campaign order of a quest: its own chapter, or later if a prerequisite comes later (the finale lives in the
		 * Meridian, chapter 0, but needs chapters 7 and 8), then how many steps of prerequisites lead to it.
		 */
		struct FQuestOrder
		{
			int32 Chapter = 0;
			int32 Depth = 0;
		};

		FQuestOrder OrderOf(const FMeridianContentCatalog& Catalog, const UMeridianQuestDefinition* Quest, TMap<FName, FQuestOrder>& Memo, int32 Guard = 0)
		{
			if (!Quest)
			{
				return FQuestOrder();
			}
			if (const FQuestOrder* Known = Memo.Find(Quest->QuestId))
			{
				return *Known;
			}
			FQuestOrder Order;
			const UMeridianWorldDefinition* World = FindWorld(Catalog, Quest->WorldId);
			Order.Chapter = World ? World->ChapterNumber : 0;
			if (Guard < 64) // content validation rejects prerequisite cycles; this only stops a broken catalog from recursing forever
			{
				for (const FName Prerequisite : Quest->PrerequisiteQuestIds)
				{
					const FQuestOrder Before = OrderOf(Catalog, FindQuest(Catalog, Prerequisite), Memo, Guard + 1);
					Order.Chapter = FMath::Max(Order.Chapter, Before.Chapter);
					Order.Depth = FMath::Max(Order.Depth, Before.Depth + 1);
				}
			}
			Memo.Add(Quest->QuestId, Order);
			return Order;
		}

		bool IsSideCategory(EMeridianQuestCategory Category)
		{
			return Category == EMeridianQuestCategory::Side || Category == EMeridianQuestCategory::Character;
		}

		FText Words(const TCHAR* Text)
		{
			return FText::FromString(Text);
		}

		FText RelationshipWord(int32 Value)
		{
			if (Value <= -2) { return NSLOCTEXT("Meridian", "RelStrained", "Strained"); }
			if (Value < 0) { return NSLOCTEXT("Meridian", "RelWary", "Wary"); }
			if (Value == 0) { return NSLOCTEXT("Meridian", "RelNeutral", "Neutral"); }
			if (Value == 1) { return NSLOCTEXT("Meridian", "RelWarm", "Warm"); }
			return Value <= 3 ? NSLOCTEXT("Meridian", "RelTrusting", "Trusting") : NSLOCTEXT("Meridian", "RelClose", "Close");
		}

		FText ObjectiveTextOf(const UMeridianQuestDefinition& Quest, FName ObjectiveId)
		{
			for (const FMeridianQuestStageDef& Stage : Quest.Stages)
			{
				for (const FMeridianObjectiveDef& Objective : Stage.Objectives)
				{
					if (Objective.ObjectiveId == ObjectiveId)
					{
						return Objective.ObjectiveText.IsEmpty() ? FText::FromString(ReadableId(ObjectiveId.ToString())) : Objective.ObjectiveText;
					}
				}
			}
			return FText::FromString(ReadableId(ObjectiveId.ToString()));
		}

		FMeridianInventoryRow MakeRow(const FMeridianContentCatalog& Catalog, const FMeridianItemStack& Stack, bool bStored)
		{
			FMeridianInventoryRow Row;
			Row.ItemId = Stack.ItemId;
			Row.Quantity = Stack.Quantity;
			Row.bStored = bStored;
			if (const UMeridianItemDefinition* Item = FindItemDef(Catalog, Stack.ItemId))
			{
				Row.Name = Item->DisplayName;
				Row.Description = Item->Description;
				Row.Category = Item->Category;
				Row.MaxStack = Item->MaxStack;
			}
			else
			{
				Row.Name = FText::FromString(ReadableId(Stack.ItemId.ToString()));
			}
			Row.CategoryName = CategoryName(Row.Category);
			return Row;
		}

		bool PassesFilter(const FMeridianInventoryRow& Row, const FMeridianInventoryFilter& Filter)
		{
			if (Filter.Category.IsSet() && Row.Category != Filter.Category.GetValue())
			{
				return false;
			}
			const FString Search = Filter.Search.TrimStartAndEnd();
			return Search.IsEmpty() || Row.Name.ToString().Contains(Search, ESearchCase::IgnoreCase)
				|| Row.Description.ToString().Contains(Search, ESearchCase::IgnoreCase)
				|| Row.CategoryName.ToString().Contains(Search, ESearchCase::IgnoreCase);
		}

		void SortRows(TArray<FMeridianInventoryRow>& Rows)
		{
			Rows.Sort([](const FMeridianInventoryRow& A, const FMeridianInventoryRow& B) { return A.Name.ToString() < B.Name.ToString(); });
		}

		bool HasActionOfType(const TArray<FMeridianGameplayAction>& Actions, EMeridianActionType Type)
		{
			return Actions.ContainsByPredicate([Type](const FMeridianGameplayAction& Action) { return Action.Type == Type; });
		}

		FString StatusValue(const FMeridianSaveData& Save, FName Key)
		{
			const FMeridianWorldStateRegistry& Registry = FMeridianWorldStateRegistry::Project();
			const FMeridianStateKeyDef* Def = Registry.Find(Key);
			if (!Def)
			{
				return FString();
			}
			const FMeridianWorldStateStore& Store = Save.WorldProgress.WorldState;
			switch (Def->Type)
			{
			case EMeridianStateType::Bool:
			{
				bool bValue = false;
				Store.GetBool(Registry, Key, bValue);
				return bValue ? TEXT("Restored") : TEXT("Not yet");
			}
			case EMeridianStateType::Int:
			{
				int32 Value = 0;
				Store.GetInt(Registry, Key, Value);
				if (Key == TEXT("Dream_TrialBestTenths"))
				{
					return Value > 0 ? FString::Printf(TEXT("%d.%d s"), Value / 10, Value % 10) : FString(TEXT("No time yet"));
				}
				return Def->MaxInt > 0 ? FString::Printf(TEXT("%d of %d"), Value, Def->MaxInt) : FString::FromInt(Value);
			}
			case EMeridianStateType::Enum:
			{
				FName Value;
				Store.GetEnum(Registry, Key, Value);
				return ReadableId(Value.ToString());
			}
			}
			return FString();
		}
	}

	FString ReadableId(const FString& Id)
	{
		// "Quest.W03.PlanBeneathThePlan" -> "Plan Beneath the Plan"; "TalkToMara" -> "Talk to Mara".
		FString Last = Id;
		int32 Dot = INDEX_NONE;
		if (Last.FindLastChar(TEXT('.'), Dot))
		{
			Last = Last.Mid(Dot + 1);
		}
		Last.ReplaceInline(TEXT("_"), TEXT(" "));
		static const TSet<FString> Small = { TEXT("a"), TEXT("an"), TEXT("and"), TEXT("at"), TEXT("by"), TEXT("for"), TEXT("from"), TEXT("in"),
			TEXT("into"), TEXT("of"), TEXT("on"), TEXT("or"), TEXT("the"), TEXT("to"), TEXT("with") };
		TArray<FString> Words;
		FString Word;
		for (int32 Index = 0; Index < Last.Len(); ++Index)
		{
			const TCHAR Ch = Last[Index];
			if (Ch == TEXT(' '))
			{
				if (!Word.IsEmpty())
				{
					Words.Add(Word);
					Word.Reset();
				}
				continue;
			}
			const bool bBreak = !Word.IsEmpty() && FChar::IsUpper(Ch) && (FChar::IsLower(Word[Word.Len() - 1])
				|| (Index + 1 < Last.Len() && FChar::IsLower(Last[Index + 1])));
			if (bBreak)
			{
				Words.Add(Word);
				Word.Reset();
			}
			Word.AppendChar(Ch);
		}
		if (!Word.IsEmpty())
		{
			Words.Add(Word);
		}
		for (int32 Index = 1; Index < Words.Num(); ++Index)
		{
			if (Small.Contains(Words[Index].ToLower()))
			{
				Words[Index] = Words[Index].ToLower();
			}
		}
		return FString::Join(Words, TEXT(" "));
	}

	FText EvidenceTitle(FName EvidenceId)
	{
		const FTextPair* Entry = EvidenceTable().Find(EvidenceId);
		return Entry ? Words(Entry->Title) : FText::FromString(ReadableId(EvidenceId.ToString()));
	}

	FText EvidenceDetail(FName EvidenceId)
	{
		const FTextPair* Entry = EvidenceTable().Find(EvidenceId);
		return Entry ? Words(Entry->Detail) : FText::GetEmpty();
	}

	bool HasEvidenceText(FName EvidenceId)
	{
		return EvidenceTable().Contains(EvidenceId);
	}

	FText WorldNameForId(const FMeridianContentCatalog& Catalog, FName Id)
	{
		const FString Segment = ChapterSegment(Id);
		if (Segment.IsEmpty())
		{
			return FText::GetEmpty();
		}
		for (const UMeridianWorldDefinition* World : Catalog.Worlds)
		{
			if (World && WorldSegmentOf(World->WorldId) == Segment)
			{
				return World->DisplayName;
			}
		}
		return FText::GetEmpty();
	}

	FText ChosenLine(const FMeridianContentCatalog& Catalog, FName Key, FName Value)
	{
		for (const UMeridianDialogueDefinition* Dialogue : Catalog.Dialogues)
		{
			if (!Dialogue)
			{
				continue;
			}
			for (const FMeridianDialogueNode& Node : Dialogue->Nodes)
			{
				for (const FMeridianDialogueChoice& Choice : Node.Choices)
				{
					for (const FMeridianDialogueConsequence& Consequence : Choice.Consequences)
					{
						const bool bFlag = Consequence.Type == EMeridianDialogueConsequenceType::SetChoiceFlag && Consequence.Key == Key && Consequence.FlagValue == Value;
						const bool bState = Consequence.Type == EMeridianDialogueConsequenceType::SetWorldState && Consequence.StateEffect.Key == Key
							&& Consequence.StateEffect.EnumValue == Value;
						if ((bFlag || bState) && !Choice.Text.IsEmpty())
						{
							return FText::Format(NSLOCTEXT("Meridian", "QuotedChoice", "\"{0}\""), Choice.Text);
						}
					}
				}
			}
		}
		return FText::GetEmpty();
	}

	FMeridianJournalView BuildJournal(const FMeridianSaveData& Save, const FMeridianContentCatalog& Catalog)
	{
		FMeridianJournalView View;
		const FMeridianQuestLog& Log = Save.WorldProgress.QuestLog;
		TMap<FName, FQuestOrder> Memo;
		TMap<FName, FQuestOrder> Orders;
		for (const UMeridianQuestDefinition* Quest : Catalog.Quests)
		{
			const FMeridianQuestRecord* Record = Quest ? Log.Quests.Find(Quest->QuestId) : nullptr;
			if (!Record || Record->State == EMeridianQuestState::NotStarted)
			{
				continue;
			}
			FMeridianJournalQuest Entry;
			Entry.QuestId = Quest->QuestId;
			Entry.Title = Quest->Title.IsEmpty() ? FText::FromString(ReadableId(Quest->QuestId.ToString())) : Quest->Title;
			Entry.Summary = Quest->Summary;
			Entry.WorldName = WorldName(Catalog, Quest->WorldId);
			const UMeridianWorldDefinition* World = FindWorld(Catalog, Quest->WorldId);
			Entry.Chapter = World ? World->ChapterNumber : 0;
			Entry.Category = Quest->Category;
			Entry.State = Record->State;
			Entry.bTracked = Save.WorldProgress.TrackedQuestId == Quest->QuestId;
			Orders.Add(Quest->QuestId, OrderOf(Catalog, Quest, Memo));
			if (Record->State == EMeridianQuestState::Active && Quest->Stages.IsValidIndex(Record->StageIndex))
			{
				for (const FMeridianObjectiveDef& Objective : Quest->Stages[Record->StageIndex].Objectives)
				{
					FMeridianJournalObjective Line;
					Line.Text = Objective.ObjectiveText.IsEmpty() ? FText::FromString(ReadableId(Objective.ObjectiveId.ToString())) : Objective.ObjectiveText;
					Line.State = Log.GetObjectiveState(Quest->QuestId, Objective.ObjectiveId);
					Line.bOptional = Objective.bOptional;
					Entry.Objectives.Add(Line);
				}
			}
			switch (Record->State)
			{
			case EMeridianQuestState::Active: View.Active.Add(Entry); break;
			case EMeridianQuestState::Completed: View.Completed.Add(Entry); break;
			case EMeridianQuestState::Failed: View.Failed.Add(Entry); break;
			default: break;
			}
		}
		auto CampaignOrder = [&Orders](const FMeridianJournalQuest& A, const FMeridianJournalQuest& B)
		{
			const FQuestOrder OA = Orders.FindRef(A.QuestId);
			const FQuestOrder OB = Orders.FindRef(B.QuestId);
			if (OA.Chapter != OB.Chapter) { return OA.Chapter < OB.Chapter; }
			if (IsSideCategory(A.Category) != IsSideCategory(B.Category)) { return !IsSideCategory(A.Category); }
			if (OA.Depth != OB.Depth) { return OA.Depth < OB.Depth; }
			return A.Title.ToString() < B.Title.ToString();
		};
		View.Active.Sort([&CampaignOrder](const FMeridianJournalQuest& A, const FMeridianJournalQuest& B)
		{
			if (A.bTracked != B.bTracked) { return A.bTracked; }
			if (IsSideCategory(A.Category) != IsSideCategory(B.Category)) { return !IsSideCategory(A.Category); }
			return CampaignOrder(A, B);
		});
		View.Completed.Sort(CampaignOrder);
		View.Failed.Sort(CampaignOrder);

		// Evidence, newest first; field signs go to the dossiers instead.
		TArray<FName> Species;
		for (int32 Index = Save.Journal.EvidenceIds.Num() - 1; Index >= 0; --Index)
		{
			const FName Id = Save.Journal.EvidenceIds[Index];
			TArray<FString> Parts;
			Id.ToString().ParseIntoArray(Parts, TEXT("."));
			if (Parts.Num() >= 5 && Parts[2] == TEXT("Sign"))
			{
				Species.AddUnique(FName(*Parts[3]));
				continue;
			}
			const FText From = WorldNameForId(Catalog, Id);
			const FText Detail = EvidenceDetail(Id);
			FMeridianJournalLine Line;
			Line.Title = EvidenceTitle(Id);
			Line.Detail = From.IsEmpty() ? Detail : Detail.IsEmpty() ? From
				: FText::Format(NSLOCTEXT("Meridian", "EvidenceFrom", "{0}: {1}"), From, Detail);
			View.Evidence.Add(Line);
		}

		// Decisions, in campaign order of their keys (Choice.W00 ... W08), then the Convergence.
		TArray<FName> Keys;
		Save.Narrative.ChoiceFlags.GetKeys(Keys);
		Keys.Sort(FNameLexicalLess());
		for (const FName Key : Keys)
		{
			const FName Value = Save.Narrative.ChoiceFlags.FindRef(Key);
			const TCHAR* const* Title = DecisionTitles().Find(Key);
			const FText Chosen = ChosenLine(Catalog, Key, Value);
			View.Decisions.Add({ Title ? Words(*Title) : FText::FromString(ReadableId(Key.ToString())),
				Chosen.IsEmpty() ? FText::FromString(ReadableId(Value.ToString())) : Chosen });
		}
		FName Ending;
		Save.WorldProgress.WorldState.GetEnum(FMeridianWorldStateRegistry::Project(), TEXT("Convergence_Choice"), Ending);
		if (!Ending.IsNone() && Ending != TEXT("Undecided"))
		{
			const FText Chosen = ChosenLine(Catalog, TEXT("Convergence_Choice"), Ending);
			View.Decisions.Add({ Words(DecisionTitles().FindRef(TEXT("Convergence_Choice"))),
				Chosen.IsEmpty() ? FText::FromString(ReadableId(Ending.ToString())) : Chosen });
		}

		// Species dossiers: how sure the record is, from the signs logged (Field Ecology, Field Study).
		for (const FName Id : Species)
		{
			const TCHAR* const* Known = SpeciesNames().Find(Id);
			const FText Name = Known ? Words(*Known) : FText::FromString(ReadableId(Id.ToString()));
			TSet<EMeridianSignKind> Signs;
			MeridianEcology::ConfidenceFromJournal(Save.Journal.EvidenceIds, Id, &Signs);
			View.Dossiers.Add({ Name, MeridianEcology::Describe(Name, Signs) });
		}

		// People.
		TArray<FName> People;
		Save.Narrative.RelationshipStates.GetKeys(People);
		People.Sort(FNameLexicalLess());
		for (const FName Person : People)
		{
			View.People.Add({ FText::FromString(ReadableId(Person.ToString())), RelationshipWord(Save.Narrative.RelationshipStates.FindRef(Person)) });
		}
		return View;
	}

	FMeridianInventoryView BuildInventory(const FMeridianSaveData& Save, const FMeridianContentCatalog& Catalog, const FMeridianInventoryFilter& Filter)
	{
		FMeridianInventoryView View;
		View.bAtStorage = Save.Player.CurrentWorldId == MeridianTags::World_W00_Meridian;
		const FMeridianInventoryData& Inventory = Save.Player.Inventory;
		for (const FMeridianItemStack& Stack : Inventory.Carried)
		{
			const FMeridianInventoryRow Row = MakeRow(Catalog, Stack, false);
			++View.UnfilteredCount;
			if (PassesFilter(Row, Filter))
			{
				View.Carried.Add(Row);
			}
		}
		for (const FMeridianItemStack& Stack : Inventory.Stored)
		{
			const FMeridianInventoryRow Row = MakeRow(Catalog, Stack, true);
			++View.UnfilteredCount;
			if (PassesFilter(Row, Filter))
			{
				View.Stored.Add(Row);
			}
		}
		SortRows(View.Carried);
		SortRows(View.Stored);
		return View;
	}

	FMeridianTrainView BuildTrain(const FMeridianSaveData& Save)
	{
		FMeridianTrainView View;
		const FMeridianTrainData& Train = Save.Train;
		View.bUnlocked = Train.bUnlocked;
		for (const FName Carriage : MeridianTrain::KnownCarriages())
		{
			const bool bCoupled = Train.InstalledCarriageIds.Contains(Carriage);
			View.CoupledCount += bCoupled ? 1 : 0;
			const FText Note = Words(CarriageNotes().FindRef(Carriage) ? CarriageNotes().FindRef(Carriage) : TEXT(""));
			View.Carriages.Add({ FText::FromString(ReadableId(Carriage.ToString())),
				FText::Format(bCoupled ? NSLOCTEXT("Meridian", "CarriageCoupled", "Coupled. {0}") : NSLOCTEXT("Meridian", "CarriageNotCoupled", "Not coupled yet. {0}"), Note) });
		}
		View.Preset = MeridianTrain::GetPreset(Train);
		View.PresetText = MeridianTrain::Describe(View.Preset);
		TArray<FName> Passengers;
		Train.PassengerStates.GetKeys(Passengers);
		Passengers.Sort(FNameLexicalLess());
		for (const FName Passenger : Passengers)
		{
			View.Passengers.Add({ FText::FromString(ReadableId(Passenger.ToString())), FText::FromString(ReadableId(Train.PassengerStates.FindRef(Passenger).ToString())) });
		}
		const FMeridianWorldStateRegistry& Registry = FMeridianWorldStateRegistry::Project();
		Save.WorldProgress.WorldState.GetInt(Registry, TEXT("Train_Crew_Trust"), View.CrewTrust);
		const FName Route = Save.Narrative.ChoiceFlags.FindRef(TEXT("Choice.W06.NextRoute"));
		View.Route = Route == TEXT("Signal") ? NSLOCTEXT("Meridian", "RouteSignal", "Toward the floating sea, following the signal")
			: Route == TEXT("Tracks") ? NSLOCTEXT("Meridian", "RouteTracks", "Along the deep-time tracks")
			: NSLOCTEXT("Meridian", "RouteNone", "No line chosen yet");
		View.bCanCommand = View.bUnlocked && Save.Player.CurrentWorldId == MeridianTags::World_W06_LastTrain;
		return View;
	}

	FMeridianConsoleView BuildConsole(const FMeridianSaveData& Save, const FMeridianContentCatalog& Catalog)
	{
		FMeridianConsoleView View;
		const FMeridianQuestLog& Log = Save.WorldProgress.QuestLog;
		for (const UMeridianWorldDefinition* World : Catalog.Worlds)
		{
			if (!World)
			{
				continue;
			}
			FMeridianConsoleRoute Route;
			Route.WorldId = World->WorldId;
			Route.Name = World->DisplayName;
			Route.Chapter = World->ChapterNumber;
			Route.bHere = Save.Player.CurrentWorldId == World->WorldId;
			Route.bOpen = World->WorldId == MeridianTags::World_W00_Meridian || Save.WorldProgress.UnlockedWorldIds.HasTagExact(World->WorldId);
			for (const UMeridianQuestDefinition* Quest : Catalog.Quests)
			{
				if (Quest && Quest->WorldId == World->WorldId && Quest->Category == EMeridianQuestCategory::Main)
				{
					++Route.MainTotal;
					Route.MainDone += Log.GetQuestState(Quest->QuestId) == EMeridianQuestState::Completed ? 1 : 0;
				}
			}
			const FText Progress = FText::Format(NSLOCTEXT("Meridian", "RouteProgress", "{0} of {1} main missions"), Route.MainDone, Route.MainTotal);
			if (World->WorldId == MeridianTags::World_W00_Meridian)
			{
				Route.Status = Route.bHere ? NSLOCTEXT("Meridian", "HubHere", "You are here. The station between the worlds.")
					: NSLOCTEXT("Meridian", "HubAway", "The station between the worlds. Every open gate leads back here.");
			}
			else if (Route.bHere)
			{
				Route.Status = FText::Format(NSLOCTEXT("Meridian", "RouteHere", "You are here. {0}."), Progress);
			}
			else if (Route.bOpen)
			{
				Route.Status = Route.MainTotal > 0 && Route.MainDone == Route.MainTotal
					? FText::Format(NSLOCTEXT("Meridian", "RouteDone", "Open. Anchor work done ({0})."), Progress)
					: FText::Format(NSLOCTEXT("Meridian", "RouteOpen", "Open. {0}."), Progress);
			}
			else
			{
				Route.Status = FText::Format(NSLOCTEXT("Meridian", "RouteLocked", "Locked. {0}"), World->LockedExplanation);
			}
			View.Routes.Add(Route);
		}
		View.Routes.Sort([](const FMeridianConsoleRoute& A, const FMeridianConsoleRoute& B) { return A.Chapter < B.Chapter; });

		TMap<FName, FQuestOrder> Memo;
		TArray<TPair<FQuestOrder, FMeridianJournalLine>> Leads;
		for (const UMeridianQuestDefinition* Quest : Catalog.Quests)
		{
			if (!Quest || Log.GetQuestState(Quest->QuestId) != EMeridianQuestState::NotStarted)
			{
				continue;
			}
			const bool bWorldOpen = Quest->WorldId == MeridianTags::World_W00_Meridian || Save.WorldProgress.UnlockedWorldIds.HasTagExact(Quest->WorldId);
			const bool bReady = bWorldOpen && Algo::AllOf(Quest->PrerequisiteQuestIds, [&Log](FName Id) { return Log.GetQuestState(Id) == EMeridianQuestState::Completed; });
			if (!bReady)
			{
				continue;
			}
			const FText Where = WorldName(Catalog, Quest->WorldId);
			FMeridianJournalLine Line;
			Line.Title = Quest->Title.IsEmpty() ? FText::FromString(ReadableId(Quest->QuestId.ToString())) : Quest->Title;
			Line.Detail = Quest->Summary.IsEmpty() ? Where : FText::Format(NSLOCTEXT("Meridian", "LeadDetail", "{0}: {1}"), Where, Quest->Summary);
			Leads.Add({ OrderOf(Catalog, Quest, Memo), Line });
		}
		Leads.Sort([](const TPair<FQuestOrder, FMeridianJournalLine>& A, const TPair<FQuestOrder, FMeridianJournalLine>& B)
		{
			return A.Key.Chapter != B.Key.Chapter ? A.Key.Chapter < B.Key.Chapter : A.Key.Depth < B.Key.Depth;
		});
		for (const TPair<FQuestOrder, FMeridianJournalLine>& Lead : Leads)
		{
			View.Leads.Add(Lead.Value);
		}

		for (const FName Room : Save.Hub.UnlockedRoomIds)
		{
			View.Rooms.Add(FText::FromString(ReadableId(Room.ToString())));
		}

		static const TPair<const TCHAR*, const TCHAR*> StatusKeys[] = {
			{ TEXT("Anchor_Echoes_Restored"), TEXT("Echoes Anchor") },
			{ TEXT("Anchor_LastSignal_Restored"), TEXT("Last Signal Anchor") },
			{ TEXT("House_MemoryThread_Resolved"), TEXT("The House's memory thread") },
			{ TEXT("WildEarth_Corridor_Status"), TEXT("Wild Earth's migration corridor") },
			{ TEXT("DeepBlue_Station_Status"), TEXT("The Deep Blue station") },
			{ TEXT("Train_Crew_Trust"), TEXT("The train crew's trust") },
			{ TEXT("Dreamwalker_RuleMastery"), TEXT("The dream rules") },
			{ TEXT("Dream_TrialBestTenths"), TEXT("Turning Room best time") },
			{ TEXT("Convergence_Choice"), TEXT("The Convergence") },
		};
		for (const TPair<const TCHAR*, const TCHAR*>& Key : StatusKeys)
		{
			const FString Value = StatusValue(Save, Key.Key);
			if (!Value.IsEmpty())
			{
				View.Status.Add({ Words(Key.Value), FText::FromString(Value) });
			}
		}
		return View;
	}

	FText DirectionText(const FVector& From, const FVector& To)
	{
		static const FText Compass[] = { NSLOCTEXT("Meridian", "North", "north"), NSLOCTEXT("Meridian", "NorthEast", "north-east"),
			NSLOCTEXT("Meridian", "East", "east"), NSLOCTEXT("Meridian", "SouthEast", "south-east"), NSLOCTEXT("Meridian", "South", "south"),
			NSLOCTEXT("Meridian", "SouthWest", "south-west"), NSLOCTEXT("Meridian", "West", "west"), NSLOCTEXT("Meridian", "NorthWest", "north-west") };
		const FVector Delta = To - From;
		const int32 Metres = FMath::RoundToInt(FVector2D(Delta.X, Delta.Y).Size() / 100.0f);
		FText Text;
		if (Metres < 2)
		{
			Text = NSLOCTEXT("Meridian", "RightHere", "right here");
		}
		else
		{
			const float Degrees = FMath::Fmod(FMath::RadiansToDegrees(FMath::Atan2(Delta.Y, Delta.X)) + 360.0f, 360.0f);
			const int32 Sector = FMath::RoundToInt(Degrees / 45.0f) % 8;
			Text = FText::Format(NSLOCTEXT("Meridian", "DistanceDirection", "{0} m {1}"), Metres, Compass[Sector]);
		}
		if (Delta.Z > 300.0f)
		{
			return FText::Format(NSLOCTEXT("Meridian", "Above", "{0}, above"), Text);
		}
		if (Delta.Z < -300.0f)
		{
			return FText::Format(NSLOCTEXT("Meridian", "Below", "{0}, below"), Text);
		}
		return Text;
	}

	FName OpenObjectiveIn(const TArray<FMeridianGameplayAction>& Actions, const FMeridianSaveData& Save, const UMeridianQuestDefinition* Tracked)
	{
		if (!Tracked)
		{
			return NAME_None;
		}
		const FMeridianQuestRecord* Record = Save.WorldProgress.QuestLog.Quests.Find(Tracked->QuestId);
		if (!Record || Record->State != EMeridianQuestState::Active)
		{
			return NAME_None;
		}
		for (const FMeridianGameplayAction& Action : Actions)
		{
			if (Action.Type != EMeridianActionType::CompleteObjective || !Action.Quest || Action.Quest->QuestId != Tracked->QuestId)
			{
				continue;
			}
			if (Tracked->FindStageOfObjective(Action.ObjectiveId) != Record->StageIndex)
			{
				continue;
			}
			const EMeridianObjectiveState State = Save.WorldProgress.QuestLog.GetObjectiveState(Tracked->QuestId, Action.ObjectiveId);
			if (State == EMeridianObjectiveState::Active || State == EMeridianObjectiveState::Available)
			{
				return Action.ObjectiveId;
			}
		}
		return NAME_None;
	}

	FName DiscoveryId(const FMeridianSaveData& Save, const AActor& Actor)
	{
		// The builder tags every placed actor with its label, which survives cooking (actor names may not).
		const FString Name = Actor.Tags.Num() > 0 ? Actor.Tags[0].ToString() : Actor.GetName();
		const FString Segment = WorldSegmentOf(Save.Player.CurrentWorldId);
		return FName(*(Segment.IsEmpty() ? Name : Segment + TEXT(".") + Name));
	}

	int32 UpdateDiscovery(const UWorld& World, const FVector& Location, FMeridianSaveData& Save)
	{
		int32 Added = 0;
		for (TActorIterator<AMeridianInteractableActor> It(&World); It; ++It)
		{
			const AMeridianInteractableActor* Actor = *It;
			if (Actor->IsHidden() || Actor->Prompt.TargetName.IsEmpty() || FVector::DistSquared(Actor->GetActorLocation(), Location) > FMath::Square(DiscoveryRadius))
			{
				continue;
			}
			const FName Id = DiscoveryId(Save, *Actor);
			if (!Save.WorldProgress.DiscoveredPointIds.Contains(Id))
			{
				Save.WorldProgress.DiscoveredPointIds.Add(Id);
				++Added;
			}
		}
		return Added;
	}

	FMeridianMapView BuildMap(const UWorld& World, const AActor* Player, const FMeridianSaveData& Save, const FMeridianContentCatalog& Catalog)
	{
		FMeridianMapView View;
		View.WorldName = WorldName(Catalog, Save.Player.CurrentWorldId);
		if (Player)
		{
			View.PlayerLocation = Player->GetActorLocation();
			const APawn* Pawn = Cast<APawn>(Player);
			View.PlayerYaw = Pawn && Pawn->GetController() ? Pawn->GetController()->GetControlRotation().Yaw : Player->GetActorRotation().Yaw;
		}
		const UMeridianQuestDefinition* Tracked = FindQuest(Catalog, Save.WorldProgress.TrackedQuestId);

		for (TActorIterator<AMeridianArrivalPoint> It(&World); It; ++It)
		{
			View.Markers.Add({ It->GetActorLocation(), FText::FromString(ReadableId(It->ArrivalId.ToString())), EMeridianMapMarkerKind::Arrival });
		}
		for (TActorIterator<AMeridianInteractableActor> It(&World); It; ++It)
		{
			const AMeridianInteractableActor* Actor = *It;
			if (Actor->IsHidden() || Actor->Prompt.TargetName.IsEmpty())
			{
				continue;
			}
			FName Objective = OpenObjectiveIn(Actor->Actions, Save, Tracked);
			if (Objective.IsNone())
			{
				Objective = OpenObjectiveIn(Actor->AbilityActions, Save, Tracked);
			}
			if (!Objective.IsNone())
			{
				View.Markers.Add({ Actor->GetActorLocation(), ObjectiveTextOf(*Tracked, Objective), EMeridianMapMarkerKind::Objective });
				continue;
			}
			if (HasActionOfType(Actor->Actions, EMeridianActionType::Travel))
			{
				View.Markers.Add({ Actor->GetActorLocation(), Actor->Prompt.TargetName, EMeridianMapMarkerKind::Gate });
				continue;
			}
			++View.Landmarks;
			if (Save.WorldProgress.DiscoveredPointIds.Contains(DiscoveryId(Save, *Actor)))
			{
				++View.Discovered;
				View.Markers.Add({ Actor->GetActorLocation(), Actor->Prompt.TargetName, EMeridianMapMarkerKind::Landmark });
			}
		}
		for (TActorIterator<AMeridianObjectiveVolume> It(&World); It; ++It)
		{
			const FName Objective = OpenObjectiveIn(It->Actions, Save, Tracked);
			if (!Objective.IsNone())
			{
				View.Markers.Add({ It->GetActorLocation(), ObjectiveTextOf(*Tracked, Objective), EMeridianMapMarkerKind::Objective });
			}
		}

		TArray<const FMeridianMapMarker*> Objectives;
		View.Bounds = FBox(ForceInit);
		View.Bounds += View.PlayerLocation;
		for (const FMeridianMapMarker& Marker : View.Markers)
		{
			View.Bounds += Marker.Location;
			if (Marker.Kind == EMeridianMapMarkerKind::Objective)
			{
				Objectives.Add(&Marker);
			}
		}
		View.Bounds = View.Bounds.ExpandBy(FVector(800.0f, 800.0f, 0.0f));
		const FVector Location = View.PlayerLocation;
		Objectives.Sort([&Location](const FMeridianMapMarker& A, const FMeridianMapMarker& B)
		{
			return FVector::DistSquared(A.Location, Location) < FVector::DistSquared(B.Location, Location);
		});
		for (const FMeridianMapMarker* Marker : Objectives)
		{
			View.Directions.Add(FText::Format(NSLOCTEXT("Meridian", "ObjectiveDirection", "{0}: {1}"), Marker->Label, DirectionText(Location, Marker->Location)));
		}
		return View;
	}

	FName ReviewJournalObjective()
	{
		return TEXT("ReviewJournal");
	}

	FText TabName(EMeridianFieldBookTab Tab)
	{
		switch (Tab)
		{
		case EMeridianFieldBookTab::Journal: return NSLOCTEXT("Meridian", "TabJournal", "Journal");
		case EMeridianFieldBookTab::Inventory: return NSLOCTEXT("Meridian", "TabInventory", "Inventory");
		case EMeridianFieldBookTab::Map: return NSLOCTEXT("Meridian", "TabMap", "Map");
		case EMeridianFieldBookTab::Train: return NSLOCTEXT("Meridian", "TabTrain", "Train");
		case EMeridianFieldBookTab::Console: return NSLOCTEXT("Meridian", "TabConsole", "Hub console");
		}
		return FText::GetEmpty();
	}

	FText CategoryName(EMeridianItemCategory Category)
	{
		switch (Category)
		{
		case EMeridianItemCategory::QuestEvidence: return NSLOCTEXT("Meridian", "CatEvidence", "Quest evidence");
		case EMeridianItemCategory::Tool: return NSLOCTEXT("Meridian", "CatTool", "Tool");
		case EMeridianItemCategory::CraftingResource: return NSLOCTEXT("Meridian", "CatResource", "Crafting resource");
		case EMeridianItemCategory::Consumable: return NSLOCTEXT("Meridian", "CatConsumable", "Consumable");
		case EMeridianItemCategory::KeyCredential: return NSLOCTEXT("Meridian", "CatKey", "Key item");
		case EMeridianItemCategory::ResearchSample: return NSLOCTEXT("Meridian", "CatSample", "Research sample");
		case EMeridianItemCategory::WorldEquipment: return NSLOCTEXT("Meridian", "CatEquipment", "World equipment");
		}
		return FText::GetEmpty();
	}

	FText QuestCategoryName(EMeridianQuestCategory Category)
	{
		switch (Category)
		{
		case EMeridianQuestCategory::Main: return NSLOCTEXT("Meridian", "QuestMain", "Main mission");
		case EMeridianQuestCategory::Side: return NSLOCTEXT("Meridian", "QuestSide", "Side mission");
		case EMeridianQuestCategory::Character: return NSLOCTEXT("Meridian", "QuestCharacter", "Character story");
		case EMeridianQuestCategory::WorldState: return NSLOCTEXT("Meridian", "QuestWorldState", "World change");
		case EMeridianQuestCategory::Tutorial: return NSLOCTEXT("Meridian", "QuestTutorial", "Prologue");
		}
		return FText::GetEmpty();
	}

	FText PresetName(EMeridianPowerPreset Preset)
	{
		switch (Preset)
		{
		case EMeridianPowerPreset::Balanced: return NSLOCTEXT("Meridian", "PresetBalanced", "Balanced");
		case EMeridianPowerPreset::Survey: return NSLOCTEXT("Meridian", "PresetSurvey", "Survey");
		case EMeridianPowerPreset::Cold: return NSLOCTEXT("Meridian", "PresetCold", "Cold");
		case EMeridianPowerPreset::Workshop: return NSLOCTEXT("Meridian", "PresetWorkshop", "Workshop");
		case EMeridianPowerPreset::Speed: return NSLOCTEXT("Meridian", "PresetSpeed", "Speed");
		}
		return FText::GetEmpty();
	}
}

const FMeridianContentCatalog& UMeridianFieldBookSubsystem::GetCatalog()
{
	if (!bCatalogLoaded)
	{
		bCatalogLoaded = true;
		TArray<UObject*> Loaded;
		TArray<FString> Errors;
		Catalog = MeridianContent::LoadProjectCatalog(Loaded, Errors);
		LoadedDefinitions.Append(Loaded);
		for (const FString& Error : Errors)
		{
			UE_LOG(LogMeridian, Warning, TEXT("Field Book: %s"), *Error);
		}
		UE_LOG(LogMeridian, Log, TEXT("Field Book: %d definitions (%d quests, %d worlds, %d dialogues)"), Catalog.Num(), Catalog.Quests.Num(),
			Catalog.Worlds.Num(), Catalog.Dialogues.Num());
	}
	return Catalog;
}

FMeridianSaveData* UMeridianFieldBookSubsystem::Profile() const
{
	return MeridianProfile::GetActive(this);
}

const UMeridianItemDefinition* UMeridianFieldBookSubsystem::FindItem(FName ItemId)
{
	return MeridianFieldBook::FindItemDef(GetCatalog(), ItemId);
}

FMeridianJournalView UMeridianFieldBookSubsystem::GetJournal()
{
	const FMeridianSaveData* Save = Profile();
	return Save ? MeridianFieldBook::BuildJournal(*Save, GetCatalog()) : FMeridianJournalView();
}

FMeridianInventoryView UMeridianFieldBookSubsystem::GetInventory(const FMeridianInventoryFilter& Filter)
{
	const FMeridianSaveData* Save = Profile();
	return Save ? MeridianFieldBook::BuildInventory(*Save, GetCatalog(), Filter) : FMeridianInventoryView();
}

FMeridianMapView UMeridianFieldBookSubsystem::GetMap()
{
	const FMeridianSaveData* Save = Profile();
	const UWorld* World = GetGameInstance()->GetWorld();
	if (!Save || !World)
	{
		return FMeridianMapView();
	}
	const APlayerController* Controller = World->GetFirstPlayerController();
	return MeridianFieldBook::BuildMap(*World, Controller ? Controller->GetPawn() : nullptr, *Save, GetCatalog());
}

FMeridianTrainView UMeridianFieldBookSubsystem::GetTrain()
{
	const FMeridianSaveData* Save = Profile();
	return Save ? MeridianFieldBook::BuildTrain(*Save) : FMeridianTrainView();
}

FMeridianConsoleView UMeridianFieldBookSubsystem::GetConsole()
{
	const FMeridianSaveData* Save = Profile();
	return Save ? MeridianFieldBook::BuildConsole(*Save, GetCatalog()) : FMeridianConsoleView();
}

FMeridianResult UMeridianFieldBookSubsystem::TrackQuest(FName QuestId)
{
	FMeridianSaveData* Save = Profile();
	if (!Save)
	{
		return FMeridianResult::Fail(EMeridianReason::NoActiveProfile);
	}
	if (Save->WorldProgress.QuestLog.GetQuestState(QuestId) != EMeridianQuestState::Active)
	{
		return FMeridianResult::Fail(EMeridianReason::QuestNotActive, QuestId.ToString());
	}
	Save->WorldProgress.TrackedQuestId = QuestId;
	UE_LOG(LogMeridian, Log, TEXT("Field Book: tracking %s"), *QuestId.ToString());
	return FMeridianResult::Ok();
}

FMeridianResult UMeridianFieldBookSubsystem::StoreItem(FName ItemId)
{
	FMeridianSaveData* Save = Profile();
	const UWorld* World = GetGameInstance()->GetWorld();
	const APlayerController* Controller = World ? World->GetFirstPlayerController() : nullptr;
	const AMeridianCharacter* Character = Controller ? Cast<AMeridianCharacter>(Controller->GetPawn()) : nullptr;
	const UMeridianItemDefinition* Item = FindItem(ItemId);
	if (!Save || !Character || !Item)
	{
		return FMeridianResult::Fail(Save ? EMeridianReason::NotFound : EMeridianReason::NoActiveProfile, ItemId.ToString());
	}
	if (Save->Player.CurrentWorldId != MeridianTags::World_W00_Meridian)
	{
		return FMeridianResult::Fail(EMeridianReason::InteractionRejected, TEXT("storage is in the Meridian"));
	}
	const int32 Quantity = MeridianInventory::GetQuantity(Save->Player.Inventory.Carried, ItemId);
	return Character->Inventory->MoveToMeridianStorage(const_cast<UMeridianItemDefinition*>(Item), Quantity);
}

FMeridianResult UMeridianFieldBookSubsystem::TakeItem(FName ItemId)
{
	FMeridianSaveData* Save = Profile();
	const UWorld* World = GetGameInstance()->GetWorld();
	const APlayerController* Controller = World ? World->GetFirstPlayerController() : nullptr;
	const AMeridianCharacter* Character = Controller ? Cast<AMeridianCharacter>(Controller->GetPawn()) : nullptr;
	const UMeridianItemDefinition* Item = FindItem(ItemId);
	if (!Save || !Character || !Item)
	{
		return FMeridianResult::Fail(Save ? EMeridianReason::NotFound : EMeridianReason::NoActiveProfile, ItemId.ToString());
	}
	if (Save->Player.CurrentWorldId != MeridianTags::World_W00_Meridian)
	{
		return FMeridianResult::Fail(EMeridianReason::InteractionRejected, TEXT("storage is in the Meridian"));
	}
	const int32 Stored = MeridianInventory::GetQuantity(Save->Player.Inventory.Stored, ItemId);
	const int32 Room = FMath::Max(0, Item->MaxStack - MeridianInventory::GetQuantity(Save->Player.Inventory.Carried, ItemId));
	return Character->Inventory->TakeFromMeridianStorage(const_cast<UMeridianItemDefinition*>(Item), FMath::Max(1, FMath::Min(Stored, Room)));
}

FMeridianResult UMeridianFieldBookSubsystem::ChoosePowerPreset(EMeridianPowerPreset Preset)
{
	const FMeridianSaveData* Save = Profile();
	if (!Save)
	{
		return FMeridianResult::Fail(EMeridianReason::NoActiveProfile);
	}
	if (!MeridianFieldBook::BuildTrain(*Save).bCanCommand)
	{
		return FMeridianResult::Fail(EMeridianReason::InteractionRejected, TEXT("the power plan is set aboard the train"));
	}
	MeridianTrainCommand::SetPreset(GetGameInstance()->GetWorld(), Preset);
	return FMeridianResult::Ok();
}

void UMeridianFieldBookSubsystem::NoteJournalOpened()
{
	const FMeridianSaveData* Save = Profile();
	UMeridianQuestSubsystem* Quests = GetGameInstance()->GetSubsystem<UMeridianQuestSubsystem>();
	if (!Save || !Quests)
	{
		return;
	}
	const FName Review = MeridianFieldBook::ReviewJournalObjective();
	TArray<FName> Active;
	for (const TPair<FName, FMeridianQuestRecord>& Record : Save->WorldProgress.QuestLog.Quests)
	{
		const EMeridianObjectiveState State = Record.Value.Objectives.FindRef(Review);
		if (Record.Value.State == EMeridianQuestState::Active && Record.Value.Objectives.Contains(Review)
			&& (State == EMeridianObjectiveState::Active || State == EMeridianObjectiveState::Available))
		{
			Active.Add(Record.Key);
		}
	}
	for (const FName QuestId : Active)
	{
		if (UMeridianQuestDefinition* Quest = Quests->FindQuestDefinition(QuestId))
		{
			Quests->CompleteObjective(Quest, Review);
		}
	}
}
