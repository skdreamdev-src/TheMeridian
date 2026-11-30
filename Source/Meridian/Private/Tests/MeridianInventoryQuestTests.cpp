#include "Tests/MeridianTestHelpers.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Inventory/MeridianInventoryTypes.h"
#include "Quest/MeridianQuestRewards.h"
#include "Quest/MeridianQuestTypes.h"
#include "Save/MeridianSaveCodec.h"

// ---------------------------------------------------------------------------------------------
// Inventory

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMeridianInventoryAtomicTest, "Meridian.Inventory.AtomicOperations", MERIDIAN_TEST_FLAGS)
bool FMeridianInventoryAtomicTest::RunTest(const FString& Parameters)
{
	using namespace MeridianTest;
	const FName Gem(TEXT("Item.Test.Gem"));
	TArray<FMeridianItemStack> Carried;

	ExpectResult(*this, TEXT("add 3"), MeridianInventory::Add(Carried, Gem, 3, 5), EMeridianReason::None);
	ExpectResult(*this, TEXT("add 2 (fills to limit)"), MeridianInventory::Add(Carried, Gem, 2, 5), EMeridianReason::None);
	TestEqual(TEXT("one stack per item"), Carried.Num(), 1);
	TestEqual(TEXT("quantity 5"), MeridianInventory::GetQuantity(Carried, Gem), 5);

	ExpectResult(*this, TEXT("over stack limit"), MeridianInventory::Add(Carried, Gem, 1, 5), EMeridianReason::StackLimitReached);
	TestEqual(TEXT("failed add changed nothing"), MeridianInventory::GetQuantity(Carried, Gem), 5);

	ExpectResult(*this, TEXT("zero quantity"), MeridianInventory::Add(Carried, Gem, 0, 5), EMeridianReason::InvalidQuantity);
	ExpectResult(*this, TEXT("negative quantity"), MeridianInventory::Remove(Carried, Gem, -1), EMeridianReason::InvalidQuantity);
	ExpectResult(*this, TEXT("bad item id"), MeridianInventory::Add(Carried, TEXT("Gem"), 1, 5), EMeridianReason::InvalidArgument);

	ExpectResult(*this, TEXT("remove too many"), MeridianInventory::Remove(Carried, Gem, 6), EMeridianReason::InsufficientQuantity);
	TestEqual(TEXT("failed remove changed nothing"), MeridianInventory::GetQuantity(Carried, Gem), 5);
	ExpectResult(*this, TEXT("remove all"), MeridianInventory::Remove(Carried, Gem, 5), EMeridianReason::None);
	TestEqual(TEXT("empty stack removed"), Carried.Num(), 0);
	ExpectResult(*this, TEXT("remove missing item"), MeridianInventory::Remove(Carried, Gem, 1), EMeridianReason::InsufficientQuantity);

	ExpectResult(*this, TEXT("unlimited storage"), MeridianInventory::Add(Carried, Gem, 1000, 0), EMeridianReason::None);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMeridianInventoryStorageTest, "Meridian.Inventory.MeridianStorageTransfer", MERIDIAN_TEST_FLAGS)
bool FMeridianInventoryStorageTest::RunTest(const FString& Parameters)
{
	using namespace MeridianTest;
	const FName Lens(TEXT("Item.Test.Lens"));
	TArray<FMeridianItemStack> Carried;
	TArray<FMeridianItemStack> Stored;
	MeridianInventory::Add(Carried, Lens, 2, 2);

	ExpectResult(*this, TEXT("move 2 to storage"), MeridianInventory::Transfer(Carried, Stored, Lens, 2, 0), EMeridianReason::None);
	TestEqual(TEXT("carried empty"), MeridianInventory::GetQuantity(Carried, Lens), 0);
	TestEqual(TEXT("stored 2"), MeridianInventory::GetQuantity(Stored, Lens), 2);

	MeridianInventory::Add(Carried, Lens, 1, 2);
	ExpectResult(*this, TEXT("take 2 back exceeds carry limit"), MeridianInventory::Transfer(Stored, Carried, Lens, 2, 2), EMeridianReason::StackLimitReached);
	TestEqual(TEXT("failed transfer: carried unchanged"), MeridianInventory::GetQuantity(Carried, Lens), 1);
	TestEqual(TEXT("failed transfer: stored unchanged"), MeridianInventory::GetQuantity(Stored, Lens), 2);
	ExpectResult(*this, TEXT("take 1 back"), MeridianInventory::Transfer(Stored, Carried, Lens, 1, 2), EMeridianReason::None);

	FMeridianItemStack Duplicate;
	Duplicate.ItemId = Lens;
	Duplicate.Quantity = 1;
	Carried.Add(Duplicate);
	ExpectResult(*this, TEXT("duplicate stacks invalid"), MeridianInventory::Validate(Carried), EMeridianReason::SaveValidationFailed);
	return true;
}

// ---------------------------------------------------------------------------------------------
// Quests

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMeridianQuestDefinitionTest, "Meridian.Quest.DefinitionValidation", MERIDIAN_TEST_FLAGS)
bool FMeridianQuestDefinitionTest::RunTest(const FString& Parameters)
{
	using namespace MeridianTest;
	ExpectResult(*this, TEXT("valid quest"), MakeQuest(TEXT("Quest.W01.RootsThroughStone"))->Validate(), EMeridianReason::None);

	UMeridianQuestDefinition* BadId = MakeQuest(TEXT("RootsThroughStone"));
	ExpectResult(*this, TEXT("bad quest id"), BadId->Validate(), EMeridianReason::InvalidArgument);

	UMeridianQuestDefinition* OnlyOptional = MakeQuest(TEXT("Quest.W01.Optional"));
	OnlyOptional->Stages[1].Objectives[0].bOptional = true;
	ExpectResult(*this, TEXT("stage with no required objective"), OnlyOptional->Validate(), EMeridianReason::InvalidArgument);

	UMeridianQuestDefinition* DuplicateObjective = MakeQuest(TEXT("Quest.W01.Dup"));
	DuplicateObjective->Stages[1].Objectives.Add(Objective(TEXT("ReachTerrace")));
	ExpectResult(*this, TEXT("duplicate objective id"), DuplicateObjective->Validate(), EMeridianReason::InvalidArgument);

	UMeridianQuestDefinition* SelfPrereq = MakeQuest(TEXT("Quest.W01.Self"), { TEXT("Quest.W01.Self") });
	ExpectResult(*this, TEXT("self prerequisite"), SelfPrereq->Validate(), EMeridianReason::InvalidArgument);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMeridianQuestProgressionTest, "Meridian.Quest.StagesObjectivesAndPrerequisites", MERIDIAN_TEST_FLAGS)
bool FMeridianQuestProgressionTest::RunTest(const FString& Parameters)
{
	using namespace MeridianTest;
	UMeridianQuestDefinition* First = MakeQuest(TEXT("Quest.W01.RootsThroughStone"));
	UMeridianQuestDefinition* Second = MakeQuest(TEXT("Quest.W01.FloodedArchive"), { TEXT("Quest.W01.RootsThroughStone") });
	FMeridianQuestLog Log;
	FMeridianObjectiveUpdate Update;

	ExpectResult(*this, TEXT("prerequisite not met"), MeridianQuest::Start(Log, *Second), EMeridianReason::QuestPrerequisitesNotMet);
	ExpectResult(*this, TEXT("objective before start"), MeridianQuest::CompleteObjective(Log, *First, TEXT("ReachTerrace"), Update), EMeridianReason::QuestNotActive);

	ExpectResult(*this, TEXT("start"), MeridianQuest::Start(Log, *First), EMeridianReason::None);
	ExpectResult(*this, TEXT("start twice"), MeridianQuest::Start(Log, *First), EMeridianReason::QuestAlreadyStarted);
	TestTrue(TEXT("stage-1 objective active"), Log.GetObjectiveState(First->QuestId, TEXT("ReachTerrace")) == EMeridianObjectiveState::Active);
	TestTrue(TEXT("stage-2 objective locked"), Log.GetObjectiveState(First->QuestId, TEXT("OpenArchive")) == EMeridianObjectiveState::Locked);

	ExpectResult(*this, TEXT("objective from a later stage"), MeridianQuest::CompleteObjective(Log, *First, TEXT("OpenArchive"), Update), EMeridianReason::ObjectiveNotInCurrentStage);
	ExpectResult(*this, TEXT("unknown objective"), MeridianQuest::CompleteObjective(Log, *First, TEXT("Nope"), Update), EMeridianReason::ObjectiveNotInCurrentStage);

	ExpectResult(*this, TEXT("complete required stage-1 objective"), MeridianQuest::CompleteObjective(Log, *First, TEXT("ReachTerrace"), Update), EMeridianReason::None);
	TestTrue(TEXT("stage advanced"), Update.bStageAdvanced);
	TestTrue(TEXT("unfinished optional objective skipped, not lost"), Log.GetObjectiveState(First->QuestId, TEXT("FindCache")) == EMeridianObjectiveState::Skipped);
	TestTrue(TEXT("stage-2 objective now active"), Log.GetObjectiveState(First->QuestId, TEXT("OpenArchive")) == EMeridianObjectiveState::Active);
	ExpectResult(*this, TEXT("completed objective again"), MeridianQuest::CompleteObjective(Log, *First, TEXT("ReachTerrace"), Update), EMeridianReason::ObjectiveNotInCurrentStage);

	ExpectResult(*this, TEXT("complete final objective"), MeridianQuest::CompleteObjective(Log, *First, TEXT("OpenArchive"), Update), EMeridianReason::None);
	TestTrue(TEXT("quest completed"), Update.bQuestCompleted);
	TestTrue(TEXT("state Completed"), Log.GetQuestState(First->QuestId) == EMeridianQuestState::Completed);
	ExpectResult(*this, TEXT("restart completed quest"), MeridianQuest::Start(Log, *First), EMeridianReason::QuestAlreadyFinished);

	ExpectResult(*this, TEXT("prerequisite now met"), MeridianQuest::Start(Log, *Second), EMeridianReason::None);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMeridianQuestOptionalCompletedTest, "Meridian.Quest.OptionalObjectiveCompletion", MERIDIAN_TEST_FLAGS)
bool FMeridianQuestOptionalCompletedTest::RunTest(const FString& Parameters)
{
	using namespace MeridianTest;
	UMeridianQuestDefinition* Quest = MakeQuest(TEXT("Quest.W01.RootsThroughStone"));
	FMeridianQuestLog Log;
	FMeridianObjectiveUpdate Update;

	MeridianQuest::Start(Log, *Quest);
	ExpectResult(*this, TEXT("optional first"), MeridianQuest::CompleteObjective(Log, *Quest, TEXT("FindCache"), Update), EMeridianReason::None);
	TestFalse(TEXT("optional alone does not advance stage"), Update.bStageAdvanced);
	MeridianQuest::CompleteObjective(Log, *Quest, TEXT("ReachTerrace"), Update);
	TestTrue(TEXT("stage advanced"), Update.bStageAdvanced);
	TestTrue(TEXT("completed optional stays Completed"), Log.GetObjectiveState(Quest->QuestId, TEXT("FindCache")) == EMeridianObjectiveState::Completed);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMeridianQuestFailRecoveryTest, "Meridian.Quest.FailAndRecover", MERIDIAN_TEST_FLAGS)
bool FMeridianQuestFailRecoveryTest::RunTest(const FString& Parameters)
{
	using namespace MeridianTest;
	UMeridianQuestDefinition* Quest = MakeQuest(TEXT("Quest.W01.ObservatoryBelow"));
	FMeridianQuestLog Log;
	FMeridianObjectiveUpdate Update;

	ExpectResult(*this, TEXT("fail inactive quest"), MeridianQuest::Fail(Log, Quest->QuestId), EMeridianReason::QuestNotActive);
	MeridianQuest::Start(Log, *Quest);
	ExpectResult(*this, TEXT("fail"), MeridianQuest::Fail(Log, Quest->QuestId), EMeridianReason::None);
	TestTrue(TEXT("Failed state"), Log.GetQuestState(Quest->QuestId) == EMeridianQuestState::Failed);
	TestTrue(TEXT("active objective failed"), Log.GetObjectiveState(Quest->QuestId, TEXT("ReachTerrace")) == EMeridianObjectiveState::Failed);
	ExpectResult(*this, TEXT("no progress on failed quest"), MeridianQuest::CompleteObjective(Log, *Quest, TEXT("ReachTerrace"), Update), EMeridianReason::QuestNotActive);

	ExpectResult(*this, TEXT("reset failed"), MeridianQuest::ResetFailed(Log, Quest->QuestId), EMeridianReason::None);
	TestTrue(TEXT("NotStarted after reset"), Log.GetQuestState(Quest->QuestId) == EMeridianQuestState::NotStarted);
	ExpectResult(*this, TEXT("retry"), MeridianQuest::Start(Log, *Quest), EMeridianReason::None);
	ExpectResult(*this, TEXT("reset non-failed"), MeridianQuest::ResetFailed(Log, Quest->QuestId), EMeridianReason::InvalidArgument);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMeridianQuestRewardsTest, "Meridian.Quest.RewardsWithStorageOverflow", MERIDIAN_TEST_FLAGS)
bool FMeridianQuestRewardsTest::RunTest(const FString& Parameters)
{
	using namespace MeridianTest;
	UMeridianItemDefinition* Fragment = MakeItem(TEXT("Item.AnchorFragment.W01"), 1);
	UMeridianItemDefinition* Notes = MakeItem(TEXT("Item.ResearchNotes.W01"), 3);

	UMeridianQuestDefinition* Quest = MakeQuest(TEXT("Quest.W01.ObservatoryBelow"));
	Quest->RewardItems = { { Fragment, 1 }, { Notes, 2 } };
	Quest->RewardAbilities.AddTag(MeridianTags::Ability_MemoryVision);
	ExpectResult(*this, TEXT("quest with rewards valid"), Quest->Validate(), EMeridianReason::None);

	FMeridianSaveData Profile = MeridianSave::MakeNewProfile(TEXT("RewardTest"));
	MeridianInventory::Add(Profile.Player.Inventory.Carried, Notes->ItemId, 2, Notes->MaxStack);

	const FMeridianResult Result = MeridianQuest::ApplyRewards(Profile, *Quest);
	ExpectResult(*this, TEXT("apply rewards"), Result, EMeridianReason::None);
	TestEqual(TEXT("fragment carried"), MeridianInventory::GetQuantity(Profile.Player.Inventory.Carried, Fragment->ItemId), 1);
	TestEqual(TEXT("notes carried unchanged (would exceed limit)"), MeridianInventory::GetQuantity(Profile.Player.Inventory.Carried, Notes->ItemId), 2);
	TestEqual(TEXT("notes overflow to Meridian storage"), MeridianInventory::GetQuantity(Profile.Player.Inventory.Stored, Notes->ItemId), 2);
	TestTrue(TEXT("overflow reported"), Result.Detail.Contains(TEXT("storage")));
	TestTrue(TEXT("ability unlocked"), Profile.Player.UnlockedAbilities.HasTagExact(MeridianTags::Ability_MemoryVision));
	ExpectResult(*this, TEXT("profile still valid"), MeridianSave::Validate(Profile), EMeridianReason::None);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
