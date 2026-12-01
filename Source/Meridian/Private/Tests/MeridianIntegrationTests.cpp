#include "Tests/MeridianSliceFixture.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Ability/MeridianAbilityTypes.h"
#include "Audio/MeridianAudioSubsystem.h"
#include "Game/MeridianFeedbackSubsystem.h"
#include "Game/MeridianGameplayActions.h"
#include "Game/MeridianFrontEndSubsystem.h"
#include "UI/MeridianMenuSubsystem.h"
#include "Dialogue/MeridianDialogueTypes.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Quest/MeridianQuestSubsystem.h"
#include "Save/MeridianSaveCodec.h"
#include "Save/MeridianSaveSubsystem.h"
#include "World/MeridianTravelSubsystem.h"
#include "World/MeridianWorldStateSubsystem.h"

namespace MeridianIntegrationTest
{
	/**
	 * A real UGameInstance (standalone world context + every game-instance subsystem), created and torn
	 * down inside one test so no engine tick ever sees it.
	 */
	class FTestGameInstance
	{
	public:
		FTestGameInstance()
		{
			Instance = NewObject<UGameInstance>(GEngine);
			Instance->AddToRoot();
			Instance->InitializeStandalone();
			World = Instance->GetWorld();
		}

		~FTestGameInstance()
		{
			Instance->Shutdown();
			if (World)
			{
				if (FWorldContext* Context = GEngine->GetWorldContextFromWorld(World))
				{
					Context->TravelURL.Empty(); // drop any travel the test requested; it must never run
				}
				GEngine->DestroyWorldContext(World);
				World->DestroyWorld(false);
			}
			Instance->RemoveFromRoot();
		}

		template <typename T>
		T* Get() const { return Instance->GetSubsystem<T>(); }

		UWorld* GetWorld() const { return World; }

	private:
		UGameInstance* Instance = nullptr;
		UWorld* World = nullptr;
	};

	/** Completes every required objective of a quest in authored order. */
	bool CompleteRequired(FAutomationTestBase& Test, UMeridianQuestSubsystem& Quests, UMeridianQuestDefinition& Quest)
	{
		for (const FMeridianQuestStageDef& Stage : Quest.Stages)
		{
			for (const FMeridianObjectiveDef& Objective : Stage.Objectives)
			{
				if (Objective.bOptional)
				{
					continue;
				}
				const FString What = FString::Printf(TEXT("%s.%s"), *Quest.QuestId.ToString(), *Objective.ObjectiveId.ToString());
				if (!MeridianTest::ExpectResult(Test, *What, Quests.CompleteObjective(&Quest, Objective.ObjectiveId), EMeridianReason::None))
				{
					return false;
				}
			}
		}
		return Quests.GetQuestState(Quest.QuestId) == EMeridianQuestState::Completed;
	}
}

/**
 * Echoes vertical slice, logic level, inside real game instances:
 * new profile -> prologue -> Keeper dialogue -> portal request/failure/recovery -> chapter 1 quests with
 * Memory Vision -> finale effects -> save -> load into a fresh game instance -> everything persists.
 * (Test Plan #2, #4 (state part), #5, #6, #7 (state part), #8, #9.) Map loading/arrival needs real maps (M1.10).
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMeridianEchoesSlicePlaythroughTest, "Meridian.Integration.EchoesSlicePlaythrough", MERIDIAN_TEST_FLAGS)
bool FMeridianEchoesSlicePlaythroughTest::RunTest(const FString& Parameters)
{
	using namespace MeridianTest;
	using namespace MeridianIntegrationTest;
	const FString ProfileId = TEXT("AutoTest_EchoesSlice");
	const FMeridianWorldStateRegistry& Registry = FMeridianWorldStateRegistry::Project();
	FMeridianSliceFixture Slice;
	UMeridianSaveSubsystem::DeleteProfileSlots(ProfileId);

	// Every refusal below is logged as a warning by design; declare them so unexpected warnings still show.
	AddExpectedMessage(TEXT("SaveBlockedDuringTravel"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 1);
	AddExpectedMessage(TEXT("TravelAlreadyInProgress"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 1);
	AddExpectedMessage(TEXT("TravelLoadFailed"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 1);
	AddExpectedMessage(TEXT("QuestPrerequisitesNotMet"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 1);
	// Engine-side message for the simulated load failure.
	AddExpectedMessagePlain(TEXT("BroadcastTravelFailure Travel failed"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 1);

	FMeridianSaveData SavedCopy;
	{
		FTestGameInstance Game;
		UMeridianSaveSubsystem* Save = Game.Get<UMeridianSaveSubsystem>();
		UMeridianQuestSubsystem* Quests = Game.Get<UMeridianQuestSubsystem>();
		UMeridianTravelSubsystem* Travel = Game.Get<UMeridianTravelSubsystem>();
		UMeridianWorldStateSubsystem* WorldState = Game.Get<UMeridianWorldStateSubsystem>();
		if (!TestTrue(TEXT("all Meridian subsystems exist in a real game instance"), Save && Quests && Travel && WorldState))
		{
			return false;
		}

		// New game (Test Plan #2).
		ExpectResult(*this, TEXT("new profile"), Save->StartNewProfile(ProfileId), EMeridianReason::None);
		FMeridianSaveData* Profile = Save->GetActiveProfile();
		TestTrue(TEXT("starts in The Meridian"), Profile->Player.CurrentWorldId == MeridianTags::World_W00_Meridian);
		// World definitions come from the generated assets via the Asset Manager; the in-memory spec is
		// only a fallback for a checkout without generated content.
		for (UMeridianWorldDefinition* World : { Slice.Hub, Slice.Echoes, Slice.LastSignal })
		{
			if (Travel->FindWorldDefinition(World->WorldId))
			{
				AddInfo(FString::Printf(TEXT("%s discovered through the Asset Manager"), *World->WorldId.ToString()));
			}
			else
			{
				ExpectResult(*this, TEXT("register fallback world"), Travel->RegisterWorldDefinition(World), EMeridianReason::None);
			}
		}

		// Prologue; the optional journal objective is skipped, not lost.
		ExpectResult(*this, TEXT("chapter 1 locked behind the prologue"), Quests->StartQuest(Slice.RootsThroughStone), EMeridianReason::QuestPrerequisitesNotMet);
		ExpectResult(*this, TEXT("start prologue"), Quests->StartQuest(Slice.StationBetween), EMeridianReason::None);
		TestTrue(TEXT("prologue completed"), CompleteRequired(*this, *Quests, *Slice.StationBetween));
		TestTrue(TEXT("optional journal objective skipped"),
			Quests->GetObjectiveState(Slice.StationBetween->QuestId, TEXT("ReviewJournal")) == EMeridianObjectiveState::Skipped);

		// Station Keeper conversation (Test Plan #9): consequences land in the live profile.
		FMeridianDialogueSession Talk;
		MeridianDialogue::Start(Talk, *Slice.KeeperIntro);
		MeridianDialogue::Advance(Talk, *Slice.KeeperIntro);
		ExpectResult(*this, TEXT("ask about the gates"), MeridianDialogue::Choose(Talk, *Slice.KeeperIntro, TEXT("AskGates"), *Profile, Registry), EMeridianReason::None);

		// Portal: request, refuse saving and duplicates mid-travel, then a load failure restores a safe state (Test Plan #4).
		ExpectResult(*this, TEXT("echoes gate usable"), Travel->CanTravel(MeridianTags::World_W01_Echoes), EMeridianReason::None);
		ExpectResult(*this, TEXT("last signal gate visibly locked"), Travel->CanTravel(MeridianTags::World_W02_LastSignal), EMeridianReason::WorldLocked);
		ExpectResult(*this, TEXT("request travel"), Travel->RequestTravel(MeridianTags::World_W01_Echoes, FGameplayTag()), EMeridianReason::None);
		TestTrue(TEXT("travel in progress"), Travel->IsTravelInProgress());
		ExpectResult(*this, TEXT("no saving mid-travel"), Save->SaveActiveProfile(), EMeridianReason::SaveBlockedDuringTravel);
		ExpectResult(*this, TEXT("no duplicate request"), Travel->RequestTravel(MeridianTags::World_W01_Echoes, FGameplayTag()), EMeridianReason::TravelAlreadyInProgress);
		GEngine->BroadcastTravelFailure(Game.GetWorld(), ETravelFailure::PackageMissing, TEXT("automation: map not built yet"));
		TestFalse(TEXT("travel failure ends the transition"), Travel->IsTravelInProgress());
		TestTrue(TEXT("player still safely in the hub"), Profile->Player.CurrentWorldId == MeridianTags::World_W00_Meridian);
		ExpectResult(*this, TEXT("saving allowed again"), MeridianSave::Validate(*Profile), EMeridianReason::None);

		// Map loading needs real maps (M1.10); stand in for a completed arrival.
		Profile->Player.CurrentWorldId = MeridianTags::World_W01_Echoes;
		Profile->Player.ArrivalPointId = MeridianTags::Arrival_W01_CanopyApproach;

		// 1.1 teaches Memory Vision.
		ExpectResult(*this, TEXT("start 1.1"), Quests->StartQuest(Slice.RootsThroughStone), EMeridianReason::None);
		TestTrue(TEXT("1.1 completed"), CompleteRequired(*this, *Quests, *Slice.RootsThroughStone));
		TestTrue(TEXT("Memory Vision unlocked"), Profile->Player.UnlockedAbilities.HasTagExact(MeridianTags::Ability_MemoryVision));

		// 1.2: two Memory Vision observations at anchors (Test Plan #8 in context).
		ExpectResult(*this, TEXT("start 1.2"), Quests->StartQuest(Slice.FloodedArchive), EMeridianReason::None);
		FMeridianAbilityRuntime Vision = MeridianAbility::MakeInitial(*Slice.MemoryVision);
		FMeridianAbilityContext AtAnchor;
		AtAnchor.bUnlocked = Profile->Player.UnlockedAbilities.HasTagExact(MeridianTags::Ability_MemoryVision);
		AtAnchor.CurrentWorldId = Profile->Player.CurrentWorldId;
		AtAnchor.bHasTarget = true;
		AtAnchor.TargetTags.AddTag(MeridianTags::AbilityTarget_MemoryAnchor);
		FMeridianAbilityContext AtWall = AtAnchor;
		AtWall.TargetTags.Reset();
		ExpectResult(*this, TEXT("vision at a plain wall gives feedback, costs nothing"), MeridianAbility::Activate(Vision, *Slice.MemoryVision, 100.0, AtWall), EMeridianReason::AbilityInvalidTarget);
		ExpectResult(*this, TEXT("first observation"), MeridianAbility::Activate(Vision, *Slice.MemoryVision, 101.0, AtAnchor), EMeridianReason::None);
		ExpectResult(*this, TEXT("objective after first vision"), Quests->CompleteObjective(Slice.FloodedArchive, TEXT("ObserveSealingMemory")), EMeridianReason::None);
		MeridianAbility::Update(Vision, *Slice.MemoryVision, 110.0);
		ExpectResult(*this, TEXT("second observation"), MeridianAbility::Activate(Vision, *Slice.MemoryVision, 110.0, AtAnchor), EMeridianReason::None);
		ExpectResult(*this, TEXT("objective after second vision"), Quests->CompleteObjective(Slice.FloodedArchive, TEXT("ObserveWaterLevelMemory")), EMeridianReason::None);
		ExpectResult(*this, TEXT("open the seal"), Quests->CompleteObjective(Slice.FloodedArchive, TEXT("OpenArchiveSeal")), EMeridianReason::None);
		TestTrue(TEXT("archive evidence recorded"), Profile->Journal.EvidenceIds.Contains(FName(TEXT("Evidence.W01.ArchiveSequence"))));

		// Side quest, 1.3 and 1.4.
		ExpectResult(*this, TEXT("start side quest"), Quests->StartQuest(Slice.MissingSurveyNotes), EMeridianReason::None);
		TestTrue(TEXT("side quest completed"), CompleteRequired(*this, *Quests, *Slice.MissingSurveyNotes));
		ExpectResult(*this, TEXT("start 1.3"), Quests->StartQuest(Slice.ObservatoryBelow), EMeridianReason::None);
		TestTrue(TEXT("1.3 completed"), CompleteRequired(*this, *Quests, *Slice.ObservatoryBelow));
		ExpectResult(*this, TEXT("start 1.4"), Quests->StartQuest(Slice.ReturnToMeridian), EMeridianReason::None);
		TestTrue(TEXT("1.4 completed"), CompleteRequired(*this, *Quests, *Slice.ReturnToMeridian));

		// Finale consequences (Test Plan #7, state part).
		bool bRestored = false;
		ExpectResult(*this, TEXT("read anchor state through the subsystem"), WorldState->GetBool(TEXT("Anchor_Echoes_Restored"), bRestored), EMeridianReason::None);
		TestTrue(TEXT("Echoes Anchor restored"), bRestored);
		TestTrue(TEXT("archive wing open"), Profile->Hub.UnlockedRoomIds.Contains(FName(TEXT("Hub.ArchiveWing"))));
		TestTrue(TEXT("Last Signal gate unlocked"), Profile->WorldProgress.UnlockedWorldIds.HasTagExact(MeridianTags::World_W02_LastSignal));
		TestEqual(TEXT("anchor fragment carried"), MeridianInventory::GetQuantity(Profile->Player.Inventory.Carried, TEXT("Item.AnchorFragment.W01")), 1);

		// Back in the hub, the Keeper has something new to say.
		Profile->Player.CurrentWorldId = MeridianTags::World_W00_Meridian;
		Profile->Player.ArrivalPointId = MeridianTags::Arrival_Hub_Main;
		MeridianDialogue::Start(Talk, *Slice.KeeperIntro);
		MeridianDialogue::Advance(Talk, *Slice.KeeperIntro);
		TestTrue(TEXT("archive topic now offered"),
			MeridianDialogue::GetAvailableChoices(Talk, *Slice.KeeperIntro, *Profile, Registry).Contains(FName(TEXT("AskArchive"))));
		ExpectResult(*this, TEXT("ask about the archive"), MeridianDialogue::Choose(Talk, *Slice.KeeperIntro, TEXT("AskArchive"), *Profile, Registry), EMeridianReason::None);

		ExpectResult(*this, TEXT("save at the hub"), Save->SaveActiveProfile(), EMeridianReason::None);
		SavedCopy = *Profile;
	}

	// A fresh game instance (new session) loads everything back (Test Plan #5, #6).
	{
		FTestGameInstance Game;
		UMeridianSaveSubsystem* Save = Game.Get<UMeridianSaveSubsystem>();
		UMeridianQuestSubsystem* Quests = Game.Get<UMeridianQuestSubsystem>();
		UMeridianWorldStateSubsystem* WorldState = Game.Get<UMeridianWorldStateSubsystem>();
		bool bFromBackup = true;
		ExpectResult(*this, TEXT("load in a new session"), Save->LoadProfile(ProfileId, bFromBackup), EMeridianReason::None);
		TestFalse(TEXT("primary slot used"), bFromBackup);
		const FMeridianSaveData* Loaded = Save->GetActiveProfile();
		if (TestNotNull(TEXT("profile active"), Loaded))
		{
			TestTrue(TEXT("loaded profile equals the saved one, field for field"), MeridianSave::AreEquivalent(SavedCopy, *Loaded));
			TestTrue(TEXT("finale quest completed after load"), Quests->GetQuestState(Slice.ReturnToMeridian->QuestId) == EMeridianQuestState::Completed);
			TestTrue(TEXT("skipped optional objective persists"),
				Quests->GetObjectiveState(Slice.StationBetween->QuestId, TEXT("ReviewJournal")) == EMeridianObjectiveState::Skipped);
			bool bRestored = false;
			WorldState->GetBool(TEXT("Anchor_Echoes_Restored"), bRestored);
			TestTrue(TEXT("world state persists"), bRestored);
			TestEqual(TEXT("side reward persists"), MeridianInventory::GetQuantity(Loaded->Player.Inventory.Carried, TEXT("Item.SurveyNotes.W01")), 1);
			const FName* Topic = Loaded->Narrative.ChoiceFlags.Find(TEXT("Choice.W00.KeeperFirstTopic"));
			TestTrue(TEXT("dialogue choice persists"), Topic && *Topic == FName(TEXT("Gates")));
			TestTrue(TEXT("dialogue evidence persists"), Loaded->Journal.EvidenceIds.Contains(FName(TEXT("Evidence.W00.KeeperArchiveAccount"))));
		}
	}

	UMeridianSaveSubsystem::DeleteProfileSlots(ProfileId);
	return true;
}

/**
 * World audio inside a real game instance (decision 0004): world states, the shared theme surviving a world
 * change without restarting, refusing unknown worlds, interface cues from feedback kinds, cue de-duplication.
 * Runs headless with -nosound, so it checks the logical mix; the autoplay checks real audio components.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMeridianWorldAudioTest, "Meridian.Integration.WorldAudio", MERIDIAN_TEST_FLAGS)
bool FMeridianWorldAudioTest::RunTest(const FString& Parameters)
{
	using namespace MeridianTest;
	using namespace MeridianIntegrationTest;
	FMeridianSliceFixture Slice;
	const FString ProfileId = TEXT("AutoTest_WorldAudio");
	UMeridianSaveSubsystem::DeleteProfileSlots(ProfileId);

	FTestGameInstance Game;
	UMeridianAudioSubsystem* Audio = Game.Get<UMeridianAudioSubsystem>();
	UMeridianFeedbackSubsystem* Feedback = Game.Get<UMeridianFeedbackSubsystem>();
	if (!TestTrue(TEXT("audio and feedback subsystems exist"), Audio && Feedback))
	{
		return false;
	}
	ExpectResult(*this, TEXT("new profile"), Game.Get<UMeridianSaveSubsystem>()->StartNewProfile(ProfileId), EMeridianReason::None);
	for (UMeridianAudioStateDefinition* State : { Slice.HubAudio, Slice.EchoesAudio })
	{
		if (!Audio->FindAudioState(State->AudioStateId))
		{
			ExpectResult(*this, TEXT("register fallback audio state"), Audio->RegisterAudioState(State), EMeridianReason::None);
		}
	}

	auto Layer = [Audio](const TCHAR* LayerId, FMeridianAudioLayerStatus& Out)
	{
		for (const FMeridianAudioLayerStatus& Status : Audio->GetLayerStatus())
		{
			if (Status.LayerId == FName(LayerId))
			{
				Out = Status;
				return true;
			}
		}
		return false;
	};

	ExpectResult(*this, TEXT("a world without an audio state is refused"), Audio->EnterWorld(FGameplayTag()), EMeridianReason::AudioStateUnknown);
	ExpectResult(*this, TEXT("unknown state id"), Audio->SetAudioState(TEXT("Audio.Nowhere")), EMeridianReason::AudioStateUnknown);

	ExpectResult(*this, TEXT("enter the hub"), Audio->EnterWorld(MeridianTags::World_W00_Meridian), EMeridianReason::None);
	TestEqual(TEXT("hub state current"), Audio->GetCurrentStateId(), FName(TEXT("Audio.W00.Concourse")));
	Audio->Tick(0.0f);
	FMeridianAudioLayerStatus Theme, Bed, Canopy;
	TestTrue(TEXT("hub bed in the mix"), Layer(TEXT("Bed"), Bed));
	if (!TestTrue(TEXT("theme in the mix"), Layer(TEXT("Theme"), Theme)))
	{
		return false;
	}
	const int32 ThemeSerial = Theme.PlaybackSerial;

	ExpectResult(*this, TEXT("re-entering the same world"), Audio->EnterWorld(MeridianTags::World_W00_Meridian), EMeridianReason::None);
	ExpectResult(*this, TEXT("travel to Echoes"), Audio->EnterWorld(MeridianTags::World_W01_Echoes), EMeridianReason::None);
	TestEqual(TEXT("Echoes state current"), Audio->GetCurrentStateId(), FName(TEXT("Audio.W01.CanopyApproach")));
	Audio->Tick(0.0f);
	TestTrue(TEXT("canopy bed joins the mix"), Layer(TEXT("Canopy"), Canopy));
	TestTrue(TEXT("hub bed is still fading out, not cut"), Layer(TEXT("Bed"), Bed));
	TestTrue(TEXT("theme still in the mix"), Layer(TEXT("Theme"), Theme));
	TestEqual(TEXT("the shared theme did not restart"), Theme.PlaybackSerial, ThemeSerial);
	TestNotEqual(TEXT("the canopy bed is a new playback"), Canopy.PlaybackSerial, ThemeSerial);
	if (!Audio->HasAudioDevice())
	{
		AddInfo(TEXT("No audio device (-nosound): logical mix checked; the autoplay checks real audio components."));
	}

	const int32 CuesBefore = Audio->GetOneShotHistory().Num();
	Feedback->PushMessage(FText::FromString(TEXT("Not yet.")), EMeridianFeedbackKind::Refusal);
	Feedback->PushMessage(FText::FromString(TEXT("Done.")), EMeridianFeedbackKind::Positive);
	Feedback->PushMessage(FText::FromString(TEXT("Also done.")), EMeridianFeedbackKind::Positive); // same instant: one cue
	Feedback->PushMessage(FText::FromString(TEXT("Just information.")), EMeridianFeedbackKind::Info);
	const TArray<FName>& Cues = Audio->GetOneShotHistory();
	TestEqual(TEXT("refusal + one positive cue (info is silent, duplicates merge)"), Cues.Num() - CuesBefore, 2);
	TestTrue(TEXT("refusal cue"), Cues.Contains(FName(TEXT("SW_UI_Refuse"))));
	TestTrue(TEXT("positive cue"), Cues.Contains(FName(TEXT("SW_UI_Positive"))));

	// Security alert variant, on the real Last Signal states (the fixture's copies if no assets are built): the world
	// default is chosen on entry, never the variant; the variant swaps in while alerted and the shared rain keeps playing.
	for (UMeridianAudioStateDefinition* State : { Slice.LastSignalAudio, Slice.LastSignalAlertAudio })
	{
		if (!Audio->FindAudioState(State->AudioStateId))
		{
			ExpectResult(*this, TEXT("register fallback Last Signal state"), Audio->RegisterAudioState(State), EMeridianReason::None);
		}
	}
	const UMeridianAudioStateDefinition* Calm = Audio->FindWorldAudioState(MeridianTags::World_W02_LastSignal);
	TestTrue(TEXT("the world default is chosen, not the alphabetically first variant (Alert < TransitUnderpass)"),
		Calm && Calm->AudioStateId == FName(TEXT("Audio.W02.TransitUnderpass")));
	ExpectResult(*this, TEXT("enter Last Signal"), Audio->EnterWorld(MeridianTags::World_W02_LastSignal), EMeridianReason::None);
	Audio->Tick(0.0f);
	FMeridianAudioLayerStatus Rain;
	TestTrue(TEXT("rain in the mix"), Layer(TEXT("Rain"), Rain));
	const int32 RainSerial = Rain.PlaybackSerial;
	Audio->SetSecurityAlert(true);
	TestEqual(TEXT("alert variant while detected"), Audio->GetCurrentStateId(), FName(TEXT("Audio.W02.Alert")));
	Audio->Tick(0.0f);
	FMeridianAudioLayerStatus Tension;
	TestTrue(TEXT("tension layer joins"), Layer(TEXT("Tension"), Tension));
	TestTrue(TEXT("rain still playing"), Layer(TEXT("Rain"), Rain));
	TestEqual(TEXT("rain did not restart"), Rain.PlaybackSerial, RainSerial);
	Audio->SetSecurityAlert(false);
	TestEqual(TEXT("calm state returns after the escape"), Audio->GetCurrentStateId(), FName(TEXT("Audio.W02.TransitUnderpass")));
	Audio->SetSecurityAlert(true);
	ExpectResult(*this, TEXT("entering another world"), Audio->EnterWorld(MeridianTags::World_W00_Meridian), EMeridianReason::None);
	TestFalse(TEXT("a new world starts calm"), Audio->IsSecurityAlert());

	Audio->StopWorldAudio();
	TestTrue(TEXT("stopping clears the current state"), Audio->GetCurrentStateId().IsNone());

	UMeridianSaveSubsystem::DeleteProfileSlots(ProfileId);
	return true;
}

/**
 * Front-end flow and menu state inside real game instances (no map is opened): pending settings become the
 * new profile's settings, a new game never replaces a save without confirmation, Continue finds the save in
 * a fresh session, settings are clamped, and the menu screens step back correctly.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMeridianFrontEndFlowTest, "Meridian.Integration.FrontEndFlow", MERIDIAN_TEST_FLAGS)
bool FMeridianFrontEndFlowTest::RunTest(const FString& Parameters)
{
	using namespace MeridianTest;
	using namespace MeridianIntegrationTest;
	const FString SlotName = TEXT("AutoTest_FrontEnd");
	const FString ProfileId = SlotName + TEXT("1"); // slot 1
	UMeridianSaveSubsystem::DeleteProfileSlots(ProfileId);

	{
		FTestGameInstance Game;
		UMeridianFrontEndSubsystem* FrontEnd = Game.Get<UMeridianFrontEndSubsystem>();
		UMeridianMenuSubsystem* Menu = Game.Get<UMeridianMenuSubsystem>();
		if (!TestTrue(TEXT("front end and menu subsystems exist"), FrontEnd && Menu))
		{
			return false;
		}
		FrontEnd->SetSlotNameForTesting(SlotName);
		FText Summary;
		TestFalse(TEXT("no save yet: Continue unavailable"), FrontEnd->GetContinueInfo(Summary));
		TestFalse(TEXT("no save files yet"), FrontEnd->HasSaveFiles());

		// Settings chosen in the main menu before any profile exists.
		FMeridianSettingsData Pending = FrontEnd->GetSettings();
		Pending.Accessibility.TextScale = 1.5f;
		Pending.Audio.MusicVolume = 2.0f; // out of range: clamped
		ExpectResult(*this, TEXT("apply pending settings"), FrontEnd->ApplySettings(Pending, true), EMeridianReason::None);
		TestEqual(TEXT("pending settings kept"), FrontEnd->GetSettings().Accessibility.TextScale, 1.5f);
		TestEqual(TEXT("volumes clamped to 1"), FrontEnd->GetSettings().Audio.MusicVolume, 1.0f);

		ExpectResult(*this, TEXT("new game without an existing save needs no confirmation"), FrontEnd->PrepareNewGame(false), EMeridianReason::None);
		const FMeridianSaveData* Profile = Game.Get<UMeridianSaveSubsystem>()->GetActiveProfile();
		TestTrue(TEXT("the new profile took the pending settings"), Profile && FMath::IsNearlyEqual(Profile->Settings.Accessibility.TextScale, 1.5f));
		TestTrue(TEXT("the new game was saved"), FrontEnd->HasSaveFiles());
		ExpectResult(*this, TEXT("a second new game needs confirmation"), FrontEnd->PrepareNewGame(false), EMeridianReason::ConfirmationRequired);
		TestTrue(TEXT("Continue now offered"), FrontEnd->GetContinueInfo(Summary));
		TestFalse(TEXT("Continue has a summary"), Summary.IsEmpty());

		// Menu screens (logical; there is no viewport here).
		Menu->ShowMainMenu();
		TestEqual(TEXT("main menu"), Menu->GetScreen(), EMeridianMenuScreen::Main);
		Menu->TogglePauseMenu();
		TestEqual(TEXT("pause cannot open over the main menu"), Menu->GetScreen(), EMeridianMenuScreen::Main);
		Menu->ChooseNewGame(false);
		TestEqual(TEXT("New Game over a save asks first"), Menu->GetScreen(), EMeridianMenuScreen::ConfirmNewGame);
		Menu->GoBack();
		TestEqual(TEXT("cancel returns to the main menu"), Menu->GetScreen(), EMeridianMenuScreen::Main);
		Menu->ShowSettings();
		Menu->GoBack();
		TestEqual(TEXT("settings return to the main menu"), Menu->GetScreen(), EMeridianMenuScreen::Main);

		Menu->CloseMenus();
		TestEqual(TEXT("the main menu cannot be closed"), Menu->GetScreen(), EMeridianMenuScreen::Main);
		Menu->ShowPauseMenu();
		TestEqual(TEXT("still the main menu"), Menu->GetScreen(), EMeridianMenuScreen::Main);
	}

	{
		FTestGameInstance Game;
		UMeridianFrontEndSubsystem* FrontEnd = Game.Get<UMeridianFrontEndSubsystem>();
		UMeridianMenuSubsystem* Menu = Game.Get<UMeridianMenuSubsystem>();
		FrontEnd->SetSlotNameForTesting(SlotName);
		bool bFromBackup = true;
		ExpectResult(*this, TEXT("continue in a fresh session"), FrontEnd->PrepareContinue(bFromBackup), EMeridianReason::None);
		TestFalse(TEXT("primary save used"), bFromBackup);
		TestEqual(TEXT("settings persisted with the profile"), FrontEnd->GetSettings().Accessibility.TextScale, 1.5f);

		// In-game menus (pausing itself needs a player controller; the autoplay checks it in the real game).
		Menu->TogglePauseMenu();
		TestEqual(TEXT("pause menu"), Menu->GetScreen(), EMeridianMenuScreen::Pause);
		Menu->ShowSettings();
		TestEqual(TEXT("settings"), Menu->GetScreen(), EMeridianMenuScreen::Settings);
		Menu->GoBack();
		TestEqual(TEXT("settings return to pause"), Menu->GetScreen(), EMeridianMenuScreen::Pause);
		Menu->ChooseReturnToMenu(false);
		TestEqual(TEXT("returning to the menu asks first"), Menu->GetScreen(), EMeridianMenuScreen::ConfirmReturnToMenu);
		Menu->GoBack();
		TestEqual(TEXT("cancel returns to pause"), Menu->GetScreen(), EMeridianMenuScreen::Pause);
		Menu->TogglePauseMenu();
		TestEqual(TEXT("toggle resumes"), Menu->GetScreen(), EMeridianMenuScreen::None);
	}

	UMeridianSaveSubsystem::DeleteProfileSlots(ProfileId);
	return true;
}

/**
 * Save slots (decision 0015): three slots, each its own profile. Continue picks the most recent readable save
 * and skips a damaged one, which is listed as unreadable and left untouched. A new game in an empty slot needs
 * no confirmation and never touches the other slots; a filled slot asks first. Deleting asks first, and
 * deleting the profile in memory closes it so nothing writes it back. The main menu at launch takes the
 * latest save's settings.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMeridianSaveSlotsTest, "Meridian.Integration.SaveSlots", MERIDIAN_TEST_FLAGS)
bool FMeridianSaveSlotsTest::RunTest(const FString& Parameters)
{
	using namespace MeridianTest;
	using namespace MeridianIntegrationTest;
	const FString Name = TEXT("AutoTest_Slots");
	auto Clean = [&Name]()
	{
		for (int32 Number = 1; Number <= UMeridianFrontEndSubsystem::SlotCount; ++Number)
		{
			UMeridianSaveSubsystem::DeleteProfileSlots(Name + FString::FromInt(Number));
		}
	};
	Clean();
	{
		FTestGameInstance Game;
		UMeridianFrontEndSubsystem* FrontEnd = Game.Get<UMeridianFrontEndSubsystem>();
		UMeridianMenuSubsystem* Menu = Game.Get<UMeridianMenuSubsystem>();
		UMeridianSaveSubsystem* Save = Game.Get<UMeridianSaveSubsystem>();
		FrontEnd->SetSlotNameForTesting(Name);
		TestEqual(TEXT("three slots"), FrontEnd->GetSlots().Num(), 3);
		TestEqual(TEXT("slot 2's profile"), FrontEnd->GetSlotProfileId(1), Name + TEXT("2"));
		TestEqual(TEXT("no save: no latest slot"), FrontEnd->FindLatestSlot(), static_cast<int32>(INDEX_NONE));
		TestFalse(TEXT("no save: Load Game not offered"), FrontEnd->HasAnySaveFiles());
		ExpectResult(*this, TEXT("there is no slot 4"), FrontEnd->SelectSlot(3), EMeridianReason::InvalidArgument);

		// Two saves written straight to disk with known times: slot 3 older, slot 2 newer.
		FMeridianSaveData Older = MeridianSave::MakeNewProfile(Name + TEXT("3"));
		Older.LastSavedUtc = FDateTime(2026, 11, 1);
		Older.Settings.Accessibility.TextScale = 1.75f;
		FMeridianSaveData Newer = MeridianSave::MakeNewProfile(Name + TEXT("2"));
		Newer.LastSavedUtc = FDateTime(2026, 11, 20);
		Newer.Settings.Accessibility.TextScale = 1.5f;
		ExpectResult(*this, TEXT("write slot 3"), UMeridianSaveSubsystem::WriteProfileToSlots(Older), EMeridianReason::None);
		ExpectResult(*this, TEXT("write slot 2"), UMeridianSaveSubsystem::WriteProfileToSlots(Newer), EMeridianReason::None);
		TestEqual(TEXT("Continue picks the most recent save"), FrontEnd->FindLatestSlot(), 1);
		FText Summary;
		TestTrue(TEXT("Continue offered"), FrontEnd->GetContinueInfo(Summary));
		TestTrue(TEXT("the summary names the slot"), Summary.ToString().StartsWith(TEXT("Slot 2")));
		TestTrue(TEXT("an empty slot says so"), FrontEnd->GetSlotInfo(0).Summary.ToString().Contains(TEXT("Empty")));
		TestTrue(TEXT("Load Game offered"), FrontEnd->HasAnySaveFiles());

		// The main menu at launch uses the latest save's settings.
		FrontEnd->PrepareMainMenu();
		TestEqual(TEXT("launch settings come from the latest save"), FrontEnd->GetSettings().Accessibility.TextScale, 1.5f);

		// Damage slot 2 (primary and backup): listed as unreadable, skipped by Continue, never changed.
		TArray<uint8> Junk;
		Junk.Init(0x5A, 64);
		UGameplayStatics::SaveDataToSlot(Junk, MeridianSave::GetPrimarySlotName(Name + TEXT("2")), 0);
		UGameplayStatics::SaveDataToSlot(Junk, MeridianSave::GetBackupSlotName(Name + TEXT("2")), 0);
		const FMeridianSaveSlotInfo Damaged = FrontEnd->GetSlotInfo(1);
		TestTrue(TEXT("the damaged slot still has files"), Damaged.bHasFiles);
		TestFalse(TEXT("the damaged slot cannot be read"), Damaged.bReadable);
		TestTrue(TEXT("and says so"), Damaged.Summary.ToString().Contains(TEXT("could not be read")));
		TestEqual(TEXT("Continue skips the damaged slot"), FrontEnd->FindLatestSlot(), 2);
		ExpectResult(*this, TEXT("select slot 3"), FrontEnd->SelectSlot(2), EMeridianReason::None);
		TestFalse(TEXT("loading the damaged slot fails"), FrontEnd->LoadGame(1).IsOk());
		TestEqual(TEXT("a failed load keeps the selection"), FrontEnd->GetSelectedSlot(), 2);
		TestFalse(TEXT("and loads nothing"), Save->HasActiveProfile());
		TArray<uint8> After;
		UGameplayStatics::LoadDataFromSlot(After, MeridianSave::GetPrimarySlotName(Name + TEXT("2")), 0);
		TestTrue(TEXT("the damaged save was not changed"), After == Junk);

		// A new game in empty slot 1 needs no confirmation and leaves slot 3 alone.
		ExpectResult(*this, TEXT("select slot 1"), FrontEnd->SelectSlot(0), EMeridianReason::None);
		ExpectResult(*this, TEXT("new game in an empty slot"), FrontEnd->PrepareNewGame(false), EMeridianReason::None);
		TestTrue(TEXT("the new game is slot 1's profile"), Save->HasActiveProfile() && Save->GetActiveProfile()->ProfileId == Name + TEXT("1"));
		TestEqual(TEXT("it took the menu's settings"), Save->HasActiveProfile() ? Save->GetActiveProfile()->Settings.Accessibility.TextScale : 0.0f, 1.5f);
		TestEqual(TEXT("slot 3 untouched"), FrontEnd->GetSlotInfo(2).LastSavedUtc, Older.LastSavedUtc);
		TestEqual(TEXT("slot 1 is now the latest"), FrontEnd->FindLatestSlot(), 0);

		// The picker: a filled slot asks before a new game replaces it; Cancel returns to the picker.
		Menu->ShowMainMenu();
		Menu->ShowSaveSlots(true);
		TestEqual(TEXT("slot picker"), Menu->GetScreen(), EMeridianMenuScreen::SaveSlots);
		TestTrue(TEXT("for a new game"), Menu->IsSlotPickerForNewGame());
		Menu->ChooseSlot(2);
		TestEqual(TEXT("a filled slot asks first"), Menu->GetScreen(), EMeridianMenuScreen::ConfirmNewGame);
		Menu->GoBack();
		TestEqual(TEXT("cancel returns to the picker"), Menu->GetScreen(), EMeridianMenuScreen::SaveSlots);
		TestEqual(TEXT("slot 3 still untouched"), FrontEnd->GetSlotInfo(2).LastSavedUtc, Older.LastSavedUtc);
		Menu->ShowPauseMenu();
		Menu->TogglePauseMenu();
		Menu->CloseMenus();
		TestEqual(TEXT("pause neither opens over nor closes the picker"), Menu->GetScreen(), EMeridianMenuScreen::SaveSlots);
		Menu->GoBack();
		TestEqual(TEXT("the picker returns to the main menu"), Menu->GetScreen(), EMeridianMenuScreen::Main);

		// Delete asks first; Cancel keeps the save; confirmed, the files are gone and the profile in memory is closed.
		Menu->ShowSaveSlots(false);
		TestFalse(TEXT("for loading"), Menu->IsSlotPickerForNewGame());
		Menu->ChooseDeleteSlot(0, false);
		TestEqual(TEXT("delete asks first"), Menu->GetScreen(), EMeridianMenuScreen::ConfirmDeleteSave);
		TestEqual(TEXT("for slot 1"), Menu->GetPendingDeleteSlot(), 0);
		Menu->GoBack();
		TestEqual(TEXT("cancel returns to the picker"), Menu->GetScreen(), EMeridianMenuScreen::SaveSlots);
		TestTrue(TEXT("cancel kept the save"), UMeridianSaveSubsystem::HasProfileSlots(Name + TEXT("1")));
		Menu->ChooseDeleteSlot(0, true);
		TestFalse(TEXT("confirmed: the save is gone"), UMeridianSaveSubsystem::HasProfileSlots(Name + TEXT("1")));
		TestFalse(TEXT("the deleted profile is no longer in memory"), Save->HasActiveProfile());
		TestEqual(TEXT("the menu keeps the player's settings"), FrontEnd->GetSettings().Accessibility.TextScale, 1.5f);
		TestEqual(TEXT("back on the picker"), Menu->GetScreen(), EMeridianMenuScreen::SaveSlots);
		ExpectResult(*this, TEXT("an empty slot has nothing to delete"), FrontEnd->DeleteSlot(0, true), EMeridianReason::SaveNotFound);
		ExpectResult(*this, TEXT("unconfirmed delete refused"), FrontEnd->DeleteSlot(2, false), EMeridianReason::ConfirmationRequired);
		TestTrue(TEXT("refusal kept slot 3"), UMeridianSaveSubsystem::HasProfileSlots(Name + TEXT("3")));
		ExpectResult(*this, TEXT("a damaged save can be deleted"), FrontEnd->DeleteSlot(1, true), EMeridianReason::None);
		ExpectResult(*this, TEXT("delete slot 3"), FrontEnd->DeleteSlot(2, true), EMeridianReason::None);
		TestFalse(TEXT("every slot empty"), FrontEnd->HasAnySaveFiles());
		TestFalse(TEXT("Continue no longer offered"), FrontEnd->GetContinueInfo(Summary));
	}
	Clean();
	return true;
}

/** GrantEvidence: clues go into the journal at once, once only, and only as Evidence.* IDs. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMeridianGameplayActionsTest, "Meridian.Integration.GrantEvidenceAction", MERIDIAN_TEST_FLAGS)
bool FMeridianGameplayActionsTest::RunTest(const FString& Parameters)
{
	using namespace MeridianTest;
	using namespace MeridianIntegrationTest;
	FTestGameInstance Game;
	UWorld* World = Game.GetWorld();
	FMeridianGameplayAction Grant;
	Grant.Type = EMeridianActionType::GrantEvidence;
	Grant.EvidenceId = TEXT("Evidence.W03.FloorPlan");
	ExpectResult(*this, TEXT("no profile yet"), MeridianActions::Execute(Grant, World), EMeridianReason::NoActiveProfile);

	ExpectResult(*this, TEXT("new profile"), Game.Get<UMeridianSaveSubsystem>()->StartNewProfile(TEXT("AutoTest_Actions")), EMeridianReason::None);
	ExpectResult(*this, TEXT("grant a clue"), MeridianActions::Execute(Grant, World), EMeridianReason::None);
	ExpectResult(*this, TEXT("grant it again"), MeridianActions::Execute(Grant, World), EMeridianReason::None);
	const FMeridianSaveData* Profile = Game.Get<UMeridianSaveSubsystem>()->GetActiveProfile();
	TestEqual(TEXT("recorded once"), Profile->Journal.EvidenceIds.FilterByPredicate([](const FName& Id) { return Id == FName(TEXT("Evidence.W03.FloorPlan")); }).Num(), 1);
	TestTrue(TEXT("the player is told"), Game.Get<UMeridianFeedbackSubsystem>()->GetHistory().ContainsByPredicate([](const FString& Message) { return Message.Contains(TEXT("Clue recorded")); }));

	FMeridianGameplayAction Bad = Grant;
	Bad.EvidenceId = TEXT("Clue.FloorPlan");
	ExpectResult(*this, TEXT("only Evidence.* IDs"), MeridianActions::Execute(Bad, World), EMeridianReason::InvalidArgument);
	UMeridianSaveSubsystem::DeleteProfileSlots(TEXT("AutoTest_Actions"));
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
