#include "MeridianSliceMaps.h"
#include "EngineUtils.h"
#include "MeridianGrayboxBuilder.h"
#include "Core/MeridianGameplayTags.h"
#include "Dev/MeridianSliceSpec.h"
#include "Game/MeridianInteractableActor.h"
#include "Dive/MeridianDiveActors.h"
#include "Train/MeridianTrainActors.h"
#include "Dream/MeridianDreamActors.h"
#include "Dream/MeridianGravityRoom.h"
#include "Components/BoxComponent.h"
#include "Game/MeridianObjectiveVolume.h"
#include "Ecology/MeridianWildlifeActors.h"
#include "House/MeridianHouseActors.h"
#include "Stealth/MeridianNetworkActors.h"
#include "Stealth/MeridianSecurityDetector.h"
#include "Vehicle/MeridianVehicle.h"
#include "Components/StaticMeshComponent.h"
#include "Game/MeridianFrontEndSubsystem.h"
#include "Game/MeridianMenuGameMode.h"
#include "GameFramework/WorldSettings.h"
#include "Engine/World.h"

using namespace MeridianGraybox;

namespace
{
	bool BuildHub(const FMeridianSliceContent& S)
	{
		FMeridianGrayboxBuilder B(TEXT("/Game/Hub_Meridian/L_Meridian_Hub"), -1000.0f);
		B.Lighting();

		// Arrival Concourse and Eight-Gate Rotunda (only two gates in the slice).
		B.Box(TEXT("Concourse_Floor"), FVector(0, 0, -25), FVector(4000, 4000, 50));
		B.Box(TEXT("Rotunda_BackWall"), FVector(0, 1950, 300), FVector(3000, 100, 600));
		B.Arrival(FVector(0, -1500, 110), 90.0f, MeridianTags::Arrival_Hub_Main);
		B.Volume(TEXT("Hub_ArrivalStart"), FVector(0, -1500, 100), FVector(300, 300, 200),
			{ StartQuest(S.StationBetween), Message(TEXT("The Meridian. Find your bearings.")) });
		B.Volume(TEXT("Hub_ConcourseCentre"), FVector(0, -700, 100), FVector(500, 200, 200),
			{ Objective(S.StationBetween, TEXT("ReachConcourse"), false) });

		B.Interactable(TEXT("StationKeeper"), FVector(500, -500, 95), FVector(80, 80, 190), TEXT("Talk"), TEXT("Station Keeper"),
			{ Objective(S.StationBetween, TEXT("MeetStationKeeper"), false), Dialogue(S.KeeperIntro) });
		B.Interactable(TEXT("GatePanel"), FVector(-300, 800, 60), FVector(60, 30, 120), TEXT("Inspect"), TEXT("Gate control panel"),
			{ Objective(S.StationBetween, TEXT("InspectBrokenGate")) });
		B.Interactable(TEXT("PowerCoupling"), FVector(-1200, 400, 75), FVector(80, 80, 150), TEXT("Restore"), TEXT("Power coupling"),
			{ Objective(S.StationBetween, TEXT("RestorePowerPath")), Message(TEXT("Power returns to the rotunda.")) });
		B.Box(TEXT("JournalTable"), FVector(1200, -1000, 40), FVector(120, 80, 80));
		B.Interactable(TEXT("ExpeditionJournal"), FVector(1200, -1000, 90), FVector(50, 40, 20), TEXT("Read"), TEXT("Expedition journal"),
			{ Objective(S.StationBetween, TEXT("ReviewJournal"), false), Message(TEXT("Journal: the gate symbols match the old survey maps. Your Field Book [FieldBook] keeps the journal, the inventory and the map.")),
			  OpenFieldBook(TEXT("Journal")) });
		B.Interactable(TEXT("MapTable"), FVector(0, 300, 60), FVector(300, 200, 120), TEXT("Study"), TEXT("Navigation table"),
			{ Message(TEXT("The navigation table wakes: every route the Meridian knows, and where to go next.")), OpenFieldBook(TEXT("Console")) });
		B.Interactable(TEXT("Workshop"), FVector(1300, 600, 80), FVector(200, 100, 160), TEXT("Use"), TEXT("Workshop bench"),
			{ Save(), RestoreCharges(), Message(TEXT("Equipment checked.")) });

		AMeridianInteractableActor* EchoesGate = B.Interactable(TEXT("EchoesGate"), FVector(-500, 1500, 200), FVector(400, 60, 400), TEXT("Activate"), TEXT("Echoes Gate"),
			{ Objective(S.StationBetween, TEXT("ActivateEchoesGate"), false), StartQuest(S.RootsThroughStone), Travel(MeridianTags::World_W01_Echoes) });
		EchoesGate->Conditions = { ObjectiveDone(S.StationBetween, TEXT("RestorePowerPath")) };
		EchoesGate->ConditionFailedMessage = FText::FromString(TEXT("The gate is dark. Restore the power path first."));

		B.Interactable(TEXT("LastSignalGate"), FVector(500, 1500, 200), FVector(400, 60, 400), TEXT("Activate"), TEXT("Last Signal Gate"),
			{ StartQuest(S.DistrictWithoutName), Travel(MeridianTags::World_W02_LastSignal) });
		B.Interactable(TEXT("HouseGate"), FVector(1300, 1500, 200), FVector(400, 60, 400), TEXT("Activate"), TEXT("House Gate"),
			{ StartQuest(S.TheInheritance), Travel(MeridianTags::World_W03_House) });
		B.Interactable(TEXT("WildEarthGate"), FVector(-1300, 1500, 200), FVector(400, 60, 400), TEXT("Activate"), TEXT("Wild Earth Gate"),
			{ StartQuest(S.BrokenCorridor), Travel(MeridianTags::World_W04_WildEarth) });
		B.Interactable(TEXT("DeepBlueGate"), FVector(-1800, 1100, 200), FVector(60, 400, 400), TEXT("Activate"), TEXT("Deep Blue Gate"),
			{ StartQuest(S.DescentWindow), Travel(MeridianTags::World_W05_DeepBlue) });
		B.Interactable(TEXT("TrainGate"), FVector(1800, 1100, 200), FVector(60, 400, 400), TEXT("Activate"), TEXT("Last Train Gate"),
			{ StartQuest(S.TheYard), Travel(MeridianTags::World_W06_LastTrain) });
		B.Interactable(TEXT("DreamwalkerGate"), FVector(-1200, -1500, 200), FVector(400, 60, 400), TEXT("Activate"), TEXT("Dreamwalker Gate"),
			{ StartQuest(S.FloatingSea), Travel(MeridianTags::World_W07_Dreamwalker) });
		B.Interactable(TEXT("PrimevalGate"), FVector(1200, -1500, 200), FVector(400, 60, 400), TEXT("Activate"), TEXT("Primeval Gate"),
			{ StartQuest(S.BeforeTheMap), Travel(MeridianTags::World_W08_Primeval) });

		// Chapter 8 finale in the hub: archive the basin's research; the Workshop opens with the field equipment.
		AMeridianInteractableActor* Archive8 = B.Interactable(TEXT("PrimevalArchiveDesk"), FVector(-1700, -1100, 60), FVector(200, 100, 120), TEXT("Archive"),
			TEXT("Primeval research archive"), { Objective(S.GuardianOfTheBasin, TEXT("ArchiveTheBasin")), StartQuest(S.Convergence), Save() });
		Archive8->Conditions = { ObjectiveDone(S.GuardianOfTheBasin, TEXT("ReturnThroughGate")) };
		Archive8->ConditionFailedMessage = FText::FromString(TEXT("Empty drawers, labelled in a hand you don't know: 'Basin. Before the map.'"));
		AMeridianInteractableActor* WorkshopDoor = B.Interactable(TEXT("WorkshopDoor"), FVector(600, -1950, 200), FVector(400, 60, 400), TEXT("Open"),
			TEXT("Workshop"), { Message(TEXT("The workshop opens. The basin's field kit hangs by the bench, ready for the next survey.")) });
		WorkshopDoor->Conditions = { QuestDone(S.GuardianOfTheBasin) };
		WorkshopDoor->ConditionFailedMessage = FText::FromString(TEXT("The workshop is locked. Its tools wait for the last expedition's kit."));

		// The finale: the worlds overlap inside the Meridian; decide at the table, commit at the core, then the epilogue.
		AMeridianObjectiveVolume* Overlap = B.Volume(TEXT("SeeTheOverlap"), FVector(0, -300, 100), FVector(500, 200, 200),
			{ Objective(S.Convergence, TEXT("SeeTheOverlap"), false),
			  Message(TEXT("Roots through the concourse floor, rain falling from nowhere, a rail line running into the wall. The worlds are overlapping.")) });
		Overlap->Conditions = { QuestActive(S.Convergence) };
		Overlap->bOnce = false;
		B.RoomState(TEXT("OverlapRoots"), FVector(-900, -600, 40), FVector(500, 80, 80), { QuestActive(S.Convergence) }, false);
		B.RoomState(TEXT("OverlapRail"), FVector(900, -300, 10), FVector(80, 900, 20), { QuestActive(S.Convergence) }, false);
		B.RoomState(TEXT("OverlapRain"), FVector(300, -1000, 300), FVector(100, 100, 600), { QuestActive(S.Convergence) }, false);
		AMeridianInteractableActor* Table = B.Interactable(TEXT("ConvergenceTable"), FVector(1600, -700, 60), FVector(200, 120, 120), TEXT("Decide"),
			TEXT("Convergence table"), { Objective(S.Convergence, TEXT("OpenTheConvergence"), false), Dialogue(S.ConvergenceDecision) });
		Table->Conditions = { WorldStateIs(TEXT("Dreamwalker_RuleMastery"), TEXT("Mastered")), QuestActive(S.Convergence) };
		Table->ConditionFailedMessage = FText::FromString(TEXT("The table shows the network holding its breath. It is not time yet."));
		AMeridianInteractableActor* Core = B.Interactable(TEXT("ConvergenceCore"), FVector(1600, -1000, 60), FVector(120, 120, 120), TEXT("Commit"),
			TEXT("Convergence core"), { Objective(S.Convergence, TEXT("CommitTheChoice"), false), Save(), ShowEpilogue() });
		Core->Conditions = { ObjectiveDone(S.Convergence, TEXT("OpenTheConvergence")), WorldStateIs(TEXT("Convergence_Choice"), TEXT("Undecided"), true) };
		Core->ConditionFailedMessage = FText::FromString(TEXT("The core waits for a decision at the table."));
		auto Ending = [&B, &S](const TCHAR* Label, const FVector& Center, const FVector& Size, const TCHAR* Family)
		{
			B.RoomState(Label, Center, Size, { QuestDone(S.Convergence), WorldStateIs(TEXT("Convergence_Choice"), Family) }, false);
		};
		Ending(TEXT("GateSeals"), FVector(0, 1700, 50), FVector(2000, 40, 100), TEXT("SeparatePaths"));
		Ending(TEXT("ThresholdArch"), FVector(0, 1200, 300), FVector(600, 60, 600), TEXT("SharedThreshold"));
		Ending(TEXT("ControlSpire"), FVector(0, 650, 400), FVector(100, 100, 800), TEXT("UnifiedControl"));

		// Chapter 7 finale in the hub: the Convergence map wakes the navigation table; the Navigation Gallery opens.
		AMeridianInteractableActor* Socket = B.Interactable(TEXT("InterfaceSocket"), FVector(500, 300, 60), FVector(120, 120, 120), TEXT("Install"),
			TEXT("Interface socket"), { Objective(S.ConvergenceInterface, TEXT("InstallInterface")), Save() });
		Socket->Conditions = { ObjectiveDone(S.ConvergenceInterface, TEXT("ReturnThroughGate")) };
		Socket->ConditionFailedMessage = FText::FromString(TEXT("A socket beside the navigation table, shaped for a map of more than one world."));
		AMeridianInteractableActor* Gallery = B.Interactable(TEXT("NavigationGalleryDoor"), FVector(1950, -1000, 200), FVector(60, 400, 400), TEXT("Open"),
			TEXT("Navigation gallery"), { Message(TEXT("The navigation gallery opens. Eight worlds turn slowly above the map table, and a ninth line runs through them all.")) });
		Gallery->Conditions = { QuestDone(S.ConvergenceInterface) };
		Gallery->ConditionFailedMessage = FText::FromString(TEXT("The navigation gallery is dark. Its map has nothing to show yet."));

		// Chapter 6 finale in the hub: the train docks at a new rail platform.
		AMeridianInteractableActor* Platform = B.Interactable(TEXT("RailPlatformConsole"), FVector(-900, 1150, 60), FVector(120, 120, 120), TEXT("Dock"),
			TEXT("Rail platform console"), { Objective(S.MovingSanctuary, TEXT("DockTheTrain")), Save() });
		Platform->Conditions = { ObjectiveDone(S.MovingSanctuary, TEXT("ReturnThroughGate")) };
		Platform->ConditionFailedMessage = FText::FromString(TEXT("The platform waits for a train that is still out on the line."));
		AMeridianInteractableActor* RailDoor = B.Interactable(TEXT("RailPlatformDoor"), FVector(-1800, 1950, 200), FVector(400, 60, 400), TEXT("Open"),
			TEXT("Rail platform"), { Message(TEXT("The rail platform opens. The train's lamps glow at the end of it.")) });
		RailDoor->Conditions = { QuestDone(S.MovingSanctuary) };
		RailDoor->ConditionFailedMessage = FText::FromString(TEXT("The rail platform is shuttered."));

		// Chapter 5 finale in the hub: the resonator stabilises the gates; the Observation Ring opens.
		AMeridianInteractableActor* Resonator = B.Interactable(TEXT("GateResonator"), FVector(900, 1150, 60), FVector(120, 120, 120), TEXT("Install"),
			TEXT("Gate resonator"), { Objective(S.SignalBelow, TEXT("InstallResonator")), Save() });
		Resonator->Conditions = { ObjectiveDone(S.SignalBelow, TEXT("ReturnThroughGate")) };
		Resonator->ConditionFailedMessage = FText::FromString(TEXT("An empty housing, shaped for something pressure-rated."));
		AMeridianInteractableActor* Ring = B.Interactable(TEXT("ObservationRingDoor"), FVector(1800, 1950, 200), FVector(400, 60, 400), TEXT("Open"),
			TEXT("Observation ring"), { Message(TEXT("The observation ring opens onto the space between the worlds.")) });
		Ring->Conditions = { QuestDone(S.SignalBelow) };
		Ring->ConditionFailedMessage = FText::FromString(TEXT("The observation ring is dark; the gates are not stable enough yet."));

		// Chapter 4 finale in the hub: report the findings; the Research Lab opens.
		AMeridianInteractableActor* Bench = B.Interactable(TEXT("ResearchBench"), FVector(-1500, 900, 60), FVector(200, 100, 120), TEXT("Report"),
			TEXT("Research bench"), { Objective(S.PatternInTracks, TEXT("ReportFindings")), Save() });
		Bench->Conditions = { ObjectiveDone(S.PatternInTracks, TEXT("ReturnThroughGate")) };
		Bench->ConditionFailedMessage = FText::FromString(TEXT("The bench is set for field data you have not brought back yet."));
		AMeridianInteractableActor* Lab = B.Interactable(TEXT("ResearchLabDoor"), FVector(-1950, -1000, 200), FVector(60, 400, 400), TEXT("Open"),
			TEXT("Research lab"), { Message(TEXT("The research lab opens. Specimen drawers line the walls, most still empty.")) });
		Lab->Conditions = { QuestDone(S.PatternInTracks) };
		Lab->ConditionFailedMessage = FText::FromString(TEXT("The research lab is sealed. Its instruments wait for field data."));

		// Chapter 3 finale in the hub: file the coordinates; the crew quarters open.
		AMeridianInteractableActor* Cartography = B.Interactable(TEXT("CartographyTable"), FVector(-1500, -300, 60), FVector(200, 120, 120), TEXT("File"),
			TEXT("Cartography table"), { Objective(S.PlanBeneathThePlan, TEXT("FileCoordinates")), Save() });
		Cartography->Conditions = { ObjectiveDone(S.PlanBeneathThePlan, TEXT("ReturnThroughGate")) };
		Cartography->ConditionFailedMessage = FText::FromString(TEXT("The charts stop at the edge of what you know."));
		AMeridianInteractableActor* Crew = B.Interactable(TEXT("CrewQuartersDoor"), FVector(0, -1950, 200), FVector(400, 60, 400), TEXT("Open"),
			TEXT("Crew quarters"), { Message(TEXT("The crew quarters open. Someone has left a kettle warm.")) });
		Crew->Conditions = { QuestDone(S.PlanBeneathThePlan) };
		Crew->ConditionFailedMessage = FText::FromString(TEXT("The crew quarters are locked from the inside."));

		// Chapter 2 finale in the hub: the transit console restores the Transit wing.
		AMeridianInteractableActor* TransitConsole = B.Interactable(TEXT("TransitConsole"), FVector(1500, -300, 60), FVector(120, 80, 120), TEXT("Restore"),
			TEXT("Transit console"), { Objective(S.RouteThatShouldNotExist, TEXT("RestoreTransitWing")), Save() });
		TransitConsole->Conditions = { ObjectiveDone(S.RouteThatShouldNotExist, TEXT("ReturnThroughGate")) };
		TransitConsole->ConditionFailedMessage = FText::FromString(TEXT("The console waits for a signal from a relay that is not answering."));
		AMeridianInteractableActor* TransitWing = B.Interactable(TEXT("TransitWingDoor"), FVector(1950, 0, 200), FVector(60, 400, 400), TEXT("Open"),
			TEXT("Transit wing"), { Message(TEXT("The transit wing opens. A railway map glows on the far wall.")) });
		TransitWing->Conditions = { WorldStateTrue(TEXT("Anchor_LastSignal_Restored")) };
		TransitWing->ConditionFailedMessage = FText::FromString(TEXT("The transit wing is dark."));

		AMeridianInteractableActor* Cradle = B.Interactable(TEXT("AnchorCradle"), FVector(0, 1000, 60), FVector(120, 120, 120), TEXT("Install"), TEXT("Anchor cradle"),
			{ Objective(S.ReturnToMeridian, TEXT("InstallAnchorFragment")), Save() });
		Cradle->Conditions = { ObjectiveDone(S.ObservatoryBelow, TEXT("RecoverAnchorFragment")) };
		Cradle->ConditionFailedMessage = FText::FromString(TEXT("An empty cradle. Something belongs here."));

		AMeridianInteractableActor* Archive = B.Interactable(TEXT("ArchiveWingDoor"), FVector(-1950, 0, 200), FVector(60, 400, 400), TEXT("Open"), TEXT("Archive wing"),
			{ Message(TEXT("The archive wing opens. Records line the walls.")) });
		Archive->Conditions = { WorldStateTrue(TEXT("Anchor_Echoes_Restored")) };
		Archive->ConditionFailedMessage = FText::FromString(TEXT("The archive wing is sealed."));

		// Chapter outcomes in the hub (decision 0016).
		// O1: the archive wing's exhibit shows what the Wayfinder protected in Echoes; a note in front of it names it.
		auto Exhibit = [&B, &S](const TCHAR* Priority, const FVector& Center, const FVector& Size, const TCHAR* Text)
		{
			const TArray<FMeridianDialogueCondition> When = { QuestDone(S.ReturnToMeridian), ChoiceIs(TEXT("Choice.W01.ArchivePriority"), Priority) };
			B.RoomState(FString(TEXT("ArchiveExhibit")) + Priority, Center, Size, When, false);
			AMeridianObjectiveVolume* Note = B.Volume(FString(TEXT("ArchiveExhibitNote")) + Priority, FVector(-1650, 450, 100), FVector(120, 120, 200), { Message(Text) });
			Note->Conditions = When;
		};
		Exhibit(TEXT("Preserved"), FVector(-1900, 450, 200), FVector(40, 300, 300),
			TEXT("Archive wing exhibit: rubbings from the sealed vaults hang in rows. The records themselves stay in Echoes, dry, where their people left them."));
		Exhibit(TEXT("Extracted"), FVector(-1850, 450, 60), FVector(120, 120, 120),
			TEXT("Archive wing exhibit: the star plate from the deep observatory rests on a plinth, still faintly cold."));
		Exhibit(TEXT("Stabilized"), FVector(-1850, 450, 40), FVector(200, 200, 80),
			TEXT("Archive wing exhibit: a survey model of the flooded chamber, shored with roots and stone. The site itself still stands."));
		// O2: where Last Signal's power went. Rerouted: a stabiliser ring over its gate. Kept for the survivors: their radio channel.
		B.RoomState(TEXT("LastSignalGateStabiliser"), FVector(500, 1500, 450), FVector(440, 80, 40), { ChoiceIs(TEXT("Choice.W02.DistrictPower"), TEXT("Gate")) }, false);
		AMeridianObjectiveVolume* GateHum = B.Volume(TEXT("LastSignalGateHum"), FVector(500, 1250, 100), FVector(200, 120, 200),
			{ Message(TEXT("The Last Signal gate hums steadier now, fed by a district that went dark for it.")) });
		GateHum->Conditions = { ChoiceIs(TEXT("Choice.W02.DistrictPower"), TEXT("Gate")) };
		B.RoomState(TEXT("SurvivorRadio"), FVector(1900, -550, 120), FVector(40, 100, 80), { ChoiceIs(TEXT("Choice.W02.DistrictPower"), TEXT("Survivors")) }, false);
		AMeridianObjectiveVolume* Channel = B.Volume(TEXT("SurvivorChannel"), FVector(1700, -550, 100), FVector(120, 120, 200),
			{ Message(TEXT("A radio by the transit wing, tuned to the market channel. Someone in Last Signal is reading out tonight's lamp rota.")) });
		Channel->Conditions = { ChoiceIs(TEXT("Choice.W02.DistrictPower"), TEXT("Survivors")) };
		// W06 trust (decision 0016 O4): a crew that trusts the Wayfinder offers support at the platform (a rest and save point).
		AMeridianInteractableActor* CrewSupport = B.Interactable(TEXT("TrainCrew"), FVector(-700, 1250, 95), FVector(80, 80, 190), TEXT("Talk"), TEXT("Mara's crew"),
			{ RestoreCharges(), Save(), Message(TEXT("Mara's crew checks your kit and refills your flasks. 'Come back in one piece.'")) });
		CrewSupport->Conditions = { QuestDone(S.MovingSanctuary), WorldStateAtLeast(TEXT("Train_Crew_Trust"), 6) };
		CrewSupport->ConditionFailedMessage = FText::FromString(TEXT("No one answers from the crew carriage."));

		return B.Save();
	}

	bool BuildEchoes(const FMeridianSliceContent& S)
	{
		FMeridianGrayboxBuilder B(TEXT("/Game/Worlds/W01_Echoes/L_W01_Echoes"), -800.0f);
		B.Lighting();

		// Canopy Approach.
		B.Box(TEXT("Canopy_Start"), FVector(0, 0, -25), FVector(1200, 1200, 50));
		B.Arrival(FVector(0, 0, 110), 0.0f, MeridianTags::Arrival_W01_CanopyApproach);
		B.Volume(TEXT("W01_ArrivalStart"), FVector(0, 0, 100), FVector(400, 400, 200),
			{ StartQuest(S.RootsThroughStone), Message(TEXT("Echoes of the Forgotten.")) });
		// Coming back after the archive choice (decision 0016 O1): the site shows what was protected.
		auto Revisit = [&B](const TCHAR* Priority, const TCHAR* Text)
		{
			AMeridianObjectiveVolume* Note = B.Volume(FString(TEXT("W01_Revisit")) + Priority, FVector(0, 0, 100), FVector(400, 400, 200), { Message(Text) });
			Note->Conditions = { ChoiceIs(TEXT("Choice.W01.ArchivePriority"), Priority) };
		};
		Revisit(TEXT("Preserved"), TEXT("Echoes again. Far below, the archive's vault doors are still shut tight against the water."));
		Revisit(TEXT("Extracted"), TEXT("Echoes again. Without its star plate, the deep observatory's instrument points at nothing."));
		Revisit(TEXT("Stabilized"), TEXT("Echoes again. The shored chamber holds; you can hear the water settling instead of rising."));
		B.Box(TEXT("Canopy_Path"), FVector(1150, 0, -25), FVector(1100, 400, 50));
		B.Interactable(TEXT("ExpeditionMarker"), FVector(700, 250, 100), FVector(40, 40, 200), TEXT("Inspect"), TEXT("Expedition marker"),
			{ Objective(S.RootsThroughStone, TEXT("InspectExpeditionMarker"), false), Message(TEXT("A survey team marked this route.")) });

		// Side path: Missing Survey Notes.
		B.Box(TEXT("Survey_Ledge"), FVector(1300, -700, -25), FVector(600, 600, 50));
		B.Interactable(TEXT("SurveyCamp"), FVector(1300, -650, 60), FVector(150, 150, 120), TEXT("Search"), TEXT("Abandoned survey camp"),
			{ StartQuest(S.MissingSurveyNotes, /*bRequired*/ true), Objective(S.MissingSurveyNotes, TEXT("FindSurveyCamp"), false) });
		AMeridianInteractableActor* Notes = B.Interactable(TEXT("SurveyNotes"), FVector(1450, -880, 20), FVector(40, 40, 40), TEXT("Take"), TEXT("Survey notes"),
			{ Objective(S.MissingSurveyNotes, TEXT("RecoverSurveyNotes")) });
		Notes->bSingleUse = true;

		// Sunlit Terraces: stairs up to the outer terrace.
		B.Stairs(TEXT("Terrace_Stairs"), FVector(1700, 0, 0), FVector(1, 0, 0), 600.0f, 300.0f, 400.0f);
		B.Box(TEXT("Outer_Terrace"), FVector(2900, 0, 275), FVector(1200, 1200, 50));
		B.Volume(TEXT("ReachOuterTerrace"), FVector(2700, 0, 400), FVector(300, 500, 150),
			{ Objective(S.RootsThroughStone, TEXT("ReachOuterTerrace"), false) });
		B.Interactable(TEXT("OuterEntrance"), FVector(3400, 0, 400), FVector(60, 300, 200), TEXT("Enter"), TEXT("Outer entrance"),
			{ Objective(S.RootsThroughStone, TEXT("FindOuterEntrance")), StartQuest(S.FloodedArchive),
			  Message(TEXT("Memory Vision awakened. Use it at a memory anchor [Ability].")) });

		// Flooded Archive: the two-observation Memory Vision puzzle.
		B.Box(TEXT("Archive_Floor"), FVector(4500, 0, 275), FVector(2000, 1200, 50));
		const TCHAR* AnchorText = TEXT("A memory anchor. Use Memory Vision [Ability].");
		for (const TPair<const TCHAR*, const TCHAR*>& Anchor : { TPair<const TCHAR*, const TCHAR*>(TEXT("MemoryAnchor_Sealing"), TEXT("ObserveSealingMemory")),
			TPair<const TCHAR*, const TCHAR*>(TEXT("MemoryAnchor_WaterLevel"), TEXT("ObserveWaterLevelMemory")) })
		{
			const float Y = FCString::Strstr(Anchor.Key, TEXT("Sealing")) ? 400.0f : -400.0f;
			AMeridianInteractableActor* Actor = B.Interactable(Anchor.Key, FVector(4200, Y, 400), FVector(80, 80, 200), TEXT("Examine"), TEXT("Memory anchor"),
				{ Message(AnchorText) });
			Actor->OwnedTags.AddTag(MeridianTags::AbilityTarget_MemoryAnchor);
			Actor->RespondsToAbility = MeridianTags::Ability_MemoryVision;
			Actor->AbilityActions = { Objective(S.FloodedArchive, Anchor.Value) };
		}
		B.Interactable(TEXT("ArchiveSeal"), FVector(5300, 0, 400), FVector(100, 400, 250), TEXT("Open"), TEXT("Archive seal"),
			{ Objective(S.FloodedArchive, TEXT("OpenArchiveSeal")), StartQuest(S.ObservatoryBelow) });
		B.Interactable(TEXT("SurveyBeacon"), FVector(4800, 500, 375), FVector(50, 50, 150), TEXT("Rest"), TEXT("Survey beacon"),
			{ RestoreCharges(), Save() });

		// Root Galleries: two narrow beams over a pit (falls recover to the last safe ground).
		B.Box(TEXT("RootBeam_A"), FVector(5800, 0, 275), FVector(600, 140, 50));
		B.Box(TEXT("RootBeam_B"), FVector(6400, 60, 275), FVector(600, 140, 50));

		// Deep Observatory.
		B.Box(TEXT("Observatory_Floor"), FVector(7500, 0, 275), FVector(1600, 1600, 50));
		B.Volume(TEXT("CrossRootGalleries"), FVector(7000, 0, 400), FVector(250, 700, 150),
			{ Objective(S.ObservatoryBelow, TEXT("CrossRootGalleries"), false) });
		B.Interactable(TEXT("CelestialInstrument"), FVector(7600, 0, 400), FVector(200, 200, 200), TEXT("Align"), TEXT("Celestial instrument"),
			{ Objective(S.ObservatoryBelow, TEXT("AlignInstrument")) });
		AMeridianInteractableActor* Fragment = B.Interactable(TEXT("AnchorFragment"), FVector(8000, -300, 330), FVector(40, 40, 40), TEXT("Take"), TEXT("Anchor fragment"),
			{ Objective(S.ObservatoryBelow, TEXT("RecoverAnchorFragment")), StartQuest(S.ReturnToMeridian), RestoreCharges(), Save(),
			  Message(TEXT("The first Anchor fragment. Return to The Meridian.")), Dialogue(S.ArchiveChoice) });
		Fragment->bSingleUse = true;
		B.Interactable(TEXT("ReturnGate"), FVector(8200, 500, 450), FVector(60, 300, 300), TEXT("Return"), TEXT("Gate to The Meridian"),
			{ Objective(S.ReturnToMeridian, TEXT("ReturnThroughGate"), false), Travel(MeridianTags::World_W00_Meridian) });

		// Side mission: Artifact Provenance (decision 0022). A tablet out of place on the terrace; Memory Vision shows where it came from.
		AMeridianInteractableActor* Tablet = B.Interactable(TEXT("ProvenanceTablet"), FVector(2600, 450, 345), FVector(60, 20, 90), TEXT("Examine"), TEXT("Carved tablet"),
			{ StartQuest(S.ArtifactProvenance, /*bRequired*/ true), Objective(S.ArtifactProvenance, TEXT("FindTheTablet"), false),
			  Message(TEXT("A carved tablet, set down here in a hurry, its writing turned toward the archive. Memory Vision [Ability] may show where it came from.")) });
		Tablet->OwnedTags.AddTag(MeridianTags::AbilityTarget_MemoryAnchor);
		Tablet->RespondsToAbility = MeridianTags::Ability_MemoryVision;
		Tablet->AbilityActions = { Objective(S.ArtifactProvenance, TEXT("ReadItsPast")),
			Message(TEXT("Memory: a researcher carries the tablet up out of the archive as the water rises, sets it down here, and goes back down for the others.")) };
		AMeridianInteractableActor* Plinth = B.Interactable(TEXT("ProvenancePlinth"), FVector(4700, -450, 340), FVector(80, 80, 80), TEXT("Place"), TEXT("Empty plinth"),
			{ Objective(S.ArtifactProvenance, TEXT("ReturnItToItsPlinth")), Message(TEXT("The tablet settles into its plinth. The archive's index has no gap now.")) });
		Plinth->Conditions = { ObjectiveDone(S.ArtifactProvenance, TEXT("ReadItsPast")) };
		Plinth->ConditionFailedMessage = FText::FromString(TEXT("An empty plinth, with a tablet-shaped mark in the dust."));

		// Side mission: Expedition Caches (decision 0024): the absent research team's story, in three caches.
		auto Cache = [&B, &S](const TCHAR* Label, const FVector& Center, const TCHAR* ObjectiveId, const TCHAR* Text)
		{
			B.Interactable(Label, Center, FVector(80, 60, 60), TEXT("Open"), TEXT("Expedition cache"),
				{ StartQuest(S.ExpeditionCaches), Objective(S.ExpeditionCaches, ObjectiveId, false), Message(Text) });
		};
		Cache(TEXT("CacheCanopy"), FVector(-400, 450, 30), TEXT("FindTheFirstCache"),
			TEXT("An expedition cache: rations, a camera, a note. 'Day 4. Water in the lower archive. We are moving the index up to the terrace.'"));
		Cache(TEXT("CacheLedge"), FVector(1100, -900, 30), TEXT("FindTheSecondCache"),
			TEXT("A second cache: survey pins and a damp logbook. 'Day 6. Sealed the archive behind us. Two of us are going down to the instrument.'"));
		Cache(TEXT("CacheObservatory"), FVector(7300, -650, 330), TEXT("FindTheLastCache"),
			TEXT("The last cache, under the instrument: two bedrolls, one slept in. 'Day 9. It turns at night. We are close to understanding'. The note stops there."));

		return B.Save();
	}
}

namespace
{
	/**
	 * Last Signal graybox (Docs/Design/W02_LastSignal_Data.md): Transit Underpass -> Neon Market Canyon ->
	 * camera checkpoint or flooded service tunnel -> service yard -> Relay Tower (hacked front door or
	 * powered-down maintenance door) -> transit platform with the relay and the return gate.
	 */
	bool BuildLastSignal(const FMeridianSliceContent& S)
	{
		FMeridianGrayboxBuilder B(TEXT("/Game/Worlds/W02_LastSignal/L_W02_LastSignal"), -1000.0f);
		B.Lighting();
		const FGameplayTag Hijack = MeridianTags::Ability_SignalHijack;

		auto Node = [&B, Hijack](const TCHAR* Label, const FVector& Center, const TCHAR* Name, EMeridianHijackEffect Effect, float Seconds,
			TArray<AActor*> Targets, TArray<FMeridianGameplayAction> OnHijack)
		{
			AMeridianSignalNode* Node = B.InteractableOf<AMeridianSignalNode>(Label, Center, FVector(70, 70, 140), TEXT("Examine"), Name,
				{ Message(TEXT("A network node. Signal Hijack [Ability] can take it over for a moment.")) });
			Node->OwnedTags.AddTag(MeridianTags::AbilityTarget_SignalNode);
			Node->RespondsToAbility = Hijack;
			Node->Node.Effect = Effect;
			Node->Node.DurationSeconds = Seconds;
			for (AActor* Target : Targets)
			{
				Node->Targets.Add(Target);
			}
			Node->AbilityActions = MoveTemp(OnHijack);
			return Node;
		};

		// --- Transit Underpass (onboarding: rain, traffic, one visible camera that can be avoided) ---
		B.Box(TEXT("Underpass_Floor"), FVector(500, 0, -25), FVector(2000, 1200, 50));
		B.Box(TEXT("Underpass_WallN"), FVector(500, 650, 250), FVector(2000, 100, 500));
		B.Box(TEXT("Underpass_WallS"), FVector(500, -650, 250), FVector(2000, 100, 500));
		B.Box(TEXT("Underpass_Back"), FVector(-550, 0, 250), FVector(100, 1400, 500));
		B.Arrival(FVector(-300, 0, 110), 0.0f, MeridianTags::Arrival_W02_Entry);
		AMeridianObjectiveVolume* LitReturn = B.Volume(TEXT("W02_RevisitSurvivors"), FVector(-300, 0, 100), FVector(200, 300, 200),
			{ Message(TEXT("Last Signal again. The market is lit tonight: someone has strung lamps between the balconies.")) });
		LitReturn->Conditions = { ChoiceIs(TEXT("Choice.W02.DistrictPower"), TEXT("Survivors")) };
		AMeridianObjectiveVolume* DarkReturn = B.Volume(TEXT("W02_RevisitGate"), FVector(-300, 0, 100), FVector(200, 300, 200),
			{ Message(TEXT("Last Signal again. The district is dark, but the gate behind you hums steadier than before.")) });
		DarkReturn->Conditions = { ChoiceIs(TEXT("Choice.W02.DistrictPower"), TEXT("Gate")) };
		B.Volume(TEXT("W02_ArrivalStart"), FVector(-300, 0, 100), FVector(200, 300, 200),
			{ StartQuest(S.DistrictWithoutName), Message(TEXT("Last Signal. Rain, and a broadcast that repeats every eleven seconds.")) });
		FMeridianDetectorParams Onboarding;
		Onboarding.RangeCm = 900.0f;
		Onboarding.HalfAngleDegrees = 25.0f;
		AMeridianSecurityDetector* UnderpassCamera = B.Detector(TEXT("UnderpassCamera"), FVector(700, 590, 350), -90.0f, Onboarding, FVector(-300, 0, 110), 0.0f);
		UnderpassCamera->SensorPitchDegrees = -35.0f;
		UnderpassCamera->SweepDegrees = 35.0f;
		UnderpassCamera->SweepPeriodSeconds = 8.0f;
		B.Interactable(TEXT("PatrolNotice"), FVector(300, -580, 120), FVector(150, 20, 150), TEXT("Read"), TEXT("Patrol notice"),
			{ Objective(S.DistrictWithoutName, TEXT("ReadPatrolNotice"), false),
			  Message(TEXT("Patrols: one camera per corner, drones on a loop. Someone has written 'they still answer' underneath.")) });
		B.Volume(TEXT("ReachMarketCanyon"), FVector(1500, 0, 100), FVector(100, 500, 200),
			{ Objective(S.DistrictWithoutName, TEXT("ReachMarketCanyon"), false) });

		// --- Neon Market Canyon ---
		B.Box(TEXT("Market_Floor"), FVector(2750, 0, -25), FVector(2500, 2400, 50));
		B.Box(TEXT("Market_WallN"), FVector(2750, 1250, 400), FVector(2500, 100, 800));
		B.Box(TEXT("Market_WallS"), FVector(2750, -1250, 400), FVector(2500, 100, 800));
		B.Box(TEXT("Market_StallA"), FVector(2000, -300, 100), FVector(300, 200, 200));
		B.Box(TEXT("Market_StallB"), FVector(2900, 500, 100), FVector(300, 200, 200));
		B.Box(TEXT("Market_StallC"), FVector(3300, -200, 100), FVector(200, 300, 200));
		B.Interactable(TEXT("SignalReceiver"), FVector(2200, 700, 100), FVector(100, 100, 200), TEXT("Trace"), TEXT("Signal receiver"),
			{ Objective(S.DistrictWithoutName, TEXT("TraceRepeatingSignal")), StartQuest(S.BlindTheWatchers),
			  Message(TEXT("The broadcast resolves: a transit relay is calling the Meridian by name.")) });
		B.Interactable(TEXT("SurvivorBeacon"), FVector(2700, -1180, 100), FVector(80, 40, 160), TEXT("Listen"), TEXT("Survivor beacon"),
			{ StartQuest(S.SurvivorSignal, /*bRequired*/ true), Objective(S.SurvivorSignal, TEXT("FindSurvivorBeacon"), false),
			  Message(TEXT("A voice on a loop: 'Anyone on the network, answer from high ground.'")) });
		B.Stairs(TEXT("Market_RoofStairs"), FVector(1800, 1100, 0), FVector(1, 0, 0), 600.0f, 300.0f, 200.0f); // north side, x 1800..2400
		B.Box(TEXT("Market_RoofDeck"), FVector(2600, 1000, 275), FVector(400, 400, 50)); // y 800..1200, top at 300
		B.Interactable(TEXT("RooftopAntenna"), FVector(2650, 1100, 400), FVector(60, 60, 200), TEXT("Answer"), TEXT("Rooftop antenna"),
			{ Objective(S.SurvivorSignal, TEXT("AnswerFromAntenna")), Message(TEXT("You answer. Somewhere in the district, a light comes on.")) });
		FMeridianDetectorParams DroneSensor;
		DroneSensor.RangeCm = 800.0f;
		DroneSensor.HalfAngleDegrees = 25.0f;
		AMeridianSecurityDetector* Drone = B.Detector(TEXT("PatrolDrone"), FVector(2400, -500, 280), 0.0f, DroneSensor, FVector(1700, 0, 110), 0.0f);
		Drone->DisplayName = FText::FromString(TEXT("patrol drone"));
		Drone->SensorPitchDegrees = -45.0f;
		Drone->PatrolPoints = { FVector(2400, -500, 280), FVector(3400, -500, 280) };

		// --- The checkpoint (2.2): a camera watches the passage into the service yard ---
		B.Box(TEXT("Checkpoint_WallA"), FVector(4000, 800, 300), FVector(100, 800, 600));   // y 400..1200
		B.Box(TEXT("Checkpoint_WallB"), FVector(4000, -450, 300), FVector(100, 900, 600));  // y -900..0 (passage y 0..400; tunnel y -1200..-900)
		FMeridianDetectorParams CheckpointSensor;
		CheckpointSensor.RangeCm = 1300.0f;
		CheckpointSensor.HalfAngleDegrees = 28.0f;
		const FVector CheckpointRecovery(3300, 1050, 110); // outside the camera's cone, so a recovered player is not seen again
		AMeridianSecurityDetector* CheckpointCamera = B.Detector(TEXT("CheckpointCamera"), FVector(4300, 200, 400), 180.0f, CheckpointSensor, CheckpointRecovery, 0.0f);
		CheckpointCamera->SensorPitchDegrees = -15.0f;
		Node(TEXT("CheckpointNode"), FVector(3600, 950, 70), TEXT("Checkpoint camera node"), EMeridianHijackEffect::CameraLoop, 15.0f, { CheckpointCamera },
			{ Objective(S.BlindTheWatchers, TEXT("HijackCamera"), false), StartQuest(S.RelayTower) });

		// The flooded service tunnel: no hacking needed, but the water is live until its junction is isolated.
		B.Box(TEXT("Tunnel_Wall"), FVector(3850, -880, 150), FVector(500, 40, 300));
		AMeridianHazardVolume* LiveWater = B.Hazard(TEXT("LiveWater"), FVector(3850, -1050, 60), FVector(120, 150, 100),
			TEXT("The water is live. Isolate the tunnel junction first."), FVector(3400, -1050, 110), 0.0f);
		AMeridianPowerSwitch* TunnelJunction = B.InteractableOf<AMeridianPowerSwitch>(TEXT("TunnelJunction"), FVector(3550, -1200, 100),
			FVector(60, 40, 140), TEXT("Isolate"), TEXT("Tunnel power junction"));
		TunnelJunction->PoweredTargets.Add(LiveWater);

		// --- Service yard ---
		B.Box(TEXT("Yard_Floor"), FVector(5800, 0, -25), FVector(3600, 2400, 50));
		B.Box(TEXT("Yard_WallN"), FVector(5800, 1250, 300), FVector(3600, 100, 600));
		B.Box(TEXT("Yard_WallS"), FVector(5800, -1250, 300), FVector(3600, 100, 600));
		B.Volume(TEXT("ReachServiceYard"), FVector(4500, 0, 100), FVector(300, 1100, 200),
			{ Objective(S.BlindTheWatchers, TEXT("ReachServiceYard"), false), StartQuest(S.RelayTower) });

		// --- Relay Tower (2.3): front door by hijack, or the maintenance door by cutting its power ---
		B.Box(TEXT("Tower_WallN"), FVector(5700, 700, 600), FVector(1400, 100, 1200));
		B.Box(TEXT("Tower_WallS_W"), FVector(5300, -700, 600), FVector(600, 100, 1200));  // x 5000..5600
		B.Box(TEXT("Tower_WallS_E"), FVector(6150, -700, 600), FVector(500, 100, 1200));  // x 5900..6400 (maintenance door x 5600..5900)
		B.Box(TEXT("Tower_WallW_N"), FVector(5000, 425, 600), FVector(100, 550, 1200));   // front door y -150..150
		B.Box(TEXT("Tower_WallW_S"), FVector(5000, -425, 600), FVector(100, 550, 1200));
		B.Box(TEXT("Tower_WallE_N"), FVector(6400, 425, 600), FVector(100, 550, 1200));   // open doorway to the platform y -150..150
		B.Box(TEXT("Tower_WallE_S"), FVector(6400, -425, 600), FVector(100, 550, 1200));
		AMeridianDoor* FrontDoor = B.InteractableOf<AMeridianDoor>(TEXT("TowerFrontDoor"), FVector(5000, 0, 175), FVector(60, 300, 350), TEXT("Try"),
			TEXT("Tower door"), { Message(TEXT("Locked. The door answers to a network node.")) });
		AMeridianDoor* MaintenanceDoor = B.InteractableOf<AMeridianDoor>(TEXT("TowerMaintenanceDoor"), FVector(5750, -700, 175), FVector(300, 60, 350),
			TEXT("Try"), TEXT("Maintenance door"), { Message(TEXT("A magnetic lock. Its power runs from a junction nearby.")) });
		Node(TEXT("TowerDoorNode"), FVector(4800, 400, 70), TEXT("Tower door node"), EMeridianHijackEffect::DoorUnlock, 20.0f, { FrontDoor }, {});
		AMeridianSignalNode* Sealed = Node(TEXT("SealedRelayNode"), FVector(4800, -400, 70), TEXT("Sealed relay node"), EMeridianHijackEffect::DoorUnlock,
			20.0f, { FrontDoor }, {});
		Sealed->Node.bExposed = false; // isolated: explains itself, never hackable
		AMeridianPowerSwitch* TowerJunction = B.InteractableOf<AMeridianPowerSwitch>(TEXT("TowerJunction"), FVector(5300, -1150, 100), FVector(60, 40, 140),
			TEXT("Cut power"), TEXT("Tower maintenance junction"));
		TowerJunction->PoweredTargets.Add(MaintenanceDoor);
		B.Volume(TEXT("EnterRelayTower"), FVector(5700, 0, 100), FVector(550, 550, 200), { Objective(S.RelayTower, TEXT("EnterRelayTower"), false) });
		FMeridianDetectorParams TowerSensor;
		TowerSensor.RangeCm = 1100.0f;
		TowerSensor.HalfAngleDegrees = 25.0f;
		AMeridianSecurityDetector* TowerCamera = B.Detector(TEXT("TowerCamera"), FVector(6300, 600, 500), -135.0f, TowerSensor, FVector(4700, 0, 110), 0.0f);
		TowerCamera->SensorPitchDegrees = -30.0f;
		TowerCamera->SweepDegrees = 40.0f;
		TowerCamera->SweepPeriodSeconds = 8.0f;
		// The PA node sits outside, by the door: distract the camera inside before going in.
		Node(TEXT("TowerPANode"), FVector(4750, -100, 70), TEXT("Tower PA node"), EMeridianHijackEffect::Distraction, 12.0f, { TowerCamera }, {});
		B.Interactable(TEXT("MessageCapsule"), FVector(6200, -450, 100), FVector(60, 60, 60), TEXT("Recover"), TEXT("Encrypted message capsule"),
			{ Objective(S.RelayTower, TEXT("RecoverNetworkRecording")), StartQuest(S.RouteThatShouldNotExist), Save(),
			  Message(TEXT("The recording: a second account of the Convergence, from the network's side.")) });

		// --- Transit platform (2.4) ---
		B.Box(TEXT("Platform_Floor"), FVector(7000, 0, -25), FVector(1200, 1400, 50));
		B.Box(TEXT("Platform_WallE"), FVector(7650, 0, 300), FVector(100, 1400, 600));
		B.Interactable(TEXT("TransitRelay"), FVector(7000, 450, 100), FVector(150, 100, 200), TEXT("Activate"), TEXT("Transit relay"),
			{ StartQuest(S.RouteThatShouldNotExist, /*bRequired*/ true), Objective(S.RouteThatShouldNotExist, TEXT("ActivateTransitRelay")),
			  Message(TEXT("The relay wakes. Somewhere, a timetable updates for a line no map shows.")), Dialogue(S.DistrictPower) });
		// Where the district's power goes (decision 0016 O2), visible from the platform and on any later visit:
		// lamp strings over the market and the platform, or a conduit running to the gate. High up, clear of every route.
		const FMeridianDialogueCondition ForSurvivors = ChoiceIs(TEXT("Choice.W02.DistrictPower"), TEXT("Survivors"));
		const FMeridianDialogueCondition ForGate = ChoiceIs(TEXT("Choice.W02.DistrictPower"), TEXT("Gate"));
		B.RoomState(TEXT("MarketLampsNorth"), FVector(2750, 600, 650), FVector(2400, 30, 20), { ForSurvivors }, false);
		B.RoomState(TEXT("MarketLampsSouth"), FVector(2750, -600, 650), FVector(2400, 30, 20), { ForSurvivors }, false);
		B.RoomState(TEXT("PlatformLamps"), FVector(7000, -650, 400), FVector(1000, 20, 20), { ForSurvivors }, false);
		B.RoomState(TEXT("GateConduit"), FVector(7150, 650, 450), FVector(900, 40, 40), { ForGate }, false);
		AMeridianInteractableActor* ReturnGate = B.Interactable(TEXT("W02ReturnGate"), FVector(7450, 0, 200), FVector(60, 400, 400), TEXT("Step through"),
			TEXT("Return gate"), { Objective(S.RouteThatShouldNotExist, TEXT("ReturnThroughGate"), false), Travel(MeridianTags::World_W00_Meridian) });
		(void)ReturnGate;

		// Side mission: Hidden Broadcast (decision 0022). A junction still carrying a loop; its code is in a cache on the market roof.
		B.Interactable(TEXT("BroadcastJunction"), FVector(4400, -1050, 100), FVector(80, 60, 200), TEXT("Listen"), TEXT("Old broadcast junction"),
			{ StartQuest(S.HiddenBroadcast, /*bRequired*/ true), Objective(S.HiddenBroadcast, TEXT("FindTheJunction"), false),
			  Message(TEXT("A junction box still carrying a broadcast loop, locked behind a code. Someone kept codes in a cache on the market roof.")) });
		AMeridianInteractableActor* CodeCache = B.Interactable(TEXT("CodeCache"), FVector(2480, 880, 340), FVector(40, 40, 40), TEXT("Open"), TEXT("Code cache"),
			{ Objective(S.HiddenBroadcast, TEXT("FindTheCodeCache")), Message(TEXT("A tin of code strips. One is labelled with the junction's number.")) });
		CodeCache->Conditions = { QuestActive(S.HiddenBroadcast) };
		CodeCache->ConditionFailedMessage = FText::FromString(TEXT("A tin of code strips, all for junctions you have not found."));
		AMeridianInteractableActor* Playback = B.Interactable(TEXT("BroadcastPlayback"), FVector(4700, -1050, 100), FVector(60, 60, 120), TEXT("Play"), TEXT("Junction playback"),
			{ Objective(S.HiddenBroadcast, TEXT("PlayTheBroadcast")),
			  Message(TEXT("The loop plays: a calm announcer reading out the names of streets the network was told to forget.")) });
		Playback->Conditions = { ObjectiveDone(S.HiddenBroadcast, TEXT("FindTheCodeCache")) };
		Playback->ConditionFailedMessage = FText::FromString(TEXT("The playback wants a code."));

		// Every security device here plays the detection sting when it alerts (the asset audit found SW_Detected unused).
		const TSoftObjectPtr<USoundBase> DetectedSting(FSoftObjectPath(TEXT("/Game/Core/Audio/W02/SW_Detected.SW_Detected")));
		for (TActorIterator<AMeridianSecurityDetector> It(B.GetWorld()); It; ++It)
		{
			if (It->AlertSound.IsNull())
			{
				It->AlertSound = DetectedSting;
			}
		}

		// Side mission: Drone Salvage (decision 0024): two downed drones become a repeater on the platform.
		B.Interactable(TEXT("DownedDroneMarket"), FVector(2400, -1150, 40), FVector(120, 80, 50), TEXT("Salvage"), TEXT("Downed drone"),
			{ StartQuest(S.DroneSalvage), Objective(S.DroneSalvage, TEXT("SalvageTheMarketDrone"), false),
			  Message(TEXT("A downed drone, rotors cracked. Its radio board is still good.")) });
		B.Interactable(TEXT("DownedDroneYard"), FVector(6000, 1000, 40), FVector(120, 80, 50), TEXT("Salvage"), TEXT("Downed drone"),
			{ StartQuest(S.DroneSalvage), Objective(S.DroneSalvage, TEXT("SalvageTheYardDrone"), false),
			  Message(TEXT("Another drone in the yard, battery intact.")) });
		AMeridianInteractableActor* Repeater = B.Interactable(TEXT("RepeaterBench"), FVector(6700, -450, 100), FVector(100, 60, 120), TEXT("Build"), TEXT("Repeater bench"),
			{ Objective(S.DroneSalvage, TEXT("BuildTheRepeater")), Message(TEXT("The repeater crackles on: the market channel, faint but clear, all the way to the platform.")) });
		Repeater->Conditions = { ObjectiveDone(S.DroneSalvage, TEXT("SalvageTheMarketDrone")), ObjectiveDone(S.DroneSalvage, TEXT("SalvageTheYardDrone")) };
		Repeater->ConditionFailedMessage = FText::FromString(TEXT("A repeater needs a radio board and a battery: two drones' worth."));

		return B.Save();
	}

	/**
	 * The House That Remembers graybox (Docs/Design/W03_House_Data.md): front hall (safe exit) -> gallery ->
	 * drawing room / dining room / library -> hidden doorway (Spatial Echo) -> family wing patrolled by the
	 * presence -> attic stair that appears after 3.3 -> attic plan table.
	 */
	bool BuildHouse(const FMeridianSliceContent& S)
	{
		FMeridianGrayboxBuilder B(TEXT("/Game/Worlds/W03_House/L_W03_House"), -1000.0f);
		B.Lighting();
		const float H = 400.0f; // wall height
		auto WallX = [&B, H](const TCHAR* Label, float X, float Y0, float Y1) { B.Box(Label, FVector(X, (Y0 + Y1) * 0.5f, H * 0.5f), FVector(40, FMath::Abs(Y1 - Y0), H)); };
		auto WallY = [&B, H](const TCHAR* Label, float Y, float X0, float X1) { B.Box(Label, FVector((X0 + X1) * 0.5f, Y, H * 0.5f), FVector(FMath::Abs(X1 - X0), 40, H)); };

		B.Box(TEXT("House_Floor"), FVector(2600, 0, -25), FVector(6000, 4000, 50));

		// Front hall (arrival, safe exit).
		B.Arrival(FVector(250, 0, 110), 0.0f, MeridianTags::Arrival_W03_Entry);
		AMeridianObjectiveVolume* Remembers = B.Volume(TEXT("W03_RevisitPreserved"), FVector(250, 0, 100), FVector(150, 300, 200),
			{ Message(TEXT("The House knows you. Somewhere upstairs, a music box starts, then stops.")) });
		Remembers->Conditions = { ChoiceIs(TEXT("Choice.W03.MemoryThread"), TEXT("Preserved")) };
		AMeridianObjectiveVolume* AtRest = B.Volume(TEXT("W03_RevisitReleased"), FVector(250, 0, 100), FVector(150, 300, 200),
			{ Message(TEXT("The House is only a house now. Every clock in the hall tells the same time.")) });
		AtRest->Conditions = { ChoiceIs(TEXT("Choice.W03.MemoryThread"), TEXT("Released")) };
		B.Volume(TEXT("W03_ArrivalStart"), FVector(250, 0, 100), FVector(150, 300, 200),
			{ StartQuest(S.TheInheritance), Message(TEXT("The House That Remembers. The hall is warmer than the rain outside should allow.")) });
		WallX(TEXT("Hall_W"), 0, -600, 600);
		WallY(TEXT("Hall_N"), 600, 0, 1200);
		WallY(TEXT("Hall_S"), -600, 0, 1200);
		WallX(TEXT("Hall_E_N"), 1200, 150, 600);
		WallX(TEXT("Hall_E_S"), 1200, -600, -150);
		B.Interactable(TEXT("W03ReturnGate"), FVector(60, 0, 200), FVector(40, 400, 400), TEXT("Step through"), TEXT("Return gate"),
			{ Objective(S.PlanBeneathThePlan, TEXT("ReturnThroughGate"), false), Travel(MeridianTags::World_W00_Meridian) });
		B.Volume(TEXT("EnterFrontHall"), FVector(700, 0, 100), FVector(200, 500, 200), { Objective(S.TheInheritance, TEXT("EnterFrontHall"), false) });
		B.Interactable(TEXT("FloorPlan"), FVector(800, -500, 100), FVector(150, 80, 100), TEXT("Study"), TEXT("Annotated floor plan"),
			{ Objective(S.TheInheritance, TEXT("InspectFloorPlan")), GrantEvidence(TEXT("Evidence.W03.FloorPlan")),
			  Message(TEXT("The plan shows six rooms. Someone has pencilled a seventh, then rubbed it out.")) });
		B.Interactable(TEXT("HallWindow"), FVector(1150, 450, 200), FVector(40, 200, 200), TEXT("Look out"), TEXT("Hall window"),
			{ Objective(S.TheInheritance, TEXT("CompareWindowView")), StartQuest(S.ThreeRoomsOneDoor),
			  Message(TEXT("Outside, the house ends three rooms from here. Inside, it keeps going.")) });

		// Gallery and the three public rooms.
		WallY(TEXT("Gallery_N_W"), 600, 1200, 1650);
		WallY(TEXT("Gallery_N_E"), 600, 1950, 2400);
		WallY(TEXT("Gallery_S_W"), -600, 1200, 1650);
		WallY(TEXT("Gallery_S_E"), -600, 1950, 2400);
		WallX(TEXT("Gallery_E_N"), 2400, 150, 600);
		WallX(TEXT("Gallery_E_S"), 2400, -600, -150);
		WallX(TEXT("Drawing_W"), 1200, 600, 1800);
		WallX(TEXT("Drawing_E"), 2400, 600, 1800);
		WallY(TEXT("Drawing_N"), 1800, 1200, 2400);
		WallX(TEXT("Dining_W"), 1200, -1800, -600);
		WallX(TEXT("Dining_E"), 2400, -1800, -600);
		WallY(TEXT("Dining_S"), -1800, 1200, 2400);
		WallY(TEXT("Library_N"), 600, 2400, 3600);
		WallY(TEXT("Library_S"), -600, 2400, 3600);
		WallX(TEXT("Library_E_N"), 3600, 150, 600);
		WallX(TEXT("Library_E_S"), 3600, -600, -150);
		B.Interactable(TEXT("DrawingRoomPortrait"), FVector(1800, 1700, 150), FVector(200, 40, 200), TEXT("Examine"), TEXT("Family portrait"),
			{ Objective(S.ThreeRoomsOneDoor, TEXT("ClueDrawingRoom")), GrantEvidence(TEXT("Evidence.W03.PortraitGap")),
			  Message(TEXT("A family of four. The frame was made for five.")) });
		B.Interactable(TEXT("DiningPlaceSetting"), FVector(1800, -1500, 90), FVector(200, 100, 90), TEXT("Examine"), TEXT("Laid table"),
			{ Objective(S.ThreeRoomsOneDoor, TEXT("ClueDiningRoom")), GrantEvidence(TEXT("Evidence.W03.FifthPlace")),
			  Message(TEXT("Five places set. One chair faces the library wall.")) });
		B.Interactable(TEXT("LibraryLedger"), FVector(3300, -450, 100), FVector(120, 80, 100), TEXT("Read"), TEXT("Household ledger"),
			{ Objective(S.ThreeRoomsOneDoor, TEXT("ClueLibrary")), GrantEvidence(TEXT("Evidence.W03.LedgerPage")),
			  Message(TEXT("A page is cut out; the stub lists 'east room: linen, toys, a clock'. The library has no east room.")) });
		B.Interactable(TEXT("DrawingRoomCylinder"), FVector(1400, 1000, 90), FVector(60, 60, 60), TEXT("Play"), TEXT("Wax cylinder"),
			{ StartQuest(S.RecordedMessages, /*bRequired*/ true), Objective(S.RecordedMessages, TEXT("PlayDrawingRoomCylinder"), false),
			  Message(TEXT("A woman's voice: 'If you can hear this, the house has kept you too.'")) });

		// The hidden doorway in the library's east wall (Spatial Echo).
		AMeridianHiddenPassage* Hidden = B.InteractableOf<AMeridianHiddenPassage>(TEXT("HiddenDoorway"), FVector(3600, 0, 200), FVector(60, 300, 400),
			TEXT("Step through"), TEXT("Hidden doorway"), { Objective(S.ThreeRoomsOneDoor, TEXT("OpenHiddenDoor")), StartQuest(S.MissingOccupant) });
		Hidden->RevealAbility = MeridianTags::Ability_SpatialEcho;
		Hidden->RevealRadius = 900.0f;
		Hidden->RevealConditions = { ObjectiveDone(S.ThreeRoomsOneDoor, TEXT("ClueDrawingRoom")), ObjectiveDone(S.ThreeRoomsOneDoor, TEXT("ClueDiningRoom")),
			ObjectiveDone(S.ThreeRoomsOneDoor, TEXT("ClueLibrary")) };
		Hidden->RevealHint = FText::FromString(TEXT("The echo slides along the wall and fades. The rooms have not told you enough yet."));
		Hidden->RevealActions = { Objective(S.ThreeRoomsOneDoor, TEXT("RevealHiddenDoor"), false),
			Message(TEXT("The wall's outline doubles: a doorway the floor plan never showed.")) };
		Hidden->StartRevealedConditions = { ObjectiveDone(S.ThreeRoomsOneDoor, TEXT("RevealHiddenDoor")) };
		Hidden->StartOpenConditions = { ObjectiveDone(S.ThreeRoomsOneDoor, TEXT("OpenHiddenDoor")) };

		// Family wing: corridor, bedroom, nursery; the presence walks the corridor.
		WallY(TEXT("Wing_N_W"), 150, 3600, 4450);
		WallY(TEXT("Wing_N_E"), 150, 4750, 5400);
		WallY(TEXT("Wing_S_W"), -150, 3600, 4450);
		WallY(TEXT("Wing_S_E"), -150, 4750, 5400);
		WallX(TEXT("Bedroom_W"), 4200, 150, 1100);
		WallX(TEXT("Bedroom_E"), 5000, 150, 1100);
		WallY(TEXT("Bedroom_N"), 1100, 4200, 5000);
		WallX(TEXT("Nursery_W"), 4200, -1100, -150);
		WallX(TEXT("Nursery_E"), 5000, -1100, -150);
		WallY(TEXT("Nursery_S"), -1100, 4200, 5000);
		FMeridianDetectorParams PresenceSense;
		PresenceSense.RangeCm = 600.0f;
		PresenceSense.HalfAngleDegrees = 60.0f;
		PresenceSense.SecondsToAlert = 2.0f;
		AMeridianSecurityDetector* Presence = B.Detector(TEXT("Presence"), FVector(3900, 0, 100), 0.0f, PresenceSense, FVector(700, 0, 110), 0.0f);
		Presence->DisplayName = FText::FromString(TEXT("presence"));
		Presence->SensorPitchDegrees = 0.0f;
		Presence->PatrolPoints = { FVector(3900, 0, 100), FVector(5200, 0, 100) };
		Presence->PatrolSpeed = 110.0f;
		Presence->bRespectsReducedIntensity = true;
		Presence->SuspiciousWarning = FText::FromString(TEXT("The footsteps stop. Something in the corridor is listening."));
		Presence->AlertMessage = FText::FromString(TEXT("Something passes through you. You come to in the front hall, and the house is quiet again."));
		Presence->ReadoutLabel = FText::FromString(TEXT("Presence"));
		Presence->MovementCueSound = TSoftObjectPtr<USoundBase>(FSoftObjectPath(TEXT("/Game/Core/Audio/W03/SW_PresenceSteps.SW_PresenceSteps")));
		Presence->MovementCueInterval = 3.0f;
		// The pursuit (decision 0018 P2): noticed, it follows down the family wing, slower than you walk and through the
		// walls. The way out is the one you came in: through the hidden doorway into the library, a room it never enters.
		Presence->bPursues = true;
		Presence->PursuitSpeed = 330.0f;
		Presence->CatchRadiusCm = 100.0f;
		Presence->GiveUpSeconds = 4.0f;
		Presence->bPursuitBlockedByWalls = false;
		Presence->SafeZoneCentres = { FVector(3000, 0, 200) };
		Presence->SafeZoneExtents = { FVector(580, 580, 300) };
		Presence->PursuitMessage = FText::FromString(TEXT("The footsteps start again, faster, coming your way. Get back to the library."));
		Presence->EscapedMessage = FText::FromString(TEXT("The footsteps stop at the library door. Whatever walks the family wing does not come into the old house."));
		Presence->PursuitSound = TSoftObjectPtr<USoundBase>(FSoftObjectPath(TEXT("/Game/Core/Audio/W03/SW_PresenceRush.SW_PresenceRush")));
		B.Interactable(TEXT("FamilyClock"), FVector(4600, 1000, 150), FVector(80, 60, 220), TEXT("Stop"), TEXT("Family clock"),
			{ Objective(S.MissingOccupant, TEXT("StopTheClock")), StartQuest(S.PlanBeneathThePlan),
			  Message(TEXT("The clock stops at ten past four. Every clock in the house stops with it.")) });
		B.Interactable(TEXT("NurseryPhotograph"), FVector(4600, -1000, 120), FVector(80, 30, 80), TEXT("Study"), TEXT("Photograph"),
			{ Objective(S.MissingOccupant, TEXT("StudyPhotograph")), StartQuest(S.PlanBeneathThePlan),
			  Message(TEXT("A child at the hall window. Someone has scratched out the face beside her.")) });
		B.Interactable(TEXT("MusicBox"), FVector(4900, -800, 90), FVector(50, 40, 40), TEXT("Open"), TEXT("Music box"),
			{ Objective(S.MissingOccupant, TEXT("FindPersonalObject")), StartQuest(S.PlanBeneathThePlan),
			  Message(TEXT("The tune is the Meridian theme, slowed until it almost stops.")) });
		B.Interactable(TEXT("NurseryCylinder"), FVector(4300, -1000, 90), FVector(60, 60, 60), TEXT("Play"), TEXT("Wax cylinder"),
			{ Objective(S.RecordedMessages, TEXT("PlayNurseryCylinder")), Message(TEXT("The same voice, younger: 'They are measuring the rooms again.'")) });

		// The attic stair appears once the occupant's story is reconstructed (an authored room-state change).
		AMeridianRoomStateActor* AtticBlocker = B.RoomState(TEXT("AtticStairWall"), FVector(5380, 0, 200), FVector(40, 300, 400), { QuestDone(S.MissingOccupant) }, true);
		AtticBlocker->ChangeSound = TSoftObjectPtr<USoundBase>(FSoftObjectPath(TEXT("/Game/Core/Audio/W03/SW_RoomShift.SW_RoomShift")));
		AtticBlocker->ChangeMessage = FText::FromString(TEXT("At the end of the corridor, a wall settles into a stair that was not there a moment ago."));
		B.Stairs(TEXT("Attic_Stairs"), FVector(5400, 0, 0), FVector(1, 0, 0), 600.0f, 300.0f, 300.0f);
		B.Box(TEXT("Attic_Floor"), FVector(6500, 0, 275), FVector(1000, 1400, 50));
		B.Interactable(TEXT("AtticPlanTable"), FVector(6600, 0, 360), FVector(200, 150, 120), TEXT("Align"), TEXT("Hidden plan"),
			{ Objective(S.PlanBeneathThePlan, TEXT("AlignHiddenPlan")), Save(),
			  Message(TEXT("Laid over the old railway survey, the hidden plan becomes a route: coordinates for a line the Last Train once ran.")),
			  Dialogue(S.MemoryThread) });

		// Side mission: Object Histories (decision 0022). Three ordinary things remember the same evening.
		auto History = [&B, &S](const TCHAR* Label, const FVector& Center, const FVector& Size, const TCHAR* Name, const TCHAR* ObjectiveId, const TCHAR* Text)
		{
			B.Interactable(Label, Center, Size, TEXT("Touch"), Name, { StartQuest(S.ObjectHistories), Objective(S.ObjectHistories, ObjectiveId, false), Message(Text) });
		};
		History(TEXT("CoatStand"), FVector(400, 480, 100), FVector(50, 50, 200), TEXT("Coat stand"), TEXT("TouchTheCoatStand"),
			TEXT("A travelling coat still on its hook, the pockets full of tickets for a train that left without it."));
		History(TEXT("ReadingLamp"), FVector(2100, 1200, 100), FVector(40, 40, 200), TEXT("Reading lamp"), TEXT("TouchTheReadingLamp"),
			TEXT("The lamp remembers burning all night beside a letter that was never finished."));
		History(TEXT("Sideboard"), FVector(1400, -1300, 60), FVector(150, 50, 120), TEXT("Sideboard"), TEXT("TouchTheSideboard"),
			TEXT("The sideboard remembers a hamper packed for a long journey, then unpacked, slowly, the next morning."));

		// Side mission: the Clock Mechanism (decision 0024): the gallery clock and its winding key.
		B.Interactable(TEXT("WindingKey"), FVector(2700, 450, 90), FVector(30, 20, 20), TEXT("Take"), TEXT("Winding key"),
			{ StartQuest(S.ClockMechanism), Objective(S.ClockMechanism, TEXT("FindTheWindingKey"), false),
			  Message(TEXT("A brass winding key, tagged 'gallery'.")) });
		AMeridianInteractableActor* GalleryClock = B.Interactable(TEXT("GalleryClock"), FVector(1500, 520, 120), FVector(60, 40, 240), TEXT("Wind"), TEXT("Gallery clock"),
			{ StartQuest(S.ClockMechanism), Objective(S.ClockMechanism, TEXT("WindTheGalleryClock")),
			  Message(TEXT("The clock takes the key, ticks, and strikes five. Every other clock in the house says four.")) });
		GalleryClock->Conditions = { ObjectiveDone(S.ClockMechanism, TEXT("FindTheWindingKey")) };
		GalleryClock->ConditionFailedMessage = FText::FromString(TEXT("A tall clock, stopped. The winding key is missing from its hook."));

		return B.Save();
	}

	/**
	 * Wild Earth graybox (Docs/Design/W04_WildEarth_Data.md): forest edge (deer herd, tracks) -> blocked
	 * migration corridor -> marsh (heron, moose, water, outflow valve, injured curlew) -> field station
	 * (generator, camera trap, lynx route, notebook, track casts).
	 */
	bool BuildWildEarth(const FMeridianSliceContent& S)
	{
		FMeridianGrayboxBuilder B(TEXT("/Game/Worlds/W04_WildEarth/L_W04_WildEarth"), -1000.0f);
		B.Lighting();
		B.Box(TEXT("Valley_Floor"), FVector(2000, -500, -25), FVector(7000, 7000, 50));

		// Forest edge.
		B.Arrival(FVector(0, 0, 110), 0.0f, MeridianTags::Arrival_W04_Entry);
		B.Volume(TEXT("W04_ArrivalStart"), FVector(0, 0, 100), FVector(200, 300, 200),
			{ StartQuest(S.BrokenCorridor), Message(TEXT("Wild Earth. Birdsong, and somewhere a herd that should have moved on weeks ago.")) });
		B.Interactable(TEXT("W04ReturnGate"), FVector(-400, 0, 200), FVector(60, 400, 400), TEXT("Step through"), TEXT("Return gate"),
			{ Objective(S.PatternInTracks, TEXT("ReturnThroughGate"), false), Travel(MeridianTags::World_W00_Meridian) });
		B.Volume(TEXT("ReachForestEdge"), FVector(600, 0, 100), FVector(200, 600, 200), { Objective(S.BrokenCorridor, TEXT("ReachForestEdge"), false) });
		AMeridianFieldSign* DeerTracks = B.InteractableOf<AMeridianFieldSign>(TEXT("DeerTracks"), FVector(900, 400, 20), FVector(120, 80, 20), TEXT("Read"),
			TEXT("Hoof prints"), { Objective(S.BrokenCorridor, TEXT("ReadDeerTracks"), false) });
		DeerTracks->SpeciesId = TEXT("RedDeer");
		DeerTracks->SpeciesName = FText::FromString(TEXT("Red deer"));
		DeerTracks->Kind = EMeridianSignKind::Track;
		B.Box(TEXT("Tree_A"), FVector(400, 900, 300), FVector(80, 80, 600));
		B.Box(TEXT("Tree_B"), FVector(1300, 700, 300), FVector(80, 80, 600));
		B.Box(TEXT("Tree_C"), FVector(200, -700, 300), FVector(80, 80, 600));

		FMeridianWildlifeParams DeerParams;
		DeerParams.Temperament = EMeridianTemperament::Skittish;
		DeerParams.AwarenessRadius = 1500.0f;
		DeerParams.ComfortRadius = 700.0f;
		AMeridianWildlife* Herd = B.Wildlife(TEXT("DeerHerd"), FVector(1300, -1200, 100), FVector(250, 80, 150), TEXT("RedDeer"), TEXT("Red deer"), DeerParams);
		Herd->PatrolPoints = { FVector(1000, -1200, 100), FVector(1800, -1000, 100) };
		Herd->Speed = 200.0f;
		Herd->RetreatPoint = FVector(500, -2000, 100);
		Herd->AlternatePatrolPoints = { FVector(1800, -1000, 100), FVector(2300, 0, 100), FVector(3300, 0, 100), FVector(4300, 0, 100) };
		Herd->AlternateWhen = { ObjectiveDone(S.PatternInTracks, TEXT("ClearCorridor")) };
		Herd->AlternateArrivalActions = { Objective(S.PatternInTracks, TEXT("HerdCrossesCorridor"), false), StartQuest(S.PatternInTracks),
			Message(TEXT("The herd threads through the reopened corridor, unhurried.")) };
		Herd->WaryMessage = FText::FromString(TEXT("The deer lift their heads and go still."));
		Herd->ReactMessage = FText::FromString(TEXT("The herd bolts for the trees. Too close."));

		// The blocked migration corridor (the habitat intervention).
		B.Box(TEXT("Corridor_RockN"), FVector(3000, 550, 200), FVector(1400, 100, 400));
		B.Box(TEXT("Corridor_RockS"), FVector(3000, -550, 200), FVector(1400, 100, 400));
		AMeridianRoomStateActor* Debris = B.RoomState(TEXT("CorridorDebris"), FVector(2700, 0, 150), FVector(200, 900, 300),
			{ ObjectiveDone(S.PatternInTracks, TEXT("ClearCorridor")) }, true);
		Debris->ChangeMessage = FText::FromString(TEXT("The corridor is open again."));
		B.Interactable(TEXT("InspectBlockage"), FVector(2450, 300, 80), FVector(80, 80, 160), TEXT("Inspect"), TEXT("Fallen fence and landslip"),
			{ Objective(S.BrokenCorridor, TEXT("InspectBlockage")), StartQuest(S.QuietWater),
			  Message(TEXT("A collapsed survey fence and a landslip block the deer's route. Clearing it will need the station's winch.")) });
		B.Interactable(TEXT("CorridorWinch"), FVector(2400, 0, 80), FVector(80, 80, 160), TEXT("Clear"), TEXT("Winch and pry bar"),
			{ Objective(S.PatternInTracks, TEXT("ClearCorridor")), Message(TEXT("You winch the fence posts clear and lever the rocks aside.")) });

		// Marsh: the heron (skittish), the moose (territorial), the water and its source.
		FMeridianWildlifeParams HeronParams;
		HeronParams.Temperament = EMeridianTemperament::Skittish;
		HeronParams.AwarenessRadius = 1600.0f;
		HeronParams.ComfortRadius = 900.0f;
		AMeridianWildlife* Heron = B.Wildlife(TEXT("Heron"), FVector(1500, -2600, 100), FVector(60, 60, 160), TEXT("Heron"), TEXT("Grey heron"), HeronParams);
		Heron->RetreatPoint = FVector(2200, -3600, 100);
		Heron->SightingActions = { Objective(S.QuietWater, TEXT("ObserveHeron"), false) };
		Heron->WaryMessage = FText::FromString(TEXT("The heron freezes, neck stretched, watching you."));
		Heron->ReactMessage = FText::FromString(TEXT("The heron lifts off with a hoarse croak."));
		FMeridianWildlifeParams MooseParams;
		MooseParams.Temperament = EMeridianTemperament::Territorial;
		MooseParams.AwarenessRadius = 1300.0f;
		MooseParams.ComfortRadius = 700.0f;
		AMeridianWildlife* Moose = B.Wildlife(TEXT("Moose"), FVector(300, -1800, 120), FVector(220, 90, 200), TEXT("Moose"), TEXT("Moose"), MooseParams);
		Moose->PatrolPoints = { FVector(200, -1800, 120), FVector(600, -2000, 120) };
		Moose->Speed = 80.0f;
		Moose->WaryMessage = FText::FromString(TEXT("The moose lowers its head and stares. Give it space."));
		Moose->ReactMessage = FText::FromString(TEXT("The moose bluff-charges! You scramble back out of its way."));
		B.Interactable(TEXT("MarshWater"), FVector(1100, -2300, 40), FVector(100, 100, 40), TEXT("Sample"), TEXT("Marsh water"),
			{ Objective(S.QuietWater, TEXT("SampleWater")), Message(TEXT("Cloudy, with a metallic film. Something upstream is leaking.")) });
		B.Interactable(TEXT("OutflowValve"), FVector(2600, -3000, 80), FVector(80, 80, 160), TEXT("Close"), TEXT("Station outflow valve"),
			{ Objective(S.QuietWater, TEXT("CloseOutflowValve")), StartQuest(S.FieldStation),
			  Message(TEXT("The valve squeals shut. Downstream, the film begins to thin.")) });
		B.Interactable(TEXT("InjuredCurlew"), FVector(-200, -1500, 40), FVector(60, 40, 40), TEXT("Check"), TEXT("Injured curlew"),
			{ StartQuest(S.InjuredCurlew, /*bRequired*/ true), Objective(S.InjuredCurlew, TEXT("FindInjuredBird"), false),
			  Message(TEXT("A curlew with a damaged wing, tangled in old fencing. The station will have a splint kit.")) });

		// Field station: walls keep the lynx route out of sight from inside.
		B.Box(TEXT("Station_WallN"), FVector(4000, -1700, 200), FVector(1600, 60, 400));
		B.Box(TEXT("Station_WallE"), FVector(4800, -2350, 200), FVector(60, 1300, 400));
		B.Box(TEXT("Station_WallS"), FVector(4000, -3000, 200), FVector(1600, 60, 400));
		B.Interactable(TEXT("StationGenerator"), FVector(3400, -1900, 80), FVector(120, 80, 160), TEXT("Restart"), TEXT("Station generator"),
			{ Objective(S.FieldStation, TEXT("RestoreStationPower")), Message(TEXT("The station hums back to life.")) });
		AMeridianCameraTrap* Trap = B.InteractableOf<AMeridianCameraTrap>(TEXT("CameraTrapPost"), FVector(3800, -1350, 80), FVector(40, 40, 160), TEXT("Place"),
			TEXT("Camera trap post"), { Objective(S.FieldStation, TEXT("PlaceCameraTrap")) });
		Trap->TriggerRadius = 450.0f;
		FMeridianWildlifeParams LynxParams;
		LynxParams.Temperament = EMeridianTemperament::Skittish;
		LynxParams.AwarenessRadius = 1200.0f;
		LynxParams.ComfortRadius = 600.0f;
		AMeridianWildlife* Lynx = B.Wildlife(TEXT("Lynx"), FVector(3400, -1000, 90), FVector(120, 50, 90), TEXT("Lynx"), TEXT("Eurasian lynx"), LynxParams);
		Lynx->PatrolPoints = { FVector(3400, -1000, 90), FVector(4300, -1000, 90) };
		Lynx->Speed = 160.0f;
		Lynx->RetreatPoint = FVector(4900, -200, 90);
		Lynx->bCalls = true;
		Lynx->CallSound = TSoftObjectPtr<USoundBase>(FSoftObjectPath(TEXT("/Game/Core/Audio/W04/SW_CallLynx.SW_CallLynx")));
		AMeridianFieldSign* LynxTracks = B.InteractableOf<AMeridianFieldSign>(TEXT("LynxTracks"), FVector(4100, -750, 20), FVector(100, 80, 20), TEXT("Read"),
			TEXT("Large cat prints"));
		LynxTracks->SpeciesId = TEXT("Lynx");
		LynxTracks->SpeciesName = FText::FromString(TEXT("Eurasian lynx"));
		LynxTracks->Kind = EMeridianSignKind::Track;
		AMeridianInteractableActor* Notebook = B.Interactable(TEXT("FieldNotebook"), FVector(3700, -2400, 90), FVector(80, 60, 30), TEXT("Review"), TEXT("Field notebook"),
			{ Objective(S.FieldStation, TEXT("ConfirmLynx")), StartQuest(S.PatternInTracks),
			  Message(TEXT("Lynx: confirmed (track, call, camera trap). Its territory has shifted four kilometres east in a month.")) });
		Notebook->Conditions = { HasEvidence(MeridianEcology::SignEvidenceId(TEXT("Lynx"), EMeridianSignKind::Track)),
			HasEvidence(MeridianEcology::SignEvidenceId(TEXT("Lynx"), EMeridianSignKind::Call)),
			HasEvidence(MeridianEcology::SignEvidenceId(TEXT("Lynx"), EMeridianSignKind::CameraTrap)) };
		Notebook->ConditionFailedMessage = FText::FromString(TEXT("Not confirmed yet: the notebook wants a track, a call and a camera-trap image."));
		AMeridianInteractableActor* Rescue = B.Interactable(TEXT("RescueCase"), FVector(3500, -2800, 60), FVector(100, 60, 60), TEXT("Take"), TEXT("Rescue case"),
			{ Objective(S.InjuredCurlew, TEXT("SplintWing")), Message(TEXT("You splint the curlew's wing and free it; it limps into the reeds.")) });
		Rescue->Conditions = { ObjectiveDone(S.InjuredCurlew, TEXT("FindInjuredBird")) };
		Rescue->ConditionFailedMessage = FText::FromString(TEXT("A splint kit and bandages. Nothing needs them yet."));
		B.Interactable(TEXT("TrackCastTable"), FVector(4100, -2500, 90), FVector(160, 100, 30), TEXT("Compare"), TEXT("Track casts"),
			{ Objective(S.PatternInTracks, TEXT("CompareTrackCasts")), GrantEvidence(TEXT("Evidence.W04.ThreeToedPrint")),
			  Message(TEXT("Among the deer casts, one print has three toes and no business being here.")) });

		// Side mission: Nest Survey (decision 0022). Count the plover nests from the stakes; closer than that flushes the birds.
		B.Interactable(TEXT("SurveyStakeA"), FVector(2200, 1800, 80), FVector(30, 30, 160), TEXT("Count"), TEXT("Survey stake"),
			{ StartQuest(S.NestSurvey), Objective(S.NestSurvey, TEXT("CountFromFirstStake"), false),
			  Message(TEXT("From the stake, through the scope: three eggs in the first scrape, the bird sitting tight.")) });
		B.Interactable(TEXT("SurveyStakeB"), FVector(3300, 1800, 80), FVector(30, 30, 160), TEXT("Count"), TEXT("Survey stake"),
			{ StartQuest(S.NestSurvey), Objective(S.NestSurvey, TEXT("CountFromSecondStake"), false),
			  Message(TEXT("Second scrape: four eggs, and the pair taking turns on them.")) });
		B.Box(TEXT("PloverNest"), FVector(2750, 2500, 5), FVector(60, 60, 10));
		B.Volume(TEXT("PloverNestTooClose"), FVector(2750, 2500, 100), FVector(350, 350, 200),
			{ Message(TEXT("Too close: the plover flushes off the nest and circles, calling. Back away to a survey stake.")) });
		AMeridianInteractableActor* SurveyBoard = B.Interactable(TEXT("NestSurveyBoard"), FVector(4400, -2000, 90), FVector(100, 40, 120), TEXT("File"), TEXT("Survey board"),
			{ Objective(S.NestSurvey, TEXT("FileTheSurvey")), Message(TEXT("Survey filed: two nests, seven eggs, and no bird flushed by the count.")) });
		SurveyBoard->Conditions = { ObjectiveDone(S.NestSurvey, TEXT("CountFromFirstStake")), ObjectiveDone(S.NestSurvey, TEXT("CountFromSecondStake")) };
		SurveyBoard->ConditionFailedMessage = FText::FromString(TEXT("The survey board needs both counts."));

		// Side mission: Habitat Restoration (decision 0024): cover along the corridor banks where the fence came down.
		auto Sapling = [&B, &S](const TCHAR* Label, const FVector& Center, const TCHAR* ObjectiveId)
		{
			B.Interactable(Label, Center, FVector(40, 40, 80), TEXT("Plant"), TEXT("Marked planting spot"),
				{ StartQuest(S.HabitatRestoration), Objective(S.HabitatRestoration, ObjectiveId, false),
				  Message(TEXT("A hazel sapling, staked and watered. In a few years, cover for the herd.")) });
		};
		Sapling(TEXT("PlantingSpotWest"), FVector(2000, 900, 40), TEXT("PlantTheFirstSapling"));
		Sapling(TEXT("PlantingSpotEast"), FVector(3900, 900, 40), TEXT("PlantTheSecondSapling"));
		AMeridianInteractableActor* RestorationLog = B.Interactable(TEXT("RestorationLog"), FVector(4500, -2850, 90), FVector(100, 40, 120), TEXT("Log"), TEXT("Restoration log"),
			{ Objective(S.HabitatRestoration, TEXT("LogTheRestoration")), Message(TEXT("Restoration logged: two saplings, both banks.")) });
		RestorationLog->Conditions = { ObjectiveDone(S.HabitatRestoration, TEXT("PlantTheFirstSapling")), ObjectiveDone(S.HabitatRestoration, TEXT("PlantTheSecondSapling")) };
		RestorationLog->ConditionFailedMessage = FText::FromString(TEXT("The log needs both banks planted."));

		return B.Save();
	}

	/**
	 * Project Deep Blue graybox (Docs/Design/W05_DeepBlue_Data.md): research dock (dry) -> reef shelf (8 m, air bell)
	 * -> sunken settlement (15 m, sonar route, lantern ray, lost probe, sealed vault behind a wall) -> pressure canyon
	 * (45 m, beyond the suit) -> submersible -> trench observatory (dry interior).
	 */
	bool BuildDeepBlue(const FMeridianSliceContent& S)
	{
		FMeridianGrayboxBuilder B(TEXT("/Game/Worlds/W05_DeepBlue/L_W05_DeepBlue"), -10000.0f);
		B.Lighting();
		const FVector Dock(300, 300, 110);

		// Research dock (dry, safe air).
		B.Box(TEXT("Dock_Floor"), FVector(250, 0, -25), FVector(1500, 1200, 50));
		B.Arrival(FVector(0, 0, 110), 0.0f, MeridianTags::Arrival_W05_Entry);
		B.Volume(TEXT("W05_ArrivalStart"), FVector(0, 0, 100), FVector(200, 300, 200),
			{ StartQuest(S.DescentWindow), Message(TEXT("Project Deep Blue. The dock creaks; below, the water is very still and very dark.")) });
		B.Interactable(TEXT("W05ReturnGate"), FVector(-400, 0, 200), FVector(60, 400, 400), TEXT("Step through"), TEXT("Return gate"),
			{ Objective(S.SignalBelow, TEXT("ReturnThroughGate"), false), Travel(MeridianTags::World_W00_Meridian) });
		B.Interactable(TEXT("SuitLocker"), FVector(300, -450, 100), FVector(150, 60, 200), TEXT("Check"), TEXT("Dive suit"),
			{ Objective(S.DescentWindow, TEXT("CheckSuit")),
			  Message(TEXT("Suit rated to 40 m. Air for about two minutes, less the deeper you go. Air bells refill it.")),
			  Message(TEXT("Weighted boots walk the seabed. Jump to kick off and swim; sink onto the seabed to walk again. At the surface you breathe.")) });
		B.InteractableOf<AMeridianAirStation>(TEXT("DockAir"), FVector(700, 450, 80), FVector(80, 80, 160), TEXT("Refill"), TEXT("Dock air station"));

		// The water: everything from the dock edge out, surface at Z = 0.
		B.Water(TEXT("Ocean"), FVector(4000, 0, -3000), FVector(3000, 2500, 3000), 0.0f, Dock, TEXT("Audio.W05.Underwater"));

		// Reef shelf (8 m).
		B.Stairs(TEXT("Dock_Steps"), FVector(1800, 0, -800), FVector(-1, 0, 0), 800.0f, 800.0f, 600.0f);
		B.Box(TEXT("Reef_Floor"), FVector(2500, 0, -825), FVector(1400, 3000, 50));
		B.Volume(TEXT("ReachReefShelf"), FVector(2300, 0, -700), FVector(300, 600, 200),
			{ Objective(S.DescentWindow, TEXT("ReachReefShelf"), false), StartQuest(S.SilentCity) });
		B.InteractableOf<AMeridianAirStation>(TEXT("AirBell"), FVector(2800, 800, -700), FVector(160, 160, 200), TEXT("Refill"), TEXT("Air bell"),
			{ Objective(S.DescentWindow, TEXT("RefillAtAirBell")), StartQuest(S.SilentCity) });

		// Sunken settlement (15 m): the sonar route, a creature, a lost probe and a vault behind a wall.
		B.Stairs(TEXT("Settlement_Steps"), FVector(3900, 0, -1500), FVector(-1, 0, 0), 700.0f, 700.0f, 600.0f);
		B.Box(TEXT("Settlement_Floor"), FVector(4750, 0, -1525), FVector(1700, 3200, 50));
		B.Box(TEXT("Ruin_A"), FVector(4400, -1300, -1300), FVector(200, 200, 400));
		B.Box(TEXT("Ruin_B"), FVector(5300, -400, -1300), FVector(200, 200, 400));
		B.Box(TEXT("Vault_Wall"), FVector(5100, 700, -1300), FVector(100, 600, 400));
		const uint8 Structure = 0, Clutter = 2;
		B.Sonar(TEXT("NorthArch"), FVector(4600, 1300, -1300), FVector(300, 100, 400), Structure, TEXT("A tall arch: the settlement's north gate."),
			{ Objective(S.SilentCity, TEXT("PingNorthArch"), false), StartQuest(S.HullOfTheAncients) });
		B.Sonar(TEXT("SunkenGate"), FVector(5000, -1200, -1300), FVector(300, 100, 400), Structure, TEXT("A collapsed gatehouse; the route bends east."),
			{ Objective(S.SilentCity, TEXT("PingSunkenGate"), false), StartQuest(S.HullOfTheAncients) });
		B.Sonar(TEXT("CanyonMouth"), FVector(5550, 0, -1350), FVector(100, 500, 300), Structure, TEXT("The lip of a canyon that falls away far below."),
			{ Objective(S.SilentCity, TEXT("PingCanyonMouth"), false), StartQuest(S.HullOfTheAncients) });
		B.Sonar(TEXT("SealedVault"), FVector(5350, 700, -1350), FVector(150, 150, 150), Structure, TEXT("A sealed chamber."), {});
		B.Sonar(TEXT("LostProbeEcho"), FVector(5300, 1400, -1380), FVector(40, 40, 40), Clutter, TEXT("A small metal object, half buried."),
			{ StartQuest(S.LostProbe, /*bRequired*/ true), Objective(S.LostProbe, TEXT("FindProbe"), false) });
		B.Interactable(TEXT("LostProbe"), FVector(5300, 1400, -1470), FVector(60, 60, 40), TEXT("Recover"), TEXT("Research probe"),
			{ Objective(S.LostProbe, TEXT("RecoverProbe")), Message(TEXT("The probe's log ends mid-sentence: 'the current is running uphill'.")) });

		// An optional ruin chamber raised six metres above the settlement on a pillar: no stair reaches it, only a swimmer.
		B.Box(TEXT("RuinChamber_Pillar"), FVector(4400, 2050, -1225), FVector(300, 300, 550));
		B.Box(TEXT("RuinChamber_Floor"), FVector(4400, 2050, -925), FVector(700, 700, 50));
		B.Box(TEXT("RuinChamber_WallN"), FVector(4400, 2380, -750), FVector(700, 40, 300));
		B.Box(TEXT("RuinChamber_WallE"), FVector(4730, 2050, -750), FVector(40, 700, 300));
		B.Box(TEXT("RuinChamber_WallW"), FVector(4070, 2050, -750), FVector(40, 700, 300));
		B.Volume(TEXT("ReachUpperChamber"), FVector(4400, 2050, -800), FVector(300, 300, 100),
			{ StartQuest(S.RuinChamber, /*bRequired*/ true), Objective(S.RuinChamber, TEXT("ReachUpperChamber"), false),
			  Message(TEXT("A chamber no diver in boots could reach, its doorway facing the settlement. The walls are carved.")) });
		B.Interactable(TEXT("ChamberMural"), FVector(4400, 2330, -800), FVector(300, 40, 200), TEXT("Read"), TEXT("Carved mural"),
			{ Objective(S.RuinChamber, TEXT("ReadChamberMural")),
			  Message(TEXT("The mural shows the city sinking, and above it a ring of gates exactly like the Meridian's, every one of them lit.")) });
		FMeridianWildlifeParams RayParams;
		RayParams.Temperament = EMeridianTemperament::Skittish;
		RayParams.AwarenessRadius = 900.0f;
		RayParams.ComfortRadius = 400.0f;
		AMeridianWildlife* Ray = B.Wildlife(TEXT("LanternRay"), FVector(5200, 300, -1420), FVector(150, 150, 30), TEXT("LanternRay"), TEXT("lantern ray"), RayParams);
		Ray->PatrolPoints = { FVector(5200, 300, -1420), FVector(5200, 1000, -1420) };
		Ray->Speed = 90.0f;
		Ray->RetreatPoint = FVector(5800, 1800, -1420);
		Ray->SonarActions = { Objective(S.SilentCity, TEXT("ObserveLanternRay"), false), StartQuest(S.HullOfTheAncients),
			Message(TEXT("It ignores you and glides on, a faint light pulsing along its wings.")),
			Message(TEXT("Beyond the canyon lip something far larger turns, slow and pale. It hunts by sound and light: keep the pulse quiet near the edge.")) };

		// The canyon hunter (5.3; decision 0017 E1; 05_Project_Deep_Blue.md: "a large predator encounter should be about light,
		// noise, route and concealment"). It wakes when 5.3 begins and patrols the canyon lip south of the arch. Echo Pulse
		// near it is heard; a lure's light draws it away; the kelp hides the southern approach. Being seen costs position, never life.
		B.Box(TEXT("KelpBedSouth"), FVector(5250, -1350, -1350), FVector(150, 400, 300));
		FMeridianDetectorParams HunterSenses;
		HunterSenses.RangeCm = 1300.0f;
		HunterSenses.HalfAngleDegrees = 45.0f;
		HunterSenses.SecondsToAlert = 1.6f;
		HunterSenses.SecondsToForget = 3.0f;
		AMeridianSecurityDetector* Hunter = B.Detector(TEXT("CanyonHunter"), FVector(5900, -1500, -1350), 90.0f, HunterSenses, FVector(4200, 0, -1400), 0.0f);
		Hunter->SetActorScale3D(FVector(3.0f, 3.0f, 1.5f));
		Hunter->Body->SetCollisionProfileName(TEXT("OverlapAllDynamic")); // a creature: it glides past hulls and divers rather than walling them
		Hunter->DisplayName = FText::FromString(TEXT("canyon hunter"));
		Hunter->ReadoutLabel = FText::FromString(TEXT("Predator"));
		Hunter->SensorPitchDegrees = -10.0f;
		Hunter->PatrolPoints = { FVector(5900, -1500, -1350), FVector(5900, -100, -1350) };
		Hunter->PatrolSpeed = 160.0f;
		Hunter->ActiveWhen = { QuestActive(S.HullOfTheAncients) };
		Hunter->HearingRadiusCm = 1300.0f;
		Hunter->HeardAbilities.AddTag(MeridianTags::Ability_EchoPulse);
		Hunter->HeardMessage = FText::FromString(TEXT("The pulse carries. Out past the canyon lip, something very large turns toward the sound."));
		Hunter->HeardSeconds = 5.0f;
		Hunter->bApproachesDistraction = true;
		Hunter->ApproachStopCm = 450.0f;
		Hunter->bAlwaysWarnWhenSuspicious = true;
		Hunter->SuspiciousWarning = FText::FromString(TEXT("The water goes still. Out at the lip, the hunter has stopped to listen."));
		Hunter->AlertMessage = FText::FromString(TEXT("A pale shape longer than the dock turns toward you. You flatten into the ruins until it slides past, then work your way back to the settlement steps."));
		Hunter->AlertSound = TSoftObjectPtr<USoundBase>(FSoftObjectPath(TEXT("/Game/Core/Audio/W05/SW_HunterTurn.SW_HunterTurn")));
		Hunter->MovementCueSound = TSoftObjectPtr<USoundBase>(FSoftObjectPath(TEXT("/Game/Core/Audio/W05/SW_HunterGlide.SW_HunterGlide")));
		Hunter->MovementCueInterval = 3.5f;
		// Light: an old lure beacon on a cable. Its lamp out on the south rim draws the hunter away from the submersible.
		AMeridianInteractableActor* Lure = B.Interactable(TEXT("LureBeacon"), FVector(4600, -700, -1450), FVector(60, 60, 100), TEXT("Pull"), TEXT("Lure beacon lever"),
			{ DistractDetector(TEXT("CanyonHunter"), FVector(5900, -2100, -1350), 20.0f, TEXT("/Game/Core/Audio/W05/SW_LureBeacon.SW_LureBeacon")),
			  Message(TEXT("Out on the south rim, an old lamp flares and starts to tick. The pale shape turns toward the light.")) });
		Lure->Conditions = { QuestActive(S.HullOfTheAncients) };
		Lure->ConditionFailedMessage = FText::FromString(TEXT("A lure beacon lever, its cable running out to the south rim. Nothing out there to lure, for now."));

		// Pressure canyon (45 m: beyond the suit's rating): a narrow route between two walls, with a rock shelf to steer around
		// (05_Project_Deep_Blue.md "Pressure Canyon: narrow deep route with limited visibility and submersible navigation").
		B.Box(TEXT("Canyon_Floor"), FVector(6500, 0, -4525), FVector(1000, 1500, 50));
		B.Box(TEXT("Canyon_WallN"), FVector(6300, 840, -3000), FVector(1400, 80, 3000));
		B.Box(TEXT("Canyon_WallS"), FVector(6300, -840, -3000), FVector(1400, 80, 3000));
		B.Box(TEXT("Canyon_Shelf"), FVector(6300, -350, -2850), FVector(400, 900, 300));

		// The submersible, piloted (decision 0018): throttle, turn, rise and sink, real collision (a scrape slows it, never breaks
		// it), a winch tether from the lip, and the observatory airlock at the bottom. Vehicle assist flies the same route itself.
		AMeridianSubmersible* Sub = B.InteractableOf<AMeridianSubmersible>(TEXT("Submersible"), FVector(5400, -650, -1400), FVector(300, 200, 200),
			TEXT("Board"), TEXT("Submersible"));
		Sub->Conditions = { QuestActive(S.HullOfTheAncients) };
		Sub->ConditionFailedMessage = FText::FromString(TEXT("The submersible is moored to its winch. It goes down when the expedition does."));
		Sub->TetherAnchor = FVector(5400, -650, -1400);
		Sub->Handling.TetherLengthCm = 3800.0f;
		Sub->CeilingZ = -150.0f;
		Sub->DockLocation = FVector(6880, 0, -4250);
		Sub->DockRadius = 250.0f;
		Sub->ExitLocation = FVector(7450, 0, -4900);
		Sub->ExitYaw = 0.0f;
		Sub->AssistRoute = { FVector(5900, -300, -1390), FVector(6150, 450, -2200), FVector(6550, 450, -3900), FVector(6880, 0, -4250) };
		Sub->ScrapeSound = TSoftObjectPtr<USoundBase>(FSoftObjectPath(TEXT("/Game/Core/Audio/W05/SW_HullScrape.SW_HullScrape")));
		Sub->DockActions = { Objective(S.HullOfTheAncients, TEXT("RideTheSubmersible"), false),
			Message(TEXT("The submersible locks onto the observatory airlock at forty-five metres. The hatch sighs open onto dry air.")) };
		B.Box(TEXT("Observatory_Airlock"), FVector(7050, 0, -4250), FVector(100, 400, 400));

		// Trench observatory (a dry, pressurised interior beyond the water).
		B.Box(TEXT("Observatory_Floor"), FVector(7800, 0, -5025), FVector(1200, 1200, 50));
		B.Box(TEXT("Observatory_WallN"), FVector(7800, 620, -4800), FVector(1200, 40, 400));
		B.Box(TEXT("Observatory_WallS"), FVector(7800, -620, -4800), FVector(1200, 40, 400));
		B.Box(TEXT("Observatory_WallE"), FVector(8420, 0, -4800), FVector(40, 1200, 400));
		B.Interactable(TEXT("PowerCell"), FVector(8100, 300, -4950), FVector(60, 60, 80), TEXT("Recover"), TEXT("Pressure-rated power cell"),
			{ Objective(S.HullOfTheAncients, TEXT("RecoverPowerComponent")), StartQuest(S.SignalBelow), Save() });
		B.Interactable(TEXT("ResonanceConsole"), FVector(8100, -300, -4940), FVector(120, 80, 120), TEXT("Trace"), TEXT("Resonance console"),
			{ Objective(S.SignalBelow, TEXT("TraceTheSignal")),
			  Message(TEXT("The cell hums at the Meridian gates' carrier frequency, and repeats a pattern you will see again.")) });
		B.Interactable(TEXT("SubmersibleReturn"), FVector(7350, 450, -4900), FVector(200, 150, 200), TEXT("Board"), TEXT("Submersible"),
			{ MovePlayer(Dock, 0.0f), Message(TEXT("The ascent takes an hour you hardly notice. The dock lights are on.")) });

		// Side mission: Specimen Log (decision 0022). Two reef specimens, filed at a slate beside the air bell.
		B.Interactable(TEXT("CoralFan"), FVector(2200, -900, -750), FVector(80, 20, 100), TEXT("Log"), TEXT("Coral fan"),
			{ StartQuest(S.SpecimenLog), Objective(S.SpecimenLog, TEXT("LogTheCoralFan"), false),
			  Message(TEXT("A coral fan as tall as you, every branch bent toward the drowned city, against the current.")) });
		B.Interactable(TEXT("TubeWorms"), FVector(2900, -1200, -770), FVector(100, 100, 60), TEXT("Log"), TEXT("Tube-worm colony"),
			{ StartQuest(S.SpecimenLog), Objective(S.SpecimenLog, TEXT("LogTheTubeWorms"), false),
			  Message(TEXT("Tube worms, leaning the same way as the coral. Something down there pulls.")) });
		AMeridianInteractableActor* ReefSlate = B.Interactable(TEXT("ReefSlate"), FVector(2600, 950, -760), FVector(60, 20, 80), TEXT("File"), TEXT("Reef survey slate"),
			{ Objective(S.SpecimenLog, TEXT("FileTheSpecimenLog")), Message(TEXT("Specimen log filed on the slate, for whoever keeps the station's records.")) });
		ReefSlate->Conditions = { ObjectiveDone(S.SpecimenLog, TEXT("LogTheCoralFan")), ObjectiveDone(S.SpecimenLog, TEXT("LogTheTubeWorms")) };
		ReefSlate->ConditionFailedMessage = FText::FromString(TEXT("The slate has room for two specimens."));

		// Side mission: Submersible Repair (decision 0024): a spare dive plane from the settlement's stores. The bracket is on the
		// far side of the submersible, well outside the lantern ray's awareness (a later step needs the ray undisturbed).
		B.Interactable(TEXT("SpareDivePlane"), FVector(4700, -1000, -1480), FVector(120, 40, 30), TEXT("Take"), TEXT("Spare dive plane"),
			{ StartQuest(S.SubmersibleRepair), Objective(S.SubmersibleRepair, TEXT("FindTheSpareDivePlane"), false),
			  Message(TEXT("A spare dive plane in the settlement stores, still in its grease.")) });
		AMeridianInteractableActor* Bracket = B.Interactable(TEXT("DivePlaneBracket"), FVector(5400, -1000, -1450), FVector(60, 30, 60), TEXT("Fit"), TEXT("Dive-plane bracket"),
			{ StartQuest(S.SubmersibleRepair), Objective(S.SubmersibleRepair, TEXT("FitTheDivePlane")),
			  Message(TEXT("The bent plane comes off, the spare goes on. The submersible trims level on its mooring.")) });
		Bracket->Conditions = { ObjectiveDone(S.SubmersibleRepair, TEXT("FindTheSpareDivePlane")) };
		Bracket->ConditionFailedMessage = FText::FromString(TEXT("The submersible's dive plane is bent. There is no spare here."));

		return B.Save();
	}

	/**
	 * The Last Train Home graybox (Docs/Design/W06_LastTrain_Data.md): rail yard (locomotive, power core) -> the
	 * carriage (power panel, departure levers, field-lab bench, route map, doors) -> ruined station (Mara and the
	 * survivors, a cache) -> junction (points needing House + Last Signal evidence, signal lever). The carriage is
	 * one place; departures move the train (the player) between stops.
	 */
	bool BuildLastTrain(const FMeridianSliceContent& S)
	{
		FMeridianGrayboxBuilder B(TEXT("/Game/Worlds/W06_LastTrain/L_W06_LastTrain"), -1000.0f);
		B.Lighting();
		const FVector Carriage(6000, 0, 110);
		const FVector StationPlatform(8500, 0, 110);
		const FVector JunctionPlatform(11500, 0, 110);
		const TSoftObjectPtr<USoundBase> Depart(FSoftObjectPath(TEXT("/Game/Core/Audio/W06/SW_TrainDepart.SW_TrainDepart")));

		// Rail yard.
		B.Box(TEXT("Yard_Floor"), FVector(1000, 0, -25), FVector(4000, 3000, 50));
		B.Arrival(FVector(0, 0, 110), 0.0f, MeridianTags::Arrival_W06_Entry);
		B.Volume(TEXT("W06_ArrivalStart"), FVector(0, 0, 100), FVector(200, 300, 200),
			{ StartQuest(S.TheYard), Message(TEXT("The Last Train Home. Snow on the rails, and an engine that has been waiting for someone.")) });
		B.Interactable(TEXT("W06ReturnGate"), FVector(-500, 0, 200), FVector(60, 400, 400), TEXT("Step through"), TEXT("Return gate"),
			{ Objective(S.MovingSanctuary, TEXT("ReturnThroughGate"), false), Travel(MeridianTags::World_W00_Meridian) });
		B.Volume(TEXT("EnterRailYard"), FVector(500, 0, 100), FVector(200, 600, 200), { Objective(S.TheYard, TEXT("EnterRailYard"), false) });
		B.Box(TEXT("Locomotive"), FVector(1600, 700, 200), FVector(1200, 300, 400));
		B.Interactable(TEXT("InspectLocomotive"), FVector(900, 500, 100), FVector(80, 60, 160), TEXT("Inspect"), TEXT("Locomotive"),
			{ Objective(S.TheYard, TEXT("InspectLocomotive")), Message(TEXT("Sound frame, frozen couplers, a dead power core. Fixable.")) });
		B.Interactable(TEXT("PowerCore"), FVector(1500, 450, 100), FVector(100, 80, 150), TEXT("Restore"), TEXT("Power core"),
			{ Objective(S.TheYard, TEXT("RestorePowerCore")), InstallCarriage(TEXT("Carriage.Engine")), StartQuest(S.Passengers),
			  Message(TEXT("The engine wakes with a shudder. Six units of power to share between speed, light, heat and the workshop.")) });
		B.Interactable(TEXT("BoardTrain"), FVector(2200, -300, 100), FVector(100, 80, 180), TEXT("Board"), TEXT("Passenger carriage"),
			{ MovePlayer(Carriage, 0.0f) });

		// The carriage (aboard).
		B.Box(TEXT("Carriage_Floor"), FVector(6250, 0, -25), FVector(1600, 600, 50));
		B.Box(TEXT("Carriage_WallN"), FVector(6250, 320, 150), FVector(1600, 40, 300));
		B.Box(TEXT("Carriage_WallS"), FVector(6250, -320, 150), FVector(1600, 40, 300));
		B.Box(TEXT("Carriage_EndW"), FVector(5430, 0, 150), FVector(40, 600, 300));
		B.Box(TEXT("Carriage_EndE"), FVector(7070, 0, 150), FVector(40, 600, 300));
		B.InteractableOf<AMeridianPowerPanel>(TEXT("PowerPanel"), FVector(5700, 250, 100), FVector(60, 30, 120), TEXT("Switch"), TEXT("Power panel"));
		AMeridianPowerGate* ToStation = B.InteractableOf<AMeridianPowerGate>(TEXT("DepartForStation"), FVector(6950, 180, 100), FVector(50, 50, 140), TEXT("Depart"),
			TEXT("Lever: Ruined Station"), { BoardVehicle(TEXT("SnowPassCab")),
				Message(TEXT("The train eases out of the yard. Mara: 'She is yours to the station. Mind the curve over the ice.'")) });
		ToStation->Needs.MinHeating = 2;
		ToStation->Needs.MinPropulsion = 2;
		ToStation->Needs.Purpose = FText::FromString(TEXT("The snow pass"));
		ToStation->SuccessSound = Depart;
		ToStation->Conditions = { ObjectiveDone(S.TheYard, TEXT("RestorePowerCore")) };
		ToStation->ConditionFailedMessage = FText::FromString(TEXT("No power to move the train yet."));
		AMeridianPowerGate* ToJunction = B.InteractableOf<AMeridianPowerGate>(TEXT("DepartForJunction"), FVector(6950, -180, 100), FVector(50, 50, 140), TEXT("Depart"),
			TEXT("Lever: Industrial Junction"), { Objective(S.BrokenInterchange, TEXT("ReachJunction")), MovePlayer(JunctionPlatform, 0.0f),
				Message(TEXT("Into the long tunnel. The lamps cut the dark and Mara counts the switches aloud.")) });
		ToJunction->Needs.MinLighting = 2;
		ToJunction->Needs.Purpose = FText::FromString(TEXT("The long tunnel"));
		ToJunction->SuccessSound = Depart;
		ToJunction->Conditions = { ObjectiveDone(S.Passengers, TEXT("BringSurvivorsAboard")) };
		ToJunction->ConditionFailedMessage = FText::FromString(TEXT("Not without the survivors from the station."));
		AMeridianPowerGate* Lab = B.InteractableOf<AMeridianPowerGate>(TEXT("FieldLabBench"), FVector(6100, -260, 100), FVector(120, 50, 120), TEXT("Couple"),
			TEXT("Field-lab carriage"), { Objective(S.MovingSanctuary, TEXT("InstallFieldLab")), InstallCarriage(TEXT("Carriage.FieldLab")),
				Message(TEXT("The field-lab carriage couples on: benches, sample racks and a map table.")) });
		Lab->Needs.MinWorkshop = 2;
		Lab->Needs.Purpose = FText::FromString(TEXT("Coupling the field lab"));
		Lab->Conditions = { ObjectiveDone(S.BrokenInterchange, TEXT("ThrowTheSwitch")) };
		Lab->ConditionFailedMessage = FText::FromString(TEXT("The coupling has nothing to take yet."));
		AMeridianInteractableActor* RouteMap = B.Interactable(TEXT("RouteMap"), FVector(6400, 260, 100), FVector(120, 30, 120), TEXT("Plan"), TEXT("Route map"),
			{ Objective(S.MovingSanctuary, TEXT("CommitRoute")), Dialogue(S.RouteChoice) });
		RouteMap->Conditions = { ObjectiveDone(S.MovingSanctuary, TEXT("InstallFieldLab")) };
		RouteMap->ConditionFailedMessage = FText::FromString(TEXT("A route map with no field lab to plan for."));
		B.Interactable(TEXT("DoorToYard"), FVector(5480, -200, 100), FVector(30, 100, 180), TEXT("Step down"), TEXT("Rail yard"),
			{ MovePlayer(FVector(2000, -600, 110), 0.0f) });
		AMeridianInteractableActor* DoorStation = B.Interactable(TEXT("DoorToStation"), FVector(5480, 0, 100), FVector(30, 100, 180), TEXT("Step down"),
			TEXT("Station platform"), { MovePlayer(StationPlatform, 0.0f) });
		DoorStation->Conditions = { ObjectiveDone(S.Passengers, TEXT("DepartYard")) };
		DoorStation->ConditionFailedMessage = FText::FromString(TEXT("The train hasn't reached the station yet."));
		AMeridianInteractableActor* DoorJunction = B.Interactable(TEXT("DoorToJunction"), FVector(5480, 200, 100), FVector(30, 100, 180), TEXT("Step down"),
			TEXT("Junction"), { MovePlayer(JunctionPlatform, 0.0f) });
		DoorJunction->Conditions = { ObjectiveDone(S.BrokenInterchange, TEXT("ReachJunction")) };
		DoorJunction->ConditionFailedMessage = FText::FromString(TEXT("The train hasn't reached the junction yet."));

		// The Snow Pass, driven (decision 0018 T1): 620 m of line from the yard to the ruined station, a 30 km/h curve over the
		// ice (brakes at half strength there) and the station platform. The cab runs along the line; at the platform the
		// player steps down at the station. Too fast on the curve: the wheels slip and the emergency brake stops the train.
		const FVector LineStart(0, 6000, 160);
		B.Box(TEXT("SnowPass_Bed"), FVector(30500, 6000, -25), FVector(63000, 1000, 50));
		B.Box(TEXT("SnowPass_Ice"), FVector(33000, 6000, 1), FVector(14000, 900, 2));
		B.Box(TEXT("SnowPass_LimitSign"), FVector(13000, 6600, 200), FVector(40, 40, 400));
		B.Box(TEXT("SnowPass_CurveWall"), FVector(34000, 6700, 300), FVector(12000, 80, 600));
		B.Box(TEXT("SnowPass_Platform"), FVector(56500, 6700, 50), FVector(5000, 600, 100));
		AMeridianTrainCab* Cab = B.InteractableOf<AMeridianTrainCab>(TEXT("SnowPassCab"), LineStart, FVector(1200, 300, 300), TEXT("Take the controls"),
			TEXT("Locomotive cab"));
		Cab->bEnabled = false; // boarded from the departure lever, never by walking up to it
		Cab->LineStart = LineStart;
		Cab->LineDirection = FVector(1, 0, 0);
		Cab->Drive.MaxSpeedKmh = 60.0f;
		Cab->Drive.AccelerationKmhPerSecond = 8.0f;
		Cab->Drive.BrakeKmhPerSecond = 15.0f;
		Cab->Drive.CoastKmhPerSecond = 1.0f;
		Cab->Drive.IceBrakeFactor = 0.5f;
		Cab->Drive.LineLengthMetres = 620.0f;
		Cab->Drive.LimitStartMetres = 280.0f;
		Cab->Drive.LimitEndMetres = 400.0f;
		Cab->Drive.LimitKmh = 30.0f;
		Cab->Drive.OverspeedGraceSeconds = 1.0f;
		Cab->Drive.IceStartMetres = 260.0f;
		Cab->Drive.IceEndMetres = 400.0f;
		Cab->Drive.PlatformStartMetres = 540.0f;
		Cab->Drive.PlatformEndMetres = 590.0f;
		Cab->ExitLocation = StationPlatform;
		Cab->ExitYaw = 0.0f;
		Cab->ArriveActions = { Objective(S.Passengers, TEXT("DepartYard")),
			Message(TEXT("The train draws up at the ruined station. Frost has climbed the windows, but the heaters held.")) };
		Cab->LimitMessage = FText::FromString(TEXT("Mara: 'Curve over the ice ahead. Thirty, no more, and brake early: the ice halves your brakes.'"));
		Cab->WheelSlipMessage = FText::FromString(TEXT("The wheels slip on the ice! Mara throws the emergency brake and sand onto the rails. 'Thirty on the curve. Take her again.'"));
		Cab->OvershootMessage = FText::FromString(TEXT("You run past the platform. Mara takes the brake and backs her up, muttering about lost minutes."));
		Cab->BrakeSound = TSoftObjectPtr<USoundBase>(FSoftObjectPath(TEXT("/Game/Core/Audio/W06/SW_TrainBrake.SW_TrainBrake")));

		// Ruined station.
		B.Box(TEXT("Station_Floor"), FVector(9000, 0, -25), FVector(2000, 2400, 50));
		B.Volume(TEXT("FindSurvivors"), FVector(9200, 0, 100), FVector(300, 700, 200), { Objective(S.Passengers, TEXT("FindSurvivors"), false) });
		B.Interactable(TEXT("Mara"), FVector(9600, 400, 95), FVector(80, 80, 190), TEXT("Talk"), TEXT("Mara, signal engineer"),
			{ Objective(S.Passengers, TEXT("TalkToMara")), Dialogue(S.MaraIntro) });
		AMeridianInteractableActor* Survivors = B.Interactable(TEXT("Survivors"), FVector(9600, -400, 95), FVector(200, 100, 190), TEXT("Bring aboard"),
			TEXT("Survivors"), { Objective(S.Passengers, TEXT("BringSurvivorsAboard")), SetPassenger(TEXT("Passenger.Mara"), TEXT("Aboard")),
				SetPassenger(TEXT("Passenger.Ilya"), TEXT("Aboard")), StartQuest(S.BrokenInterchange),
				Message(TEXT("Four people climb aboard with what they could carry. Ilya takes the bunk by the heater.")) });
		Survivors->Conditions = { ObjectiveDone(S.Passengers, TEXT("TalkToMara")) };
		Survivors->ConditionFailedMessage = FText::FromString(TEXT("They wait for Mara's word."));
		B.Interactable(TEXT("StationNotice"), FVector(8600, 900, 90), FVector(100, 30, 100), TEXT("Read"), TEXT("Station notice"),
			{ StartQuest(S.StationCache, /*bRequired*/ true), Objective(S.StationCache, TEXT("FindStationCache"), false),
			  Message(TEXT("'Supplies left in the lamp room for whoever comes next.'")) });
		B.Interactable(TEXT("SupplyCrate"), FVector(8400, -900, 60), FVector(120, 80, 100), TEXT("Open"), TEXT("Supply crate"),
			{ Objective(S.StationCache, TEXT("RecoverSupplies")), Message(TEXT("Lamp oil, a radio valve, and a list of names.")) });
		B.Interactable(TEXT("BoardFromStation"), FVector(8100, 0, 100), FVector(100, 80, 180), TEXT("Board"), TEXT("Train"), { MovePlayer(Carriage, 0.0f) });

		// Industrial junction.
		B.Box(TEXT("Junction_Floor"), FVector(12000, 0, -25), FVector(2000, 2400, 50));
		AMeridianInteractableActor* Points = B.Interactable(TEXT("JunctionPoints"), FVector(12400, 300, 60), FVector(300, 100, 120), TEXT("Repair"), TEXT("Junction points"),
			{ Objective(S.BrokenInterchange, TEXT("RepairJunction")),
			  Message(TEXT("House coordinates, Last Signal route: you set the points for a line no map shows.")) });
		Points->Conditions = { HasEvidence(TEXT("Evidence.W03.CoordinatePattern")), HasEvidence(TEXT("Evidence.W02.TrainRoute")) };
		Points->ConditionFailedMessage = FText::FromString(TEXT("Without the old route data you can't tell which way the points must lie."));
		B.Interactable(TEXT("SignalLever"), FVector(12400, -300, 100), FVector(60, 60, 160), TEXT("Throw"), TEXT("Signal lever"),
			{ Objective(S.BrokenInterchange, TEXT("ThrowTheSwitch")), StartQuest(S.MovingSanctuary), Message(TEXT("The signal clanks to green.")) });
		B.Interactable(TEXT("BoardFromJunction"), FVector(11100, 0, 100), FVector(100, 80, 180), TEXT("Board"), TEXT("Train"), { MovePlayer(Carriage, 0.0f) });

		// Side mission: the Driver's Logbook (decision 0022), a passenger's story. Ilya rides by the heater once the survivors are aboard.
		B.RoomState(TEXT("IlyaFigure"), FVector(6650, -230, 145), FVector(60, 60, 190), { QuestDone(S.Passengers) }, false);
		AMeridianInteractableActor* Ilya = B.Interactable(TEXT("IlyaBunk"), FVector(6650, -150, 30), FVector(180, 80, 60), TEXT("Talk"), TEXT("Ilya, by the heater"),
			{ StartQuest(S.DriversLog, /*bRequired*/ true), Objective(S.DriversLog, TEXT("TalkToIlya"), false),
			  Message(TEXT("Ilya: 'My father drove this line. He kept a logbook in the yard office. If it is still there, I would like it back.'")) });
		Ilya->Conditions = { QuestDone(S.Passengers) };
		Ilya->ConditionFailedMessage = FText::FromString(TEXT("The bunk by the heater is still empty."));
		B.Box(TEXT("YardOfficeDesk"), FVector(2700, 1200, 40), FVector(150, 80, 80));
		AMeridianInteractableActor* Logbook = B.Interactable(TEXT("YardLogbook"), FVector(2700, 1200, 95), FVector(40, 30, 20), TEXT("Take"), TEXT("Driver's logbook"),
			{ Objective(S.DriversLog, TEXT("FindTheLogbook")), Message(TEXT("A driver's logbook, the last entry underlined twice.")) });
		Logbook->Conditions = { QuestActive(S.DriversLog) };
		Logbook->ConditionFailedMessage = FText::FromString(TEXT("Someone's logbook. It is not yours to take."));
		AMeridianObjectiveVolume* HandOver = B.Volume(TEXT("IlyaHandOver"), FVector(6400, -150, 100), FVector(150, 130, 150),
			{ Objective(S.DriversLog, TEXT("GiveIlyaTheLogbook")),
			  Message(TEXT("Ilya turns the pages slowly, then reads the underlined line aloud: 'Do not trust the points at the interchange.'")) });
		HandOver->Conditions = { ObjectiveDone(S.DriversLog, TEXT("FindTheLogbook")) };

		// Side mission: the Maintenance Log (decision 0024): a frozen brake line, thawed with the train's own heat.
		AMeridianInteractableActor* BrakeLine = B.Interactable(TEXT("BrakeLine"), FVector(2200, -1100, 40), FVector(120, 40, 40), TEXT("Inspect"), TEXT("Frozen brake line"),
			{ StartQuest(S.MaintenanceLog, /*bRequired*/ true), Objective(S.MaintenanceLog, TEXT("InspectTheBrakeLine"), false),
			  Message(TEXT("The brake line is frozen solid. The heater beside it runs off the train's power.")) });
		BrakeLine->Conditions = { QuestDone(S.TheYard) };
		BrakeLine->ConditionFailedMessage = FText::FromString(TEXT("A brake line, iced over. Nothing here has power yet."));
		AMeridianPowerGate* BrakeHeater = B.InteractableOf<AMeridianPowerGate>(TEXT("BrakeHeater"), FVector(2700, -1100, 80), FVector(60, 60, 140), TEXT("Thaw"),
			TEXT("Brake-line heater"), { Objective(S.MaintenanceLog, TEXT("ThawTheBrakeLine")),
				Message(TEXT("The heater glows, the ice lets go, and the line takes pressure again.")) });
		BrakeHeater->Needs.MinHeating = 3;
		BrakeHeater->Needs.Purpose = FText::FromString(TEXT("Thawing the brake line"));
		BrakeHeater->Conditions = { ObjectiveDone(S.MaintenanceLog, TEXT("InspectTheBrakeLine")) };
		BrakeHeater->ConditionFailedMessage = FText::FromString(TEXT("A heater for something nearby. Look at what is frozen first."));

		return B.Save();
	}

	/** Chapter 7: four rule-field regions joined by light bridges (Docs/Design/W07_Dreamwalker_Data.md). */
	bool BuildDreamwalker(const FMeridianSliceContent& S)
	{
		FMeridianGrayboxBuilder B(TEXT("/Game/Worlds/W07_Dreamwalker/L_W07_Dreamwalker"), -2000.0f);
		B.Lighting();
		const TSoftObjectPtr<USoundBase> GravityCue(FSoftObjectPath(TEXT("/Game/Core/Audio/W07/SW_DreamGravity.SW_DreamGravity")));
		const TSoftObjectPtr<USoundBase> TimeCue(FSoftObjectPath(TEXT("/Game/Core/Audio/W07/SW_DreamTime.SW_DreamTime")));
		const FName Archipelago(TEXT("Field.Archipelago"));
		const FName Garden(TEXT("Field.Garden"));
		const FName Mirror(TEXT("Field.Mirror"));
		const FName Cathedral(TEXT("Field.Cathedral"));
		const FVector Arrival(0, 0, 110);
		const FVector GardenStart(5500, 0, 110);
		const FVector MirrorStart(11800, 0, 110);
		const FVector CathedralStart(16600, 0, 110);

		auto GravityAnchor = [&B, &GravityCue](const TCHAR* Label, FName Field, const FVector& Center, const FVector& Twin, const TCHAR* Preview,
			const TCHAR* TurnText)
		{
			AMeridianDreamAnchor* Anchor = B.InteractableOf<AMeridianDreamAnchor>(Label, Center, FVector(200, 200, 10), TEXT("Study"), TEXT("Stable anchor"),
				{ Message(Preview) });
			Anchor->FieldId = Field;
			Anchor->Rule = EMeridianDreamRule::Gravity;
			Anchor->TwinLocation = Twin;
			Anchor->TurnMessage = FText::FromString(TurnText);
			Anchor->TurnSound = GravityCue;
			return Anchor;
		};
		auto TimeLens = [&B, &TimeCue](const TCHAR* Label, FName Field, const FVector& Center, const TCHAR* Preview, TArray<FMeridianGameplayAction> Extra = {})
		{
			Extra.Add(Message(Preview));
			AMeridianDreamAnchor* Lens = B.InteractableOf<AMeridianDreamAnchor>(Label, Center, FVector(160, 160, 10), TEXT("Look through"), TEXT("Time lens"),
				MoveTemp(Extra));
			Lens->FieldId = Field;
			Lens->Rule = EMeridianDreamRule::Time;
			Lens->TurnMessage = FText::FromString(TEXT("The lens turns."));
			Lens->TurnSound = TimeCue;
			return Lens;
		};
		auto ResetStone = [&B](const TCHAR* Label, FName Field, const FVector& Center, const FVector& Return)
		{
			AMeridianDreamResetStone* Stone = B.InteractableOf<AMeridianDreamResetStone>(Label, Center, FVector(80, 80, 120), TEXT("Settle"), TEXT("Reset stone"));
			Stone->FieldId = Field;
			Stone->ReturnLocation = Return;
		};
		auto LightBridge = [&B](const TCHAR* Label, const FVector& Center, const TCHAR* Name, const FVector& Where, FMeridianDialogueCondition Condition,
			TArray<FMeridianGameplayAction> Before = {})
		{
			Before.Add(MovePlayer(Where, 0.0f));
			AMeridianInteractableActor* Bridge = B.Interactable(Label, Center, FVector(60, 60, 160), TEXT("Cross"), Name, MoveTemp(Before));
			Bridge->Conditions = { Condition };
			Bridge->ConditionFailedMessage = FText::FromString(TEXT("The light bridge has not formed yet."));
		};
		auto Matter = [](const FVector& Down, const FVector& Up, const FVector& Extent, bool bGravity, bool bPresent, bool bPast)
		{
			FMeridianDreamMatterRule Rule;
			Rule.bFollowsGravity = bGravity;
			Rule.DownLocation = Down;
			Rule.UpLocation = Up;
			Rule.Extent = Extent;
			Rule.bExistsInPresent = bPresent;
			Rule.bExistsInPast = bPast;
			return Rule;
		};

		// --- Arrival island (outside every field): return gate, reset stone, waystones for a loaded save.
		B.Box(TEXT("Arch_Arrival"), FVector(700, 0, -25), FVector(2200, 2000, 50));
		B.Arrival(Arrival, 0.0f, MeridianTags::Arrival_W07_Entry);
		B.Volume(TEXT("W07_ArrivalStart"), FVector(0, 0, 100), FVector(200, 300, 200),
			{ StartQuest(S.FloatingSea), Message(TEXT("Dreamwalker. Islands hang in a sea of cloud, and down is not always down.")) });
		AMeridianObjectiveVolume* SignalLine = B.Volume(TEXT("W07_ArrivalSignal"), FVector(0, 0, 100), FVector(200, 300, 200),
			{ Message(TEXT("Mara's line held: far off, the train's whistle carries over the cloud sea.")) });
		SignalLine->Conditions = { ChoiceIs(TEXT("Choice.W06.NextRoute"), TEXT("Signal")) };
		AMeridianObjectiveVolume* CrewWarm = B.Volume(TEXT("W07_ArrivalCrewTrust"), FVector(0, 0, 100), FVector(200, 300, 200),
			{ Message(TEXT("Mara on the train's radio: 'We'll keep the engine warm. Shout if the sky turns over.'")) });
		CrewWarm->Conditions = { WorldStateAtLeast(TEXT("Train_Crew_Trust"), 6) };
		AMeridianObjectiveVolume* CrewQuiet = B.Volume(TEXT("W07_ArrivalCrewQuiet"), FVector(0, 0, 100), FVector(200, 300, 200),
			{ Message(TEXT("The train's radio hisses. No one on board calls after you.")) });
		CrewQuiet->Conditions = { WorldStateAtLeast(TEXT("Train_Crew_Trust"), 6, /*bNegate*/ true) };
		AMeridianObjectiveVolume* TracksLine = B.Volume(TEXT("W07_ArrivalTracks"), FVector(0, 0, 100), FVector(200, 300, 200),
			{ Message(TEXT("The train ran south after the deep-time tracks. Here there is only wind over the cloud sea.")) });
		TracksLine->Conditions = { ChoiceIs(TEXT("Choice.W06.NextRoute"), TEXT("Tracks")) };
		B.Interactable(TEXT("W07ReturnGate"), FVector(-350, 0, 200), FVector(60, 400, 400), TEXT("Step through"), TEXT("Return gate"),
			{ Objective(S.ConvergenceInterface, TEXT("ReturnThroughGate"), false), Travel(MeridianTags::World_W00_Meridian) });
		ResetStone(TEXT("ArchResetStone"), Archipelago, FVector(-100, -600, 60), Arrival);
		auto Waystone = [&B](const TCHAR* Label, float Y, const TCHAR* Name, const FVector& Where, UMeridianQuestDefinition* After)
		{
			AMeridianInteractableActor* Stone = B.Interactable(Label, FVector(-150, Y, 80), FVector(60, 60, 160), TEXT("Travel"), Name, { MovePlayer(Where, 0.0f) });
			Stone->Conditions = { QuestDone(After) };
			Stone->ConditionFailedMessage = FText::FromString(TEXT("The waystone is dark. Its light bridge has not formed yet."));
		};
		Waystone(TEXT("WaystoneGarden"), 450.0f, TEXT("Waystone: the Inverted Garden"), GardenStart, S.FloatingSea);
		Waystone(TEXT("WaystoneMirror"), 650.0f, TEXT("Waystone: the Mirror City"), MirrorStart, S.InvertedGarden);
		Waystone(TEXT("WaystoneCathedral"), 850.0f, TEXT("Waystone: the Cloud Cathedral"), CathedralStart, S.MirrorCity);
		Waystone(TEXT("WaystoneTurningRoom"), -850.0f, TEXT("Waystone: the Turning Room"), FVector(150, -4000, 110), S.FloatingSea);

		// --- The Turning Room (decision 0018 G1-G4): an optional challenge room with real gravity. Two floors with a pit
		// between them and one long ceiling. The floor plate turns your own gravity up (you fall to the ceiling and walk on
		// it, upside down, over the pit); the ceiling plate turns it back down onto the far floor. Fall into the pit and you
		// recover your footing; fall "up" past the ceiling's end and the room sets you back at the door. The plinth runs
		// the same route as a time trial (Timed challenges: standard, relaxed or untimed).
		const FVector RoomStart(150, -4000, 110);
		B.Box(TEXT("Turning_FloorA"), FVector(400, -4000, -25), FVector(800, 800, 50));
		B.Box(TEXT("Turning_FloorB"), FVector(2000, -4000, -25), FVector(800, 800, 50));
		B.Box(TEXT("Turning_Ceiling"), FVector(1000, -4000, 625), FVector(2000, 800, 50));
		B.Box(TEXT("Turning_WallN"), FVector(1200, -3580, 300), FVector(2400, 40, 700));
		B.Box(TEXT("Turning_WallS"), FVector(1200, -4420, 300), FVector(2400, 40, 700));
		B.Box(TEXT("Turning_WallW"), FVector(-20, -4000, 300), FVector(40, 800, 700));
		B.Box(TEXT("Turning_WallE"), FVector(2420, -4000, 300), FVector(40, 800, 700));
		AMeridianGravityRoom* Room = B.ActorOf<AMeridianGravityRoom>(TEXT("TurningRoomBounds"), FVector(1200, -4000, 300));
		Room->Bounds->SetBoxExtent(FVector(1250, 450, 450));
		Room->ResetLocation = RoomStart;
		Room->ResetYaw = 0.0f;
		Room->ResetMessage = FText::FromString(TEXT("You fall up past the end of the ceiling, and the room turns you the right way up at the door."));
		AMeridianGravityPlate* PlateUp = B.ActorOf<AMeridianGravityPlate>(TEXT("TurningPlateUp"), FVector(500, -4000, 1), FVector(2.0f, 2.0f, 0.02f));
		PlateUp->NewGravity = FVector(0, 0, 1);
		PlateUp->TurnMessage = FText::FromString(TEXT("The plate hums. Down swings over your head and you fall upward, onto the ceiling."));
		PlateUp->TurnSound = GravityCue;
		AMeridianGravityPlate* PlateDown = B.ActorOf<AMeridianGravityPlate>(TEXT("TurningPlateDown"), FVector(1800, -4000, 599), FVector(2.0f, 2.0f, 0.02f));
		PlateDown->NewGravity = FVector(0, 0, -1);
		PlateDown->TurnMessage = FText::FromString(TEXT("The ceiling plate hums: the floor is down again, and you drop onto it."));
		PlateDown->TurnSound = GravityCue;
		B.Volume(TEXT("EnterTurningRoom"), FVector(150, -4000, 100), FVector(150, 400, 100),
			{ StartQuest(S.TurningRoom, /*bRequired*/ true),
			  Message(TEXT("The Turning Room. Plates in the floor and the ceiling turn your own gravity. Cross to the far floor.")) });
		B.Volume(TEXT("TurningRoomFar"), FVector(2200, -4000, 100), FVector(150, 400, 100),
			{ Objective(S.TurningRoom, TEXT("CrossTheRoom"), false),
			  Message(TEXT("Across. The plinth by the door keeps time for anyone who wants to run the room again.")) });
		AMeridianTimeTrial* Trial = B.InteractableOf<AMeridianTimeTrial>(TEXT("TrialPlinth"), FVector(150, -3700, 60), FVector(60, 60, 120), TEXT("Start the trial"),
			TEXT("Trial plinth"));
		Trial->BaseTimeLimitSeconds = 14.0f;
		Trial->StartLocation = RoomStart;
		Trial->StartYaw = 0.0f;
		Trial->GateCentres = { FVector(1200, -4000, 500), FVector(2200, -4000, 100) };
		Trial->GateExtents = { FVector(150, 400, 130), FVector(150, 400, 120) };
		Trial->BestTimeKey = TEXT("Dream_TrialBestTenths");
		Trial->RewardActions = { Objective(S.TurningRoom, TEXT("BeatTheTrial"), false) };
		Trial->GateSound = TSoftObjectPtr<USoundBase>(FSoftObjectPath(TEXT("/Game/Core/Audio/W07/SW_TrialCheckpoint.SW_TrialCheckpoint")));
		Trial->FinishSound = TSoftObjectPtr<USoundBase>(FSoftObjectPath(TEXT("/Game/Core/Audio/W07/SW_TrialFinish.SW_TrialFinish")));
		B.Interactable(TEXT("WaystoneFromTurningRoom"), FVector(150, -4300, 80), FVector(60, 60, 160), TEXT("Travel"), TEXT("Waystone: the arrival island"),
			{ MovePlayer(Arrival, 0.0f) });

		// --- Floating Archipelago (7.1): one gravity rule, one anchor pair, one bridge, one reset path.
		B.DreamField(TEXT("Field_Archipelago"), Archipelago, FVector(1800, 0, 600), FVector(1600, 1700, 1300), true, false);
		B.Volume(TEXT("EnterDreamSea"), FVector(450, 0, 100), FVector(150, 600, 200), { Objective(S.FloatingSea, TEXT("EnterDreamSea"), false) });
		B.Interactable(TEXT("ArchRuleTablet"), FVector(700, 600, 90), FVector(120, 30, 160), TEXT("Read"), TEXT("Rule tablet"),
			{ Objective(S.FloatingSea, TEXT("ReadTheRule")),
			  Message(TEXT("'Within the field, down is wherever the gold anchors say. Stand in a ring and use Dream Rules: you fall to its twin, and loose dream matter falls with you.'")) });
		AMeridianInteractableActor* Pillar = B.Interactable(TEXT("AnchorPillar"), FVector(300, -500, 90), FVector(80, 80, 180), TEXT("Attune"), TEXT("Anchor pillar"),
			{ Objective(S.FloatingSea, TEXT("AttuneToAnchor")), UnlockAbility(MeridianTags::Ability_DreamRules),
			  Message(TEXT("The pillar hums in your hands. Dream Rules [Ability] turns the rule of the anchor you stand on.")) });
		Pillar->Conditions = { ObjectiveDone(S.FloatingSea, TEXT("ReadTheRule")) };
		Pillar->ConditionFailedMessage = FText::FromString(TEXT("The pillar is silent. Read the rule tablet first."));
		GravityAnchor(TEXT("ArchAnchorLow"), Archipelago, FVector(1400, 0, 5), FVector(1400, 0, 1310),
			TEXT("A gold ring, humming. Turn gravity here and you fall upward onto the island overhead; loose matter falls with you."),
			TEXT("You fall upward and land on the island overhead."));
		B.Box(TEXT("Arch_UpperLanding"), FVector(1400, 0, 1175), FVector(800, 800, 50));
		GravityAnchor(TEXT("ArchAnchorHigh"), Archipelago, FVector(1400, 0, 1205), FVector(1400, 0, 110),
			TEXT("The twin ring. Turn gravity here to fall back to the island below."), TEXT("You drop back to the island below."));
		B.Volume(TEXT("TurnGravity"), FVector(1400, 0, 1300), FVector(380, 380, 150), { Objective(S.FloatingSea, TEXT("TurnGravity"), false) });
		B.Box(TEXT("Arch_AnchorIsland"), FVector(2800, 0, 1175), FVector(800, 800, 50));
		B.DreamMatter(TEXT("ArchFallenBridge"), Archipelago, TEXT("The fallen bridge"),
			Matter(FVector(700, -750, 20), FVector(2100, 0, 1180), FVector(350, 150, 20), true, true, true));
		B.Volume(TEXT("CrossTheSky"), FVector(2700, 0, 1300), FVector(250, 380, 150), { Objective(S.FloatingSea, TEXT("CrossTheSky"), false) });
		AMeridianDreamRuleStone* ArchStone = B.InteractableOf<AMeridianDreamRuleStone>(TEXT("ArchRuleStone"), FVector(3000, 0, 1260), FVector(80, 80, 120),
			TEXT("Restore"), TEXT("Rule stone"), { Objective(S.FloatingSea, TEXT("StabilizeArchipelago")), StartQuest(S.InvertedGarden),
				Message(TEXT("The archipelago's rule settles. Far off, a garden hangs upside down.")) });
		ArchStone->FieldId = Archipelago;
		ArchStone->bRequireGravity = true;
		ArchStone->RequiredGravity = EMeridianDreamGravity::Up;
		ArchStone->UnsettledMessage = FText::FromString(TEXT("The stone remembers the bridge in the sky. Turn gravity so it falls back up."));
		LightBridge(TEXT("PathToGarden"), FVector(3100, 300, 1290), TEXT("Light bridge: the Inverted Garden"), GardenStart,
			ObjectiveDone(S.FloatingSea, TEXT("StabilizeArchipelago")));
		B.Interactable(TEXT("ArchDescend"), FVector(3100, -300, 1290), FVector(60, 60, 160), TEXT("Descend"), TEXT("Light stair: the arrival island"),
			{ MovePlayer(Arrival, 0.0f) });

		// --- The Inverted Garden (7.2): the time lens alone, then time and gravity together.
		B.DreamField(TEXT("Field_Garden"), Garden, FVector(7700, 0, 600), FVector(2500, 1300, 1300), true, true);
		B.Box(TEXT("Garden_Terrace"), FVector(6000, 0, -25), FVector(1600, 1600, 50));
		B.Volume(TEXT("EnterGarden"), FVector(5600, 0, 100), FVector(200, 500, 200), { Objective(S.InvertedGarden, TEXT("EnterGarden"), false) });
		TimeLens(TEXT("GardenLensTerrace"), Garden, FVector(6300, 400, 5),
			TEXT("A time lens: through it the garden is young. Use Dream Rules here to show the past; the vine across the gap was alive then."),
			{ Objective(S.InvertedGarden, TEXT("ReadTheLens"), false) });
		B.DreamMatter(TEXT("GardenVine"), Garden, TEXT("The living vine"),
			Matter(FVector(7100, 0, -20), FVector(7100, 0, -20), FVector(350, 150, 20), false, false, true));
		B.Box(TEXT("Garden_Orchard"), FVector(8000, 0, -25), FVector(1200, 1200, 50));
		B.Volume(TEXT("CrossTheVine"), FVector(7700, 0, 100), FVector(200, 400, 200), { Objective(S.InvertedGarden, TEXT("CrossTheVine"), false) });
		TimeLens(TEXT("GardenLensOrchard"), Garden, FVector(7800, -400, 5), TEXT("A second lens, on this side of the gap."));
		GravityAnchor(TEXT("GardenAnchorLow"), Garden, FVector(8250, 250, 5), FVector(8250, 250, 1310),
			TEXT("A gold ring under the hanging garden. Whatever lies loose here falls up with you."), TEXT("You fall upward into the inverted garden."));
		B.DreamMatter(TEXT("GardenTree"), Garden, TEXT("The fallen tree"),
			Matter(FVector(8050, -50, 20), FVector(8900, 250, 1180), FVector(350, 150, 20), true, true, false));
		B.Box(TEXT("Garden_Inverted"), FVector(8250, 250, 1175), FVector(700, 700, 50));
		GravityAnchor(TEXT("GardenAnchorHigh"), Garden, FVector(8250, 250, 1205), FVector(8250, 250, 110),
			TEXT("The twin ring. Turn gravity here to drop back to the orchard."), TEXT("You drop back to the orchard."));
		B.Volume(TEXT("ReachInvertedGarden"), FVector(8250, 250, 1300), FVector(330, 330, 150), { Objective(S.InvertedGarden, TEXT("ReachInvertedGarden"), false) });
		B.Box(TEXT("Garden_Bloom"), FVector(9600, 250, 1175), FVector(800, 800, 50));
		AMeridianDreamRuleStone* Bloom = B.InteractableOf<AMeridianDreamRuleStone>(TEXT("MemoryBloom"), FVector(9700, 250, 1260), FVector(100, 100, 120),
			TEXT("Open"), TEXT("Memory bloom"), { Objective(S.InvertedGarden, TEXT("OpenTheBloom")), StartQuest(S.MirrorCity),
				Message(TEXT("The bloom opens on a memory: a child planting a tree that would one day hang upside down.")) });
		Bloom->FieldId = Garden;
		Bloom->bRequireGravity = true;
		Bloom->RequiredGravity = EMeridianDreamGravity::Up;
		Bloom->bRequireTime = true;
		Bloom->RequiredTime = EMeridianDreamTime::Present;
		Bloom->UnsettledMessage = FText::FromString(TEXT("The bloom stays shut. It wants the garden as it is now, with its tree fallen into the sky."));
		LightBridge(TEXT("PathToMirror"), FVector(9900, 550, 1290), TEXT("Light bridge: the Mirror City"), MirrorStart,
			ObjectiveDone(S.InvertedGarden, TEXT("OpenTheBloom")));
		ResetStone(TEXT("GardenResetStone"), Garden, FVector(5400, -500, 60), GardenStart);
		B.Interactable(TEXT("CompassMemory"), FVector(8400, -450, 40), FVector(40, 40, 40), TEXT("Take"), TEXT("Symbolic memory"),
			{ StartQuest(S.SymbolicMemories), Objective(S.SymbolicMemories, TEXT("FindCompassMemory"), false),
			  Message(TEXT("A child's compass that points at whoever holds it.")) });

		// --- The Mirror City (7.3): the city and its upside-down twin. The original matches what you carried here.
		B.DreamField(TEXT("Field_Mirror"), Mirror, FVector(12900, 0, 600), FVector(1300, 1300, 1300), true, false);
		B.Box(TEXT("Mirror_Lower"), FVector(12800, 0, -25), FVector(2400, 2000, 50));
		B.Volume(TEXT("EnterMirrorCity"), FVector(11900, 0, 100), FVector(200, 500, 200), { Objective(S.MirrorCity, TEXT("EnterMirrorCity"), false) });
		B.Interactable(TEXT("MirrorStudyLower"), FVector(12600, 600, 90), FVector(200, 40, 160), TEXT("Study"), TEXT("The Cartographer's study"),
			{ Objective(S.MirrorCity, TEXT("StudyLowerCity"), false),
			  Message(TEXT("The Cartographer's study. The route plate reads 3-7, right to left, and the compass rose names west as north.")) });
		B.Interactable(TEXT("MirrorDoorLower"), FVector(13400, 0, 100), FVector(40, 200, 200), TEXT("Claim"), TEXT("Study door"),
			{ Message(TEXT("The door is cold glass. Everything here is reversed: the plate reads backwards to the route you carried from the Last Signal. This city is the reflection.")) });
		GravityAnchor(TEXT("MirrorAnchorLow"), Mirror, FVector(13000, -500, 5), FVector(13000, -500, 1310),
			TEXT("A gold ring. Above, the same city hangs upside down."), TEXT("You fall upward into the hanging city."));
		B.Box(TEXT("Mirror_Upper"), FVector(12800, 0, 1175), FVector(2000, 1600, 50));
		GravityAnchor(TEXT("MirrorAnchorHigh"), Mirror, FVector(13000, -500, 1205), FVector(13000, -500, 110),
			TEXT("The twin ring. Turn gravity here to drop back to the lower city."), TEXT("You drop back to the lower city."));
		B.Interactable(TEXT("MirrorStudyUpper"), FVector(12600, 600, 1290), FVector(200, 40, 160), TEXT("Study"), TEXT("The Cartographer's study"),
			{ Objective(S.MirrorCity, TEXT("StudyUpperCity"), false),
			  Message(TEXT("The same study, hanging upside down. Here the route plate reads 7-3, as the Last Signal route did, and the compass points true. A reflection reverses; a memory does not.")) });
		AMeridianInteractableActor* Claim = B.Interactable(TEXT("MirrorDoorUpper"), FVector(13400, 0, 1300), FVector(40, 200, 200), TEXT("Claim"), TEXT("Study door"),
			{ Objective(S.MirrorCity, TEXT("ClaimTheOriginal")), Dialogue(S.Reflection) });
		Claim->Conditions = { ObjectiveDone(S.MirrorCity, TEXT("StudyLowerCity")), ObjectiveDone(S.MirrorCity, TEXT("StudyUpperCity")),
			HasEvidence(TEXT("Evidence.W02.TrainRoute")) };
		Claim->ConditionFailedMessage = FText::FromString(TEXT("Compare both studies first. The original is the one that matches what you carried here."));
		LightBridge(TEXT("PathToCathedral"), FVector(13600, 600, 1290), TEXT("Light bridge: the Cloud Cathedral"), CathedralStart, QuestDone(S.MirrorCity),
			{ StartQuest(S.ConvergenceInterface) });
		ResetStone(TEXT("MirrorResetStone"), Mirror, FVector(11700, -600, 60), MirrorStart);

		// --- The Cloud Cathedral and the Fractured Observatory (7.4): both rules together, then the Convergence interface.
		B.DreamField(TEXT("Field_Cathedral"), Cathedral, FVector(18200, 0, 600), FVector(2000, 1300, 1300), true, true);
		B.Box(TEXT("Cathedral_Nave"), FVector(17600, 0, -25), FVector(2400, 2000, 50));
		B.Volume(TEXT("EnterCathedral"), FVector(16700, 0, 100), FVector(200, 500, 200), { Objective(S.ConvergenceInterface, TEXT("EnterCathedral"), false) });
		TimeLens(TEXT("CathedralLensNave"), Cathedral, FVector(17000, 500, 5),
			TEXT("A time lens. Through it the scaffold still stands, before it fell across the anchor, and the great bell is not yet cast."));
		B.Interactable(TEXT("CathedralPlaque"), FVector(17300, -650, 90), FVector(100, 30, 120), TEXT("Read"), TEXT("Plaque"),
			{ Message(TEXT("A gold ring lies buried under the fallen scaffold. Before the scaffold fell, the ring was clear.")) });
		GravityAnchor(TEXT("CathedralAnchorLow"), Cathedral, FVector(18000, 0, 5), FVector(18000, 0, 1310),
			TEXT("A gold ring. Turn gravity here to fall up into the vault."), TEXT("You fall upward into the vault."));
		B.DreamMatter(TEXT("CathedralScaffold"), Cathedral, TEXT("The fallen scaffold"),
			Matter(FVector(18000, 0, 60), FVector(18000, 0, 60), FVector(200, 200, 60), false, true, false));
		B.DreamMatter(TEXT("CathedralScaffoldStanding"), Cathedral, TEXT("The standing scaffold"),
			Matter(FVector(18000, 900, 300), FVector(18000, 900, 300), FVector(150, 50, 300), false, false, true));
		B.DreamMatter(TEXT("CathedralBell"), Cathedral, TEXT("The great bell's beam"),
			Matter(FVector(17200, -600, 20), FVector(18850, 0, 1180), FVector(450, 150, 20), true, true, false));
		B.Box(TEXT("Cathedral_Vault"), FVector(18000, 0, 1175), FVector(900, 900, 50));
		GravityAnchor(TEXT("CathedralAnchorHigh"), Cathedral, FVector(18000, 0, 1205), FVector(18000, 0, 110),
			TEXT("The twin ring. Below, the anchor it answers to."), TEXT("You drop back into the nave."));
		TimeLens(TEXT("CathedralLensVault"), Cathedral, FVector(18200, 300, 1205), TEXT("A lens in the vault. In the present, the great bell hangs across the gap."));
		// The guardian (7.4; decision 0017 E2; 07_Dreamwalker.md "one guardian encounter … test understanding of rules"): a stone
		// sentinel watches the buried anchor, but only in the present. Turned to the past at the nave lens, it has not been carved yet.
		FMeridianDetectorParams SentinelSight;
		SentinelSight.RangeCm = 1000.0f;
		SentinelSight.HalfAngleDegrees = 40.0f;
		SentinelSight.SecondsToAlert = 1.2f;
		SentinelSight.SecondsToForget = 3.0f;
		AMeridianDreamSentinel* Sentinel = Cast<AMeridianDreamSentinel>(B.Detector(TEXT("CathedralSentinel"), FVector(18700, 0, 150), 180.0f, SentinelSight,
			CathedralStart, 0.0f, AMeridianDreamSentinel::StaticClass()));
		Sentinel->FieldId = Cathedral;
		Sentinel->ExistsIn = EMeridianDreamTime::Present;
		Sentinel->SetActorScale3D(FVector(2.0f, 2.0f, 3.0f));
		Sentinel->DisplayName = FText::FromString(TEXT("sentinel"));
		Sentinel->ReadoutLabel = FText::FromString(TEXT("Sentinel"));
		Sentinel->SensorPitchDegrees = -15.0f;
		Sentinel->SweepDegrees = 30.0f;
		Sentinel->SweepPeriodSeconds = 8.0f;
		Sentinel->bAlwaysWarnWhenSuspicious = true;
		Sentinel->SuspiciousWarning = FText::FromString(TEXT("Stone grinds at the far end of the nave. The sentinel is turning its head."));
		Sentinel->AlertMessage = FText::FromString(TEXT("The sentinel's stone eyes find you, and the dream folds you back to the cathedral door. It only stands in the present."));
		Sentinel->AlertSound = TSoftObjectPtr<USoundBase>(FSoftObjectPath(TEXT("/Game/Core/Audio/W07/SW_SentinelWake.SW_SentinelWake")));
		B.Volume(TEXT("ReachTheVault"), FVector(18000, 0, 1300), FVector(430, 430, 150), { Objective(S.ConvergenceInterface, TEXT("ReachTheVault"), false) });
		B.Box(TEXT("Observatory_Floor"), FVector(19700, 0, 1175), FVector(1000, 1000, 50));
		B.Volume(TEXT("CrossTheBell"), FVector(19500, 0, 1300), FVector(250, 450, 150), { Objective(S.ConvergenceInterface, TEXT("CrossTheBell"), false) });
		B.Interactable(TEXT("ConvergenceInterface"), FVector(19950, 0, 1300), FVector(100, 300, 200), TEXT("Read"), TEXT("Convergence interface"),
			{ Objective(S.ConvergenceInterface, TEXT("ReadTheInterface")),
			  Message(TEXT("The interface maps eight worlds held apart by eight Anchors. Every fracture runs back to one event, the Convergence Attempt, which tried to pull the worlds into one. Beneath it, fainter, is an older crack the interface cannot date.")) });
		B.Interactable(TEXT("ObservatoryGate"), FVector(19700, -700, 1400), FVector(400, 60, 400), TEXT("Step through"), TEXT("Return gate"),
			{ Objective(S.ConvergenceInterface, TEXT("ReturnThroughGate"), false), Travel(MeridianTags::World_W00_Meridian) });
		ResetStone(TEXT("CathedralResetStone"), Cathedral, FVector(16500, -700, 60), CathedralStart);
		B.Interactable(TEXT("MapMemory"), FVector(16800, 800, 40), FVector(40, 40, 40), TEXT("Take"), TEXT("Symbolic memory"),
			{ StartQuest(S.SymbolicMemories), Objective(S.SymbolicMemories, TEXT("FindMapMemory"), false),
			  Message(TEXT("A folded map of a coastline that does not exist, in a child's hand.")) });

		// Side mission: the Cartographer's Sketches (decision 0022): visual secrets on three islands.
		auto Sketch = [&B, &S](const TCHAR* Label, const FVector& Center, const TCHAR* ObjectiveId, const TCHAR* Text)
		{
			B.Interactable(Label, Center, FVector(60, 10, 80), TEXT("Look"), TEXT("Faint sketch"),
				{ StartQuest(S.CartographerSketches), Objective(S.CartographerSketches, ObjectiveId, false), Message(Text) });
		};
		Sketch(TEXT("SketchArrival"), FVector(900, -850, 40), TEXT("FindFirstSketch"), // clear of the waystones at x -150
			TEXT("A gate scratched into the stone, drawn from below, as if by someone lying under it."));
		Sketch(TEXT("SketchGarden"), FVector(6500, -650, 40), TEXT("FindSecondSketch"),
			TEXT("The same gate, drawn from above. The lines go through the ground and keep going."));
		Sketch(TEXT("SketchMirror"), FVector(11900, 850, 40), TEXT("FindThirdSketch"),
			TEXT("The gate a third time, drawn from inside itself. Under it, in a child's hand: 'all three are true'."));

		return B.Save();
	}

	/** Chapter 8: floodplain → river delta → field station → fossil corridor → the guardian's ash field (Docs/Design/W08_Primeval_Data.md). */
	bool BuildPrimeval(const FMeridianSliceContent& S)
	{
		FMeridianGrayboxBuilder B(TEXT("/Game/Worlds/W08_Primeval/L_W08_Primeval"), -1000.0f);
		B.Lighting();
		const TCHAR* Trike = TEXT("Triceratops");
		auto Sign = [](const TCHAR* Species, EMeridianSignKind Kind) { return MeridianEcology::SignEvidenceId(FName(Species), Kind, TEXT("W08")); };

		// --- Fern Floodplain (8.1): read the ground, open the field kit, hear the herd, file the first dossier.
		B.Box(TEXT("Basin_Floodplain"), FVector(2000, 0, -25), FVector(5200, 4000, 50));
		B.Arrival(FVector(0, 0, 110), 0.0f, MeridianTags::Arrival_W08_Entry);
		B.Volume(TEXT("W08_ArrivalStart"), FVector(0, 0, 100), FVector(200, 300, 200),
			{ StartQuest(S.BeforeTheMap), Message(TEXT("Primeval. Fern and mud to the horizon, and somewhere close, something very large breathing.")) });
		AMeridianObjectiveVolume* KeptLine = B.Volume(TEXT("W08_ArrivalKept"), FVector(0, 0, 100), FVector(200, 300, 200),
			{ Message(TEXT("Faint as a reflection, behind you: 'Go on. I'll keep the door.'")) });
		KeptLine->Conditions = { ChoiceIs(TEXT("Choice.W07.Reflection"), TEXT("Kept")) };
		AMeridianObjectiveVolume* CrewMap = B.Volume(TEXT("W08_ArrivalCrewTrust"), FVector(0, 0, 100), FVector(200, 300, 200),
			{ Message(TEXT("Mara, over the radio: 'The crew marked the river crossings on your map. Mind the big ones.'")) });
		CrewMap->Conditions = { WorldStateAtLeast(TEXT("Train_Crew_Trust"), 6) };
		AMeridianObjectiveVolume* CrewSilent = B.Volume(TEXT("W08_ArrivalCrewQuiet"), FVector(0, 0, 100), FVector(200, 300, 200),
			{ Message(TEXT("The radio carries the train's engine, faint and steady. No one speaks.")) });
		CrewSilent->Conditions = { WorldStateAtLeast(TEXT("Train_Crew_Trust"), 6, /*bNegate*/ true) };
		AMeridianObjectiveVolume* ReleasedLine = B.Volume(TEXT("W08_ArrivalReleased"), FVector(0, 0, 100), FVector(200, 300, 200),
			{ Message(TEXT("The gate is quiet behind you. The reflection is at rest.")) });
		ReleasedLine->Conditions = { ChoiceIs(TEXT("Choice.W07.Reflection"), TEXT("Released")) };
		B.Interactable(TEXT("W08ReturnGate"), FVector(-450, 0, 200), FVector(60, 400, 400), TEXT("Step through"), TEXT("Return gate"),
			{ Objective(S.GuardianOfTheBasin, TEXT("ReturnThroughGate"), false), Travel(MeridianTags::World_W00_Meridian) });
		B.Volume(TEXT("EnterBasin"), FVector(500, 0, 100), FVector(150, 800, 200), { Objective(S.BeforeTheMap, TEXT("EnterBasin"), false) });
		AMeridianInteractableActor* Kit = B.Interactable(TEXT("FieldKit"), FVector(800, -500, 60), FVector(120, 80, 100), TEXT("Open"), TEXT("Field kit"),
			{ Objective(S.BeforeTheMap, TEXT("OpenFieldKit")), UnlockAbility(MeridianTags::Ability_FieldStudy),
			  Message(TEXT("Scanner, recorder, scale bar. Field Study [Ability]: record what you can see, or the call you hear, and keep the doubt honest.")) });
		Kit->Conditions = { ObjectiveDone(S.BeforeTheMap, TEXT("ReadTracks")), ObjectiveDone(S.BeforeTheMap, TEXT("ReadFeedingSign")) };
		Kit->ConditionFailedMessage = FText::FromString(TEXT("Read the ground first. The kit is for confirming what the signs suggest."));
		AMeridianInteractableActor* Dossier = B.Interactable(TEXT("DossierTable"), FVector(800, 500, 60), FVector(150, 100, 100), TEXT("File"), TEXT("Species dossier"),
			{ Objective(S.BeforeTheMap, TEXT("FileFirstDossier")), StartQuest(S.HerdsAtTheRiver),
			  Message(TEXT("Dossier: Triceratops, probable. Observed: tracks, browsing, a call. Interpreted: a small herd moving toward the river.")) });
		Dossier->Conditions = { HasEvidence(Sign(Trike, EMeridianSignKind::Track)), HasEvidence(Sign(Trike, EMeridianSignKind::Feeding)),
			HasEvidence(Sign(Trike, EMeridianSignKind::Call)) };
		Dossier->ConditionFailedMessage = FText::FromString(TEXT("Not enough to file yet. A track, a feeding sign and a call would make the identification probable."));
		AMeridianFieldSign* Tracks = B.InteractableOf<AMeridianFieldSign>(TEXT("TriceratopsTracks"), FVector(1500, 700, 5), FVector(150, 100, 10), TEXT("Read"),
			TEXT("Tracks"), { Objective(S.BeforeTheMap, TEXT("ReadTracks"), false),
				Message(TEXT("Broad four-toed fore prints, three-toed hind prints: a heavy quadruped, several of them, heading east.")) });
		Tracks->SpeciesId = Trike;
		Tracks->SpeciesName = FText::FromString(TEXT("Triceratops"));
		Tracks->Kind = EMeridianSignKind::Track;
		AMeridianFieldSign* Cycads = B.InteractableOf<AMeridianFieldSign>(TEXT("BrowsedCycads"), FVector(1800, -700, 60), FVector(100, 100, 120), TEXT("Read"),
			TEXT("Browsed cycads"), { Objective(S.BeforeTheMap, TEXT("ReadFeedingSign"), false),
				Message(TEXT("Cycad fronds sheared low and clean: a beaked browser, feeding near the ground.")) });
		Cycads->SpeciesId = Trike;
		Cycads->SpeciesName = FText::FromString(TEXT("Triceratops"));
		Cycads->Kind = EMeridianSignKind::Feeding;
		B.Box(TEXT("FernBank"), FVector(2700, 0, 200), FVector(100, 2400, 400));
		FMeridianWildlifeParams HerdParams;
		HerdParams.Temperament = EMeridianTemperament::Territorial;
		HerdParams.AwarenessRadius = 1500.0f;
		HerdParams.ComfortRadius = 800.0f;
		HerdParams.ReactSeconds = 2.0f;
		const TSoftObjectPtr<USoundBase> TrikeCall(FSoftObjectPath(TEXT("/Game/Core/Audio/W08/SW_CallTriceratops.SW_CallTriceratops")));
		auto HerdMember = [&B, &HerdParams, &TrikeCall, Trike](const TCHAR* Label, const FVector& Start, const FVector& River)
		{
			AMeridianWildlife* Animal = B.Wildlife(Label, Start, FVector(300, 120, 200), Trike, TEXT("Triceratops"), HerdParams);
			Animal->PatrolPoints = { Start, River };
			Animal->Speed = 200.0f;
			Animal->RetreatPoint = Start;
			Animal->ObserveRange = 2600.0f;
			Animal->bCalls = true;
			Animal->CallHearingRange = 7000.0f;
			Animal->CallSound = TrikeCall;
			Animal->WaryMessage = FText::FromString(TEXT("The triceratops lowers its frill toward you. Too close."));
			Animal->ReactMessage = FText::FromString(TEXT("The triceratops bluff-charges and stops short. Give the herd room."));
		};
		HerdMember(TEXT("TriceratopsA"), FVector(3600, -400, 150), FVector(6200, 900, 150));
		HerdMember(TEXT("TriceratopsB"), FVector(3800, 400, 150), FVector(6400, 700, 150));

		// --- The basin roster (decision 0019; 08_Primeval.md species notes; Dinosaur_Species_Bible.md). Graybox bodies sized to
		// each animal, each with its own behaviour set and a sign to read; a sighting with Field Study files it.
		auto RosterSign = [&B, &S](const TCHAR* Label, const FVector& Where, const FVector& Size, const TCHAR* Name, const TCHAR* Species,
			const TCHAR* SpeciesName, EMeridianSignKind Kind, const TCHAR* Text)
		{
			AMeridianFieldSign* SignActor = B.InteractableOf<AMeridianFieldSign>(Label, Where, Size, TEXT("Read"), Name,
				{ StartQuest(S.BasinRoster), Message(Text) });
			SignActor->SpeciesId = Species;
			SignActor->SpeciesName = FText::FromString(SpeciesName);
			SignActor->Kind = Kind;
		};
		auto RosterAnimal = [&B, &S](const TCHAR* Label, const FVector& Start, const FVector& End, const FVector& Size, const TCHAR* Species, const TCHAR* SpeciesName,
			const FMeridianWildlifeParams& Params, float Speed, const TCHAR* Objective, const TCHAR* Sighted, const TCHAR* Wary, const TCHAR* React)
		{
			AMeridianWildlife* Animal = B.Wildlife(Label, Start, Size, Species, SpeciesName, Params);
			Animal->PatrolPoints = { Start, End };
			Animal->Speed = Speed;
			Animal->RetreatPoint = Start + (Start - End).GetSafeNormal() * 400.0f;
			Animal->ObserveRange = 2600.0f;
			Animal->SightingActions = { StartQuest(S.BasinRoster), MeridianGraybox::Objective(S.BasinRoster, Objective, false), Message(Sighted) };
			Animal->WaryMessage = FText::FromString(Wary);
			Animal->ReactMessage = FText::FromString(React);
			return Animal;
		};
		// Brachiosaurus: a towering pair browsing the floodplain's north edge; slow, wide turns; they shift away from a crowd.
		FMeridianWildlifeParams SauropodParams;
		SauropodParams.Temperament = EMeridianTemperament::Skittish;
		SauropodParams.AwarenessRadius = 1100.0f;
		SauropodParams.ComfortRadius = 600.0f;
		SauropodParams.ReactSeconds = 3.0f;
		RosterAnimal(TEXT("BrachiosaurusA"), FVector(600, 1700, 600), FVector(1800, 1700, 600), FVector(350, 250, 1200), TEXT("Brachiosaurus"), TEXT("Brachiosaurus"),
			SauropodParams, 60.0f, TEXT("ObserveBrachiosaurus"),
			TEXT("Field Study: Brachiosaurus, a pair. Long forelimbs, the head twelve metres up in the crowns. Slow mass, wide turns."),
			TEXT("The sauropods stop browsing and turn their heads, slowly, toward you."),
			TEXT("The pair moves off with ground-shaking slowness. You were too close."));
		RosterSign(TEXT("BrachiosaurTracks"), FVector(1200, 900, 5), FVector(160, 160, 10), TEXT("Huge round prints"), TEXT("Brachiosaurus"), TEXT("Brachiosaurus"),
			EMeridianSignKind::Track, TEXT("Round prints a metre across, the front ones larger than the hind: a sauropod with long forelimbs."));
		// Stegosaurus: browses low at the delta's southern edge, keeps its spacing, and swings its tail only when crowded.
		FMeridianWildlifeParams StegoParams;
		StegoParams.Temperament = EMeridianTemperament::Territorial;
		StegoParams.AwarenessRadius = 1000.0f;
		StegoParams.ComfortRadius = 500.0f;
		StegoParams.ReactSeconds = 2.0f;
		RosterAnimal(TEXT("Stegosaurus"), FVector(6300, -1850, 130), FVector(6900, -1850, 130), FVector(400, 120, 260), TEXT("Stegosaurus"), TEXT("Stegosaurus"),
			StegoParams, 80.0f, TEXT("ObserveStegosaurus"),
			TEXT("Field Study: Stegosaurus. Low browsing posture, two rows of plates, a spiked tail held off the ground."),
			TEXT("The stegosaurus turns side-on and raises its tail: it wants space."),
			TEXT("The tail swings through the ferns where you would have been. Keep your distance."));
		RosterSign(TEXT("CroppedFerns"), FVector(6900, -600, 30), FVector(120, 120, 60), TEXT("Cropped ferns"), TEXT("Stegosaurus"), TEXT("Stegosaurus"),
			EMeridianSignKind::Feeding, TEXT("Ferns cropped low and evenly, under a metre high: a low browser, not the herd."));
		// Spinosaurus: at the river mouth, wading the shallows. Its hunting and swimming are labelled as interpretation.
		FMeridianWildlifeParams SpinoParams;
		SpinoParams.Temperament = EMeridianTemperament::Skittish;
		SpinoParams.AwarenessRadius = 1000.0f;
		SpinoParams.ComfortRadius = 500.0f;
		SpinoParams.ReactSeconds = 2.0f;
		RosterAnimal(TEXT("Spinosaurus"), FVector(7600, 1600, 150), FVector(8200, 1700, 150), FVector(450, 120, 300), TEXT("Spinosaurus"), TEXT("Spinosaurus"),
			SpinoParams, 90.0f, TEXT("ObserveSpinosaurus"),
			TEXT("Field Study: Spinosaurus, at the water's edge. A tall sail and a long, narrow snout. Interpretation, not certainty: it seems to hunt the shallows."),
			TEXT("The spinosaur lifts its snout from the water and watches you."),
			TEXT("The spinosaur wades off into the deeper channel."));
		RosterSign(TEXT("SpinosaurTracks"), FVector(6900, 800, 5), FVector(150, 100, 10), TEXT("Tracks at the waterline"), TEXT("Spinosaurus"), TEXT("Spinosaurus"),
			EMeridianSignKind::Track, TEXT("Long three-toed prints running into the water and out again. Whatever made them was at home in the shallows."));

		// --- River Delta (8.2): watch the crossing from the blind, place a camera trap on the route.
		B.Box(TEXT("Basin_Delta"), FVector(6550, 0, -25), FVector(3900, 4000, 50));
		B.Volume(TEXT("ReachRiver"), FVector(5000, -1300, 100), FVector(400, 400, 200), { Objective(S.HerdsAtTheRiver, TEXT("ReachRiver"), false) });
		AMeridianInteractableActor* Log = B.Interactable(TEXT("MigrationLog"), FVector(4800, -1500, 80), FVector(80, 60, 120), TEXT("Log"), TEXT("Migration log"),
			{ Objective(S.HerdsAtTheRiver, TEXT("LogTheHerd")), StartQuest(S.BasinStation),
			  Message(TEXT("Logged from the blind: two adults, unhurried, crossing where the bank is lowest. Nobody spooked them.")) });
		Log->Conditions = { HasEvidence(Sign(Trike, EMeridianSignKind::Sighting)) };
		Log->ConditionFailedMessage = FText::FromString(TEXT("Nothing to log yet. Watch the herd from the blind with Field Study."));
		AMeridianCameraTrap* Trap = B.InteractableOf<AMeridianCameraTrap>(TEXT("RiverCameraTrap"), FVector(6100, 600, 80), FVector(40, 40, 160), TEXT("Place"),
			TEXT("Camera trap post"), { Objective(S.HerdsAtTheRiver, TEXT("PlaceCameraTrap")) });
		Trap->PhotoActions = { Objective(S.HerdsAtTheRiver, TEXT("PhotographTheCrossing"), false), StartQuest(S.BasinStation) };
		Trap->Conditions = { QuestActive(S.HerdsAtTheRiver) };
		Trap->ConditionFailedMessage = FText::FromString(TEXT("Not yet. Learn what crosses here first."));
		FMeridianWildlifeParams FlyerParams;
		FlyerParams.Temperament = EMeridianTemperament::Skittish;
		FlyerParams.AwarenessRadius = 400.0f;
		FlyerParams.ComfortRadius = 200.0f;
		AMeridianWildlife* Pterosaur = B.Wildlife(TEXT("Pteranodon"), FVector(6000, 1600, 900), FVector(200, 60, 40), TEXT("Pteranodon"),
			TEXT("Pteranodon (a pterosaur, not a dinosaur)"), FlyerParams);
		Pterosaur->PatrolPoints = { FVector(6000, 1600, 900), FVector(8000, 1600, 900) };
		Pterosaur->Speed = 400.0f;
		Pterosaur->RetreatPoint = FVector(8000, 1800, 1100);
		B.Interactable(TEXT("DamagedDrone"), FVector(7500, -1500, 40), FVector(80, 80, 40), TEXT("Inspect"), TEXT("Damaged research drone"),
			{ StartQuest(S.ResearchDrone), Objective(S.ResearchDrone, TEXT("FindDrone"), false),
			  Message(TEXT("A station drone, rotor snapped, nose in the mud. Its log case is thrown clear nearby.")) });
		AMeridianInteractableActor* DroneLog = B.Interactable(TEXT("DroneLogCase"), FVector(7700, -1350, 40), FVector(60, 40, 40), TEXT("Recover"), TEXT("Drone log case"),
			{ Objective(S.ResearchDrone, TEXT("RecoverDroneLog")), Message(TEXT("The last frames: the guardian, crossing the ash field, looking straight at the drone.")) });
		DroneLog->Conditions = { ObjectiveDone(S.ResearchDrone, TEXT("FindDrone")) };
		DroneLog->ConditionFailedMessage = FText::FromString(TEXT("A sealed case. Find what it fell from first."));

		// --- Abandoned Field Station (8.3): the fossil column, the researcher, and the basin's priority.
		B.Box(TEXT("Basin_Station"), FVector(9800, 0, -25), FVector(2600, 3600, 50));
		AMeridianObjectiveVolume* Station = B.Volume(TEXT("ReachStation"), FVector(8900, 0, 100), FVector(300, 900, 200),
			{ StartQuest(S.BasinStation), Objective(S.BasinStation, TEXT("ReachStation"), false) });
		Station->bOnce = false;
		B.Interactable(TEXT("StationCrate"), FVector(9500, -800, 60), FVector(120, 80, 100), TEXT("Open"), TEXT("Equipment crate"),
			{ Objective(S.BasinStation, TEXT("RecoverEquipment")), Message(TEXT("A field scanner, sample tubes, and a scale bar with someone's initials.")) });
		AMeridianInteractableActor* Column = B.Interactable(TEXT("FossilRecord"), FVector(10200, 600, 90), FVector(200, 40, 160), TEXT("Study"), TEXT("Fossil column"),
			{ Objective(S.BasinStation, TEXT("StudyFossilRecord")),
			  Message(TEXT("The station's fossil column: ordinary sediment, layer after layer, then a band of fused glass with Meridian alloy in it, far older than the Meridian. Something was here before it was built.")) });
		Column->Conditions = { ObjectiveDone(S.BasinStation, TEXT("RecoverEquipment")) };
		Column->ConditionFailedMessage = FText::FromString(TEXT("The column needs the scanner from the crate."));
		AMeridianInteractableActor* Radio = B.Interactable(TEXT("StationRadio"), FVector(10400, -600, 80), FVector(80, 60, 120), TEXT("Call"), TEXT("Station radio"),
			{ Objective(S.BasinStation, TEXT("CallTheResearcher")), StartQuest(S.OldestAnchor), Dialogue(S.StationChoice) });
		Radio->Conditions = { ObjectiveDone(S.BasinStation, TEXT("StudyFossilRecord")) };
		Radio->ConditionFailedMessage = FText::FromString(TEXT("Static. Study the column first; then you will know what to ask."));
		B.Box(TEXT("NestMounds"), FVector(10000, 1550, 30), FVector(500, 300, 60));
		B.RoomState(TEXT("NestCordon"), FVector(10000, 1200, 50), FVector(1400, 40, 100), { ChoiceIs(TEXT("Choice.W08.BasinPriority"), TEXT("Nests")) }, false);
		B.RoomState(TEXT("StationTentsOld"), FVector(9300, 900, 150), FVector(400, 300, 300), { ChoiceIs(TEXT("Choice.W08.BasinPriority"), TEXT("Station")) }, true);
		B.RoomState(TEXT("StationTentsNew"), FVector(8900, -1450, 150), FVector(400, 300, 300), { ChoiceIs(TEXT("Choice.W08.BasinPriority"), TEXT("Station")) }, false);
		B.RoomState(TEXT("InstrumentCase"), FVector(9800, -300, 40), FVector(80, 60, 60), { ChoiceIs(TEXT("Choice.W08.BasinPriority"), TEXT("Artifact")) }, false);

		// --- Cave and Fossil Corridor (8.4): the glass band in the strata, and the oldest Anchor.
		B.Box(TEXT("Basin_Corridor"), FVector(12600, 0, -25), FVector(3000, 1200, 50));
		B.Box(TEXT("Corridor_WallN"), FVector(12600, 650, 300), FVector(3000, 100, 600));
		B.Box(TEXT("Corridor_WallS"), FVector(12600, -650, 300), FVector(3000, 100, 600));
		AMeridianObjectiveVolume* Corridor = B.Volume(TEXT("EnterFossilCorridor"), FVector(11400, 0, 100), FVector(200, 500, 200),
			{ StartQuest(S.OldestAnchor), Objective(S.OldestAnchor, TEXT("EnterFossilCorridor"), false) });
		Corridor->bOnce = false;
		B.Interactable(TEXT("FossilStrata"), FVector(12200, 500, 120), FVector(300, 40, 200), TEXT("Map"), TEXT("Strata"),
			{ Objective(S.OldestAnchor, TEXT("MapTheStrata")),
			  Message(TEXT("You map the strata: the glass band runs through every layer of the wall, unbroken, older than the bones around it.")) });
		FMeridianWildlifeParams RaptorParams;
		RaptorParams.Temperament = EMeridianTemperament::Skittish;
		RaptorParams.AwarenessRadius = 900.0f;
		RaptorParams.ComfortRadius = 450.0f;
		AMeridianWildlife* Raptor = B.Wildlife(TEXT("Velociraptor"), FVector(12900, -300, 40), FVector(60, 40, 50), TEXT("Velociraptor"),
			TEXT("Velociraptor (turkey-sized, feathered)"), RaptorParams);
		Raptor->PatrolPoints = { FVector(12900, -300, 40), FVector(13300, 200, 40) };
		Raptor->Speed = 250.0f;
		Raptor->RetreatPoint = FVector(13800, -400, 40);
		B.Volume(TEXT("ReachTheOldestAnchor"), FVector(13500, 0, 100), FVector(300, 500, 200), { Objective(S.OldestAnchor, TEXT("ReachTheOldestAnchor"), false) });
		AMeridianInteractableActor* Anchor = B.Interactable(TEXT("OldestAnchor"), FVector(13950, 0, 150), FVector(100, 300, 300), TEXT("Recover"), TEXT("The oldest Anchor"),
			{ Objective(S.OldestAnchor, TEXT("RecoverAnchorCore")), StartQuest(S.GuardianOfTheBasin),
			  Message(TEXT("A cracked Anchor core, fused into stone that formed long before the Convergence Attempt. The first fracture is older than anyone's experiment.")) });
		Anchor->Conditions = { ObjectiveDone(S.OldestAnchor, TEXT("MapTheStrata")) };
		Anchor->ConditionFailedMessage = FText::FromString(TEXT("Map the strata first: you need to know which layer the core sits in."));

		// --- The guardian's ash field (8.5): read the territory, then cross while it walks away. Being seen costs position, never life.
		B.Box(TEXT("Basin_AshField"), FVector(16500, 0, -25), FVector(4800, 4000, 50));
		AMeridianFieldSign* RexTracks = B.InteractableOf<AMeridianFieldSign>(TEXT("TyrannosaurTracks"), FVector(14500, 0, 5), FVector(200, 120, 10), TEXT("Read"),
			TEXT("Huge tracks"), { StartQuest(S.GuardianOfTheBasin), Objective(S.GuardianOfTheBasin, TEXT("ReadTheTerritory"), false),
				Message(TEXT("Prints as long as your arm, a stride wider than you are tall, and fresh. This is its ground. Watch it, use the boulders, and cross while it walks away.")) });
		RexTracks->SpeciesId = TEXT("Tyrannosaurus");
		RexTracks->SpeciesName = FText::FromString(TEXT("Tyrannosaurus rex"));
		RexTracks->Kind = EMeridianSignKind::Track;
		B.Box(TEXT("BoulderNorth"), FVector(17100, 500, 250), FVector(600, 600, 500));
		B.Box(TEXT("BoulderSouth"), FVector(15900, -500, 250), FVector(600, 600, 500));
		FMeridianDetectorParams RexSenses;
		RexSenses.RangeCm = 2000.0f;
		RexSenses.HalfAngleDegrees = 35.0f;
		RexSenses.SecondsToAlert = 1.8f;
		RexSenses.SecondsToForget = 3.0f;
		AMeridianSecurityDetector* Guardian = B.Detector(TEXT("Guardian"), FVector(16500, -1600, 250), 90.0f, RexSenses, FVector(14800, 0, 110), 0.0f);
		Guardian->SetActorScale3D(FVector(3.0f, 3.0f, 3.0f));
		Guardian->DisplayName = FText::FromString(TEXT("Tyrannosaurus rex"));
		Guardian->ReadoutLabel = FText::FromString(TEXT("Predator"));
		Guardian->SensorPitchDegrees = -10.0f;
		Guardian->PatrolPoints = { FVector(16500, -1600, 250), FVector(16500, 1600, 250) };
		Guardian->PatrolSpeed = 220.0f;
		Guardian->bAlwaysWarnWhenSuspicious = true;
		Guardian->SuspiciousWarning = FText::FromString(TEXT("The ground goes still. The tyrannosaur has stopped to listen."));
		Guardian->AlertMessage = FText::FromString(TEXT("The tyrannosaur swings its head toward you. You back into the ferns before it commits, and it loses interest."));
		Guardian->AlertSound = TSoftObjectPtr<USoundBase>(FSoftObjectPath(TEXT("/Game/Core/Audio/W08/SW_GuardianRumble.SW_GuardianRumble")));
		Guardian->MovementCueSound = TSoftObjectPtr<USoundBase>(FSoftObjectPath(TEXT("/Game/Core/Audio/W08/SW_GuardianSteps.SW_GuardianSteps")));
		Guardian->MovementCueInterval = 1.8f;
		// The chase (decision 0018 P3): fully alerted, it charges, a little slower than you run. The authored escape is the
		// rock gap at the east edge of the ash field, two metres wide: you fit, it does not. Beyond it, it gives up.
		Guardian->bPursues = true;
		Guardian->bRespectsReducedIntensity = true;
		Guardian->PursuitSpeed = 380.0f;
		Guardian->CatchRadiusCm = 250.0f;
		Guardian->GiveUpSeconds = 5.0f;
		Guardian->bPursuitBlockedByWalls = true;
		Guardian->SafeZoneCentres = { FVector(18175, 0, 200) };
		Guardian->SafeZoneExtents = { FVector(125, 800, 400) };
		Guardian->PursuitMessage = FText::FromString(TEXT("The tyrannosaur commits: it charges. Run for the rock gap to the east; it is too narrow for it."));
		Guardian->EscapedMessage = FText::FromString(TEXT("It slams against the rocks, too broad for the gap, and turns away with a low rumble."));
		Guardian->PursuitSound = TSoftObjectPtr<USoundBase>(FSoftObjectPath(TEXT("/Game/Core/Audio/W08/SW_GuardianCharge.SW_GuardianCharge")));
		B.Box(TEXT("RockGapNorth"), FVector(17900, 400, 300), FVector(300, 600, 600));
		B.Box(TEXT("RockGapSouth"), FVector(17900, -400, 300), FVector(300, 600, 600));
		B.Volume(TEXT("CrossTheTerritory"), FVector(18500, 0, 100), FVector(200, 700, 200), { Objective(S.GuardianOfTheBasin, TEXT("CrossTheTerritory"), false) });
		B.Interactable(TEXT("GuardianGate"), FVector(18750, 0, 200), FVector(60, 400, 400), TEXT("Step through"), TEXT("Return gate"),
			{ Objective(S.GuardianOfTheBasin, TEXT("ReturnThroughGate"), false), Travel(MeridianTags::World_W00_Meridian) });

		// Side mission: Fossil Map (decision 0022). Three outcrops across the floodplain, one ash layer.
		auto Outcrop = [&B, &S](const TCHAR* Label, const FVector& Center, const TCHAR* ObjectiveId, const TCHAR* Text)
		{
			B.Interactable(Label, Center, FVector(160, 120, 120), TEXT("Map"), TEXT("Fossil outcrop"),
				{ StartQuest(S.FossilMap), Objective(S.FossilMap, ObjectiveId, false), Message(Text) });
		};
		Outcrop(TEXT("OutcropWest"), FVector(300, -1500, 60), TEXT("MapFirstOutcrop"), TEXT("Outcrop mapped: ferns pressed flat under a thin grey layer of ash."));
		Outcrop(TEXT("OutcropNorth"), FVector(-350, 1250, 60), TEXT("MapSecondOutcrop"), TEXT("Outcrop mapped: shells and a scatter of small bones, under the same grey layer."));
		Outcrop(TEXT("OutcropEast"), FVector(3400, 1550, 60), TEXT("MapThirdOutcrop"), TEXT("Outcrop mapped: tracks set in mud, sealed by the grey layer before the mud could dry."));
		AMeridianInteractableActor* FossilBoard = B.Interactable(TEXT("FossilMapBoard"), FVector(600, -500, 90), FVector(120, 40, 120), TEXT("Compare"), TEXT("Fossil map"),
			{ Objective(S.FossilMap, TEXT("CompareTheLayers")),
			  Message(TEXT("One ash layer under the whole floodplain, laid down in a single day. Something happened here all at once.")) });
		FossilBoard->Conditions = { ObjectiveDone(S.FossilMap, TEXT("MapFirstOutcrop")), ObjectiveDone(S.FossilMap, TEXT("MapSecondOutcrop")),
			ObjectiveDone(S.FossilMap, TEXT("MapThirdOutcrop")) };
		FossilBoard->ConditionFailedMessage = FText::FromString(TEXT("The map needs all three outcrops."));

		// Side mission: Environment Tracks (decision 0024): the basin's last great day, read from the ground.
		auto Track = [&B, &S](const TCHAR* Label, const FVector& Center, const TCHAR* Name, const TCHAR* ObjectiveId, const TCHAR* Text)
		{
			B.Interactable(Label, Center, FVector(140, 100, 30), TEXT("Read"), Name,
				{ StartQuest(S.EnvironmentTracks), Objective(S.EnvironmentTracks, ObjectiveId, false), Message(Text) });
		};
		Track(TEXT("FloodLine"), FVector(2000, -1700, 25), TEXT("Flood line"), TEXT("ReadTheFloodLine"),
			TEXT("A flood line on the bank, higher than any since: the river once filled this whole plain."));
		Track(TEXT("BurntFerns"), FVector(-300, -600, 25), TEXT("Burnt ferns"), TEXT("ReadTheBurntFerns"),
			TEXT("Ferns scorched on one side only, all facing the same way: a wind of fire from the east."));
		Track(TEXT("AshDrift"), FVector(3300, 1900, 25), TEXT("Ash drift"), TEXT("ReadTheAshDrift"),
			TEXT("Ash drifted against the rocks and never washed away: the same grey layer as the outcrops."));

		return B.Save();
	}

	/** Title backdrop: a dormant gate seen across the concourse floor. The menu itself is Slate (UMeridianMenuSubsystem). */
	bool BuildMainMenu()
	{
		FMeridianGrayboxBuilder B(UMeridianFrontEndSubsystem::MainMenuMap, -1000.0f);
		B.Lighting();
		B.GetWorld()->GetWorldSettings()->DefaultGameMode = AMeridianMenuGameMode::StaticClass();
		B.Box(TEXT("Menu_Floor"), FVector(0, 0, -25), FVector(3000, 3000, 50));
		// The dormant gate is the project's first original Blender asset (decision 0020), at 1.8x its modelled size.
		B.Mesh(TEXT("Menu_Gate"), TEXT("/Game/Props/Meridian/SM_MeridianGateRing"), FVector(0, 1200, 0), FRotator::ZeroRotator, FVector(1.8f));
		B.Box(TEXT("Menu_BackWall"), FVector(0, 1800, 500), FVector(3000, 100, 1000));
		B.Arrival(FVector(0, -700, 260), 90.0f, FGameplayTag()); // spectator camera start
		return B.Save();
	}
}

namespace
{
	/**
	 * The prop review level (decision 0020; backlog P0 "a small test map and calibration prop", P2 "lighting/material
	 * review level"): every imported prop beside known sizes. Not cooked into the game.
	 */
	bool BuildPropReview()
	{
		FMeridianGrayboxBuilder B(TEXT("/Game/Props/L_PropReview"), -1000.0f);
		B.Lighting();
		B.Box(TEXT("Review_Floor"), FVector(0, 0, -25), FVector(4000, 4000, 50));
		B.Mesh(TEXT("Review_CalibrationCube"), TEXT("/Game/Props/Calibration/SM_CalibrationCube_1m"), FVector(0, 0, 0));
		B.Box(TEXT("Review_ScaleFigure_175cm"), FVector(-250, 0, 87.5f), FVector(45, 30, 175)); // a 1.75 m person, for scale
		B.Box(TEXT("Review_Plinth_100cm"), FVector(-500, 0, 50), FVector(60, 60, 100));
		B.Mesh(TEXT("Review_CeramicVase"), TEXT("/Game/Props/PolyHaven/SM_CeramicVase04"), FVector(-500, 0, 100));
		B.Mesh(TEXT("Review_GateRing"), TEXT("/Game/Props/Meridian/SM_MeridianGateRing"), FVector(700, 0, 0));
		B.Arrival(FVector(0, -900, 170), 90.0f, FGameplayTag());
		return B.Save();
	}
}

namespace MeridianSliceMaps
{
	bool Build(const FMeridianSliceContent& Slice)
	{
		const bool bReview = BuildPropReview();
		const bool bMenu = BuildMainMenu();
		const bool bHub = BuildHub(Slice);
		const bool bEchoes = BuildEchoes(Slice);
		const bool bLastSignal = BuildLastSignal(Slice);
		const bool bHouse = BuildHouse(Slice);
		const bool bWildEarth = BuildWildEarth(Slice);
		const bool bDeepBlue = BuildDeepBlue(Slice);
		const bool bLastTrain = BuildLastTrain(Slice);
		const bool bDreamwalker = BuildDreamwalker(Slice);
		const bool bPrimeval = BuildPrimeval(Slice);
		return bReview && bMenu && bHub && bEchoes && bLastSignal && bHouse && bWildEarth && bDeepBlue && bLastTrain && bDreamwalker && bPrimeval;
	}
}
