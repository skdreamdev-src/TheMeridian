#include "Tests/MeridianTestHelpers.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Dream/MeridianDreamTypes.h"

namespace MeridianDreamTest
{
	FMeridianDreamFieldState Field(bool bGravity, bool bTime)
	{
		FMeridianDreamFieldState State;
		State.bHoldsGravity = bGravity;
		State.bHoldsTime = bTime;
		MeridianDream::Reset(State);
		return State;
	}

	FMeridianDreamMatterRule Slab(const FVector& Down, const FVector& Up, bool bGravity, bool bPresent, bool bPast)
	{
		FMeridianDreamMatterRule Rule;
		Rule.bFollowsGravity = bGravity;
		Rule.DownLocation = Down;
		Rule.UpLocation = Up;
		Rule.Extent = FVector(200.0f, 150.0f, 20.0f);
		Rule.bExistsInPresent = bPresent;
		Rule.bExistsInPast = bPast;
		return Rule;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMeridianDreamRulesTest, "Meridian.Dream.RulesAreLearnable", MERIDIAN_TEST_FLAGS)
bool FMeridianDreamRulesTest::RunTest(const FString& Parameters)
{
	using namespace MeridianTest;
	using namespace MeridianDream;
	using namespace MeridianDreamTest;

	// A gravity-only field: gravity turns, time does not, and the refusal says so.
	FMeridianDreamFieldState Archipelago = Field(true, false);
	FText Refusal;
	ExpectResult(*this, TEXT("gravity turns in a gravity field"), CanTurn(Archipelago, EMeridianDreamRule::Gravity, Refusal), EMeridianReason::None);
	ExpectResult(*this, TEXT("time does not turn in a gravity-only field"), CanTurn(Archipelago, EMeridianDreamRule::Time, Refusal), EMeridianReason::DreamRuleNotHeld);
	TestTrue(TEXT("the refusal names the rule the field holds"), Refusal.ToString().Contains(TEXT("only gravity")));
	Turn(Archipelago, EMeridianDreamRule::Gravity);
	TestEqual(TEXT("one turn: gravity up"), Archipelago.Gravity, EMeridianDreamGravity::Up);
	TestEqual(TEXT("one rule altered"), AlteredRules(Archipelago), 1);
	TestTrue(TEXT("described plainly"), Describe(Archipelago).ToString().Contains(TEXT("Gravity: up")));
	Turn(Archipelago, EMeridianDreamRule::Gravity);
	TestEqual(TEXT("a second turn brings gravity back down"), Archipelago.Gravity, EMeridianDreamGravity::Down);
	TestEqual(TEXT("back at rest"), AlteredRules(Archipelago), 0);

	// Two rules at most, both turnable, both reset by the reset stone.
	FMeridianDreamFieldState Cathedral = Field(true, true);
	Turn(Cathedral, EMeridianDreamRule::Gravity);
	Turn(Cathedral, EMeridianDreamRule::Time);
	TestEqual(TEXT("both rules altered: the most a field can hold"), AlteredRules(Cathedral), MaxRulesPerField);
	TestTrue(TEXT("both described"), Describe(Cathedral).ToString().Contains(TEXT("Gravity: up")) && Describe(Cathedral).ToString().Contains(TEXT("the past")));
	Cathedral.bStabilized = true;
	ExpectResult(*this, TEXT("a stabilised field no longer bends"), CanTurn(Cathedral, EMeridianDreamRule::Gravity, Refusal), EMeridianReason::DreamFieldAtRest);
	TestTrue(TEXT("and says so"), Refusal.ToString().Contains(TEXT("at rest")));
	Reset(Cathedral);
	TestTrue(TEXT("reset: resting state, bendable again"), Cathedral.Gravity == EMeridianDreamGravity::Down && Cathedral.Time == EMeridianDreamTime::Present
		&& !Cathedral.bStabilized && AlteredRules(Cathedral) == 0);

	// Matter follows the field: gravity moves it only if it follows gravity; time decides whether it exists.
	const FMeridianDreamMatterRule Bridge = Slab(FVector(0, 0, 20), FVector(2000, 0, 1180), true, true, true);
	const FMeridianDreamMatterRule Vine = Slab(FVector(500, 0, -20), FVector(9999, 0, 9999), false, false, true);
	FMeridianDreamFieldState State = Field(true, true);
	TestEqual(TEXT("the bridge rests below while gravity is down"), LocationOf(Bridge, State), Bridge.DownLocation);
	TestFalse(TEXT("the vine is absent in the present"), SolidBox(Vine, State).IsValid != 0);
	Turn(State, EMeridianDreamRule::Gravity);
	TestEqual(TEXT("the bridge falls up with gravity"), LocationOf(Bridge, State), Bridge.UpLocation);
	TestEqual(TEXT("the vine does not follow gravity"), LocationOf(Vine, State), Vine.DownLocation);
	Turn(State, EMeridianDreamRule::Time);
	TestTrue(TEXT("the vine exists in the past"), SolidBox(Vine, State).IsValid != 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMeridianDreamSafetyTest, "Meridian.Dream.ChangesNeverTrapThePlayer", MERIDIAN_TEST_FLAGS)
bool FMeridianDreamSafetyTest::RunTest(const FString& Parameters)
{
	using namespace MeridianDream;
	using namespace MeridianDreamTest;
	int32 Culprit = INDEX_NONE;

	FMeridianDreamFieldState Present = Field(true, true);
	FMeridianDreamFieldState Past = Present;
	Turn(Past, EMeridianDreamRule::Time);

	// Standing where a past-only wall would appear: turning to the past is refused.
	const FVector Here(0, 0, 116);
	const FBox Player = PlayerBox(Here);
	const FMeridianDreamMatterRule Wall = Slab(FVector(0, 0, 100), FVector(0, 0, 100), false, false, true);
	TestTrue(TEXT("matter appearing in the player's space is refused"), CheckChange({ Wall }, Present, Past, Player, Player, false, Culprit) == EUnsafe::FillsPlayerSpace);
	TestEqual(TEXT("and the culprit is named"), Culprit, 0);

	// Standing only on a past-only vine: returning to the present is refused...
	const FMeridianDreamMatterRule Vine = Slab(FVector(0, 0, 0), FVector(0, 0, 0), false, false, true); // top at z = 20, feet at 116 - 96 = 20
	TestTrue(TEXT("ground fading from under the player is refused"), CheckChange({ Vine }, Past, Present, Player, Player, false, Culprit) == EUnsafe::RemovesGround);
	// ...unless fixed ground also holds them up.
	TestTrue(TEXT("fixed ground too: the vine may fade"), CheckChange({ Vine }, Past, Present, Player, Player, true, Culprit) == EUnsafe::None);
	// Matter that stays put under the player is fine.
	const FMeridianDreamMatterRule Rock = Slab(FVector(0, 0, 0), FVector(0, 0, 0), false, true, true);
	TestTrue(TEXT("unchanged ground is safe"), CheckChange({ Rock }, Past, Present, Player, Player, false, Culprit) == EUnsafe::None);

	// A gravity turn carries the player to the twin: a landing buried under present-only matter is refused.
	FMeridianDreamFieldState Up = Present;
	Turn(Up, EMeridianDreamRule::Gravity);
	const FVector Twin(5000, 0, 116);
	const FMeridianDreamMatterRule Scaffold = Slab(FVector(5000, 0, 60), FVector(5000, 0, 60), false, true, false);
	TestTrue(TEXT("a buried landing is refused"), CheckChange({ Scaffold }, Up, Present, PlayerBox(Here), PlayerBox(Twin), false, Culprit) == EUnsafe::LandingBlocked);
	FMeridianDreamFieldState UpPast = Past;
	Turn(UpPast, EMeridianDreamRule::Gravity);
	FMeridianDreamFieldState DownPast = Past;
	TestEqual(TEXT("in the past the scaffold is gone: the landing is clear"),
		CheckChange({ Scaffold }, UpPast, DownPast, PlayerBox(Here), PlayerBox(Twin), false, Culprit), EUnsafe::None);
	// Carried away, the player may leave the matter they stood on (their ground goes with them or stays behind).
	const FMeridianDreamMatterRule Raft = Slab(FVector(0, 0, 0), FVector(9000, 0, 1180), true, true, true);
	TestTrue(TEXT("leaving your ground by a gravity turn is safe"), CheckChange({ Raft }, Present, Up, PlayerBox(Here), PlayerBox(Twin), false, Culprit) == EUnsafe::None);
	// Matter changing far away never blocks anything.
	const FMeridianDreamMatterRule Far = Slab(FVector(-3000, 0, 0), FVector(-3000, 0, 1180), true, true, false);
	TestTrue(TEXT("distant changes are safe"), CheckChange({ Far }, Present, Up, PlayerBox(Here), PlayerBox(Twin), false, Culprit) == EUnsafe::None);
	TestEqual(TEXT("no culprit when safe"), Culprit, INDEX_NONE);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
