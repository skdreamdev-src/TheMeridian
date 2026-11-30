#include "Tests/MeridianSliceFixture.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Ability/MeridianAbilityTypes.h"
#include "Dialogue/MeridianDialogueTypes.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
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
	// Engine-side messages for the portal request to a map that is not built yet, and the simulated load failure.
	AddExpectedMessagePlain(TEXT("The map '/Game/Worlds/W01_Echoes/L_W01_Echoes' does not exist"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 1);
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

#endif // WITH_DEV_AUTOMATION_TESTS
