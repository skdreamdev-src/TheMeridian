#include "Tests/MeridianTestHelpers.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Interaction/MeridianInteractionTypes.h"

namespace
{
	FMeridianInteractionCandidate Candidate(float Distance, float ViewDot, int32 Priority = 0, bool bLineOfSight = true, bool bCanInteract = true)
	{
		FMeridianInteractionCandidate C;
		C.Distance = Distance;
		C.ViewDot = ViewDot;
		C.Priority = Priority;
		C.bHasLineOfSight = bLineOfSight;
		C.bCanInteract = bCanInteract;
		return C;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMeridianInteractionEligibilityTest, "Meridian.Interaction.Eligibility", MERIDIAN_TEST_FLAGS)
bool FMeridianInteractionEligibilityTest::RunTest(const FString& Parameters)
{
	const FMeridianInteractionRules Rules; // 250 cm, dot >= 0.5
	TestTrue(TEXT("in range, in view"), MeridianInteraction::IsEligible(Candidate(100, 0.9f), Rules));
	TestFalse(TEXT("too far"), MeridianInteraction::IsEligible(Candidate(251, 0.9f), Rules));
	TestFalse(TEXT("outside view cone"), MeridianInteraction::IsEligible(Candidate(100, 0.4f), Rules));
	TestFalse(TEXT("blocked line of sight"), MeridianInteraction::IsEligible(Candidate(100, 0.9f, 0, false), Rules));
	TestFalse(TEXT("refuses interaction"), MeridianInteraction::IsEligible(Candidate(100, 0.9f, 0, true, false), Rules));

	const TArray<FMeridianInteractionCandidate> NoneEligible = { Candidate(400, 0.9f), Candidate(100, 0.1f) };
	TestEqual(TEXT("no eligible target"), MeridianInteraction::SelectTarget(NoneEligible, Rules, INDEX_NONE), static_cast<int32>(INDEX_NONE));
	TestEqual(TEXT("empty list"), MeridianInteraction::SelectTarget({}, Rules, INDEX_NONE), static_cast<int32>(INDEX_NONE));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMeridianInteractionOrderingTest, "Meridian.Interaction.SelectionOrdering", MERIDIAN_TEST_FLAGS)
bool FMeridianInteractionOrderingTest::RunTest(const FString& Parameters)
{
	const FMeridianInteractionRules Rules;

	const TArray<FMeridianInteractionCandidate> ByPriority = { Candidate(50, 0.99f, 0), Candidate(200, 0.6f, 5) };
	TestEqual(TEXT("priority beats centrality and distance"), MeridianInteraction::SelectTarget(ByPriority, Rules, INDEX_NONE), 1);

	const TArray<FMeridianInteractionCandidate> ByCentre = { Candidate(50, 0.7f), Candidate(200, 0.95f) };
	TestEqual(TEXT("more central wins at equal priority"), MeridianInteraction::SelectTarget(ByCentre, Rules, INDEX_NONE), 1);

	const TArray<FMeridianInteractionCandidate> ByDistance = { Candidate(200, 0.9f), Candidate(80, 0.9f) };
	TestEqual(TEXT("nearer wins at equal centrality"), MeridianInteraction::SelectTarget(ByDistance, Rules, INDEX_NONE), 1);

	const TArray<FMeridianInteractionCandidate> Tie = { Candidate(100, 0.9f), Candidate(100, 0.9f) };
	TestEqual(TEXT("full tie is deterministic (lowest index)"), MeridianInteraction::SelectTarget(Tie, Rules, INDEX_NONE), 0);

	const TArray<FMeridianInteractionCandidate> SkipIneligible = { Candidate(50, 0.99f, 9, false), Candidate(100, 0.8f) };
	TestEqual(TEXT("ineligible high-priority target ignored"), MeridianInteraction::SelectTarget(SkipIneligible, Rules, INDEX_NONE), 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMeridianInteractionHysteresisTest, "Meridian.Interaction.FocusDoesNotFlicker", MERIDIAN_TEST_FLAGS)
bool FMeridianInteractionHysteresisTest::RunTest(const FString& Parameters)
{
	const FMeridianInteractionRules Rules; // SwitchDotMargin 0.05

	const TArray<FMeridianInteractionCandidate> Slightly = { Candidate(100, 0.80f), Candidate(100, 0.83f) };
	TestEqual(TEXT("keeps current when challenger is only slightly more central"), MeridianInteraction::SelectTarget(Slightly, Rules, 0), 0);
	TestEqual(TEXT("without a current target the better one wins"), MeridianInteraction::SelectTarget(Slightly, Rules, INDEX_NONE), 1);

	const TArray<FMeridianInteractionCandidate> Clearly = { Candidate(100, 0.80f), Candidate(100, 0.90f) };
	TestEqual(TEXT("switches when challenger is clearly more central"), MeridianInteraction::SelectTarget(Clearly, Rules, 0), 1);

	const TArray<FMeridianInteractionCandidate> HigherPriority = { Candidate(100, 0.90f, 0), Candidate(100, 0.80f, 1) };
	TestEqual(TEXT("switches to higher priority immediately"), MeridianInteraction::SelectTarget(HigherPriority, Rules, 0), 1);

	const TArray<FMeridianInteractionCandidate> CurrentLost = { Candidate(400, 0.95f), Candidate(100, 0.6f) };
	TestEqual(TEXT("drops current when it becomes ineligible"), MeridianInteraction::SelectTarget(CurrentLost, Rules, 0), 1);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
