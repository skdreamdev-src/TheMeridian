#include "MeridianSliceMaps.h"
#include "MeridianGrayboxBuilder.h"
#include "Core/MeridianGameplayTags.h"
#include "Dev/MeridianSliceSpec.h"
#include "Game/MeridianInteractableActor.h"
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
			{ Travel(MeridianTags::World_W02_LastSignal) });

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
		return bMenu && bHub && bEchoes;
	}
}
