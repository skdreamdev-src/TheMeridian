#include "MeridianSliceMaps.h"
#include "MeridianGrayboxBuilder.h"
#include "Core/MeridianGameplayTags.h"
#include "Dev/MeridianSliceSpec.h"
#include "Game/MeridianInteractableActor.h"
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
			{ Travel(MeridianTags::World_W03_House) });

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
		return bMenu && bHub && bEchoes && bLastSignal;
	}
}
