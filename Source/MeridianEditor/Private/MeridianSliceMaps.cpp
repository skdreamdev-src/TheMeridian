#include "MeridianSliceMaps.h"
#include "MeridianGrayboxBuilder.h"
#include "Core/MeridianGameplayTags.h"
#include "Dev/MeridianSliceSpec.h"
#include "Game/MeridianInteractableActor.h"
#include "Dive/MeridianDiveActors.h"
#include "Train/MeridianTrainActors.h"
#include "Ecology/MeridianWildlifeActors.h"
#include "House/MeridianHouseActors.h"
#include "Stealth/MeridianNetworkActors.h"
#include "Stealth/MeridianSecurityDetector.h"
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
			{ Objective(S.StationBetween, TEXT("ReviewJournal"), false), Message(TEXT("Journal: the gate symbols match the old survey maps.")) });
		B.Interactable(TEXT("MapTable"), FVector(0, 300, 60), FVector(300, 200, 120), TEXT("Study"), TEXT("Navigation table"),
			{ Message(TEXT("Echoes of the Forgotten: gate stable. Last Signal: no response.")) });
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
			{ Travel(MeridianTags::World_W07_Dreamwalker) });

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
			  Message(TEXT("Memory Vision awakened. Use it at a memory anchor [Q].")) });

		// Flooded Archive: the two-observation Memory Vision puzzle.
		B.Box(TEXT("Archive_Floor"), FVector(4500, 0, 275), FVector(2000, 1200, 50));
		const TCHAR* AnchorText = TEXT("A memory anchor. Use Memory Vision [Q].");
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
			  Message(TEXT("The first Anchor fragment. Return to The Meridian.")) });
		Fragment->bSingleUse = true;
		B.Interactable(TEXT("ReturnGate"), FVector(8200, 500, 450), FVector(60, 300, 300), TEXT("Return"), TEXT("Gate to The Meridian"),
			{ Objective(S.ReturnToMeridian, TEXT("ReturnThroughGate"), false), Travel(MeridianTags::World_W00_Meridian) });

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
				{ Message(TEXT("A network node. Signal Hijack [Q] can take it over for a moment.")) });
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
			  Message(TEXT("The relay wakes. Somewhere, a timetable updates for a line no map shows.")) });
		AMeridianInteractableActor* ReturnGate = B.Interactable(TEXT("W02ReturnGate"), FVector(7450, 0, 200), FVector(60, 400, 400), TEXT("Step through"),
			TEXT("Return gate"), { Objective(S.RouteThatShouldNotExist, TEXT("ReturnThroughGate"), false), Travel(MeridianTags::World_W00_Meridian) });
		(void)ReturnGate;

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
		Presence->MovementCueSound = TSoftObjectPtr<USoundBase>(FSoftObjectPath(TEXT("/Game/Core/Audio/W03/SW_PresenceSteps.SW_PresenceSteps")));
		Presence->MovementCueInterval = 3.0f;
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
			  Message(TEXT("Laid over the old railway survey, the hidden plan becomes a route: coordinates for a line the Last Train once ran.")) });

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
			  Message(TEXT("Suit rated to 40 m. Air for about two minutes, less the deeper you go. Air bells refill it.")) });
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
		FMeridianWildlifeParams RayParams;
		RayParams.Temperament = EMeridianTemperament::Skittish;
		RayParams.AwarenessRadius = 900.0f;
		RayParams.ComfortRadius = 400.0f;
		AMeridianWildlife* Ray = B.Wildlife(TEXT("LanternRay"), FVector(5200, 300, -1420), FVector(150, 150, 30), TEXT("LanternRay"), TEXT("lantern ray"), RayParams);
		Ray->PatrolPoints = { FVector(5200, 300, -1420), FVector(5200, 1000, -1420) };
		Ray->Speed = 90.0f;
		Ray->RetreatPoint = FVector(5800, 1800, -1420);
		Ray->SonarActions = { Objective(S.SilentCity, TEXT("ObserveLanternRay"), false), StartQuest(S.HullOfTheAncients),
			Message(TEXT("It ignores you and glides on, a faint light pulsing along its wings.")) };

		// Pressure canyon (45 m: beyond the suit's rating) and the submersible.
		B.Box(TEXT("Canyon_Floor"), FVector(6500, 0, -4525), FVector(1000, 1500, 50));
		B.Interactable(TEXT("Submersible"), FVector(5400, -650, -1400), FVector(300, 200, 200), TEXT("Board"), TEXT("Submersible"),
			{ Objective(S.HullOfTheAncients, TEXT("RideTheSubmersible")), MovePlayer(FVector(7450, 0, -4900), 0.0f),
			  Message(TEXT("The submersible's lamps sweep the canyon walls as it sinks: forty, sixty, eighty metres. It docks at the observatory airlock.")) });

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
			TEXT("Lever: Ruined Station"), { Objective(S.Passengers, TEXT("DepartYard")), MovePlayer(StationPlatform, 0.0f),
				Message(TEXT("The train eases out through the snow pass. Frost climbs the windows, but the heaters hold.")) });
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

		return B.Save();
	}

	/** Title backdrop: a dormant gate seen across the concourse floor. The menu itself is Slate (UMeridianMenuSubsystem). */
	bool BuildMainMenu()
	{
		FMeridianGrayboxBuilder B(UMeridianFrontEndSubsystem::MainMenuMap, -1000.0f);
		B.Lighting();
		B.GetWorld()->GetWorldSettings()->DefaultGameMode = AMeridianMenuGameMode::StaticClass();
		B.Box(TEXT("Menu_Floor"), FVector(0, 0, -25), FVector(3000, 3000, 50));
		B.Box(TEXT("Menu_GateLeft"), FVector(-500, 1200, 400), FVector(150, 150, 800));
		B.Box(TEXT("Menu_GateRight"), FVector(500, 1200, 400), FVector(150, 150, 800));
		B.Box(TEXT("Menu_GateLintel"), FVector(0, 1200, 860), FVector(1150, 150, 120));
		B.Box(TEXT("Menu_BackWall"), FVector(0, 1800, 500), FVector(3000, 100, 1000));
		B.Arrival(FVector(0, -700, 260), 90.0f, FGameplayTag()); // spectator camera start
		return B.Save();
	}
}

namespace MeridianSliceMaps
{
	bool Build(const FMeridianSliceContent& Slice)
	{
		const bool bMenu = BuildMainMenu();
		const bool bHub = BuildHub(Slice);
		const bool bEchoes = BuildEchoes(Slice);
		const bool bLastSignal = BuildLastSignal(Slice);
		const bool bHouse = BuildHouse(Slice);
		const bool bWildEarth = BuildWildEarth(Slice);
		const bool bDeepBlue = BuildDeepBlue(Slice);
		const bool bLastTrain = BuildLastTrain(Slice);
		return bMenu && bHub && bEchoes && bLastSignal && bHouse && bWildEarth && bDeepBlue && bLastTrain;
	}
}
