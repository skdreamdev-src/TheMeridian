#include "Tests/MeridianSliceFixture.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Quest/MeridianQuestDefinition.h"

/**
 * Presentation found by the first rendered run (2026-12-01): the HUD showed raw IDs ("Quest.W01.RootsThroughStone",
 * "ReachOuterTerrace") as quest and objective titles. Titles are now readable, and this keeps them that way.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMeridianReadableTitlesTest, "Meridian.Content.ReadableTitles", MERIDIAN_TEST_FLAGS)
bool FMeridianReadableTitlesTest::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("quest ID"), MeridianSlice::ReadableTitle(TEXT("Quest.W03.PlanBeneathThePlan")), FString(TEXT("Plan Beneath the Plan")));
	TestEqual(TEXT("objective with a name"), MeridianSlice::ReadableTitle(TEXT("TalkToMara")), FString(TEXT("Talk to Mara")));
	TestEqual(TEXT("small words stay small"), MeridianSlice::ReadableTitle(TEXT("RideTheSubmersible")), FString(TEXT("Ride the Submersible")));
	TestEqual(TEXT("a single word"), MeridianSlice::ReadableTitle(TEXT("Quest.W08.Convergence")), FString(TEXT("Convergence")));

	const FMeridianSliceFixture Slice;
	int32 Checked = 0;
	for (const UMeridianQuestDefinition* Quest : Slice.MakeCatalog().Quests)
	{
		if (!Quest)
		{
			continue;
		}
		const FString Title = Quest->Title.ToString();
		TestFalse(*FString::Printf(TEXT("%s has a readable title ('%s')"), *Quest->QuestId.ToString(), *Title), Title.Contains(TEXT(".")) || Title.IsEmpty());
		for (const FMeridianQuestStageDef& Stage : Quest->Stages)
		{
			for (const FMeridianObjectiveDef& Objective : Stage.Objectives)
			{
				const FString Text = Objective.ObjectiveText.ToString();
				TestTrue(*FString::Printf(TEXT("%s.%s reads as words ('%s')"), *Quest->QuestId.ToString(), *Objective.ObjectiveId.ToString(), *Text),
					Text.Contains(TEXT(" ")) || Text.Len() < 12);
				++Checked;
			}
		}
	}
	TestTrue(TEXT("objectives checked"), Checked > 100);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
