#include "Tests/MeridianTestHelpers.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Stealth/MeridianStealthTypes.h"

namespace MeridianStealthTest
{
	/** Runs Update for Seconds in fixed 1/60 s steps. */
	EMeridianAlertState Run(FMeridianDetectorState& State, bool bSeen, float Distance, float Seconds, const FMeridianDetectorParams& Params)
	{
		const int32 Steps = FMath::RoundToInt(Seconds * 60.0f);
		EMeridianAlertState Result = State.State;
		for (int32 Index = 0; Index < Steps; ++Index)
		{
			Result = MeridianStealth::Update(State, bSeen, Distance, 1.0f / 60.0f, Params);
		}
		return Result;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMeridianStealthConeTest, "Meridian.Stealth.ViewCone", MERIDIAN_TEST_FLAGS)
bool FMeridianStealthConeTest::RunTest(const FString& Parameters)
{
	FMeridianDetectorParams Params;
	Params.RangeCm = 1000.0f;
	Params.HalfAngleDegrees = 30.0f;
	const FVector Sensor(0, 0, 0);
	const FVector Forward(1, 0, 0);
	TestTrue(TEXT("straight ahead, in range"), MeridianStealth::IsInViewCone(Sensor, Forward, FVector(500, 0, 0), Params));
	TestTrue(TEXT("25 degrees off axis"), MeridianStealth::IsInViewCone(Sensor, Forward, FVector(500, 500 * FMath::Tan(FMath::DegreesToRadians(25.0f)), 0), Params));
	TestFalse(TEXT("35 degrees off axis"), MeridianStealth::IsInViewCone(Sensor, Forward, FVector(500, 500 * FMath::Tan(FMath::DegreesToRadians(35.0f)), 0), Params));
	TestFalse(TEXT("beyond range"), MeridianStealth::IsInViewCone(Sensor, Forward, FVector(1001, 0, 0), Params));
	TestFalse(TEXT("behind"), MeridianStealth::IsInViewCone(Sensor, Forward, FVector(-200, 0, 0), Params));
	TestTrue(TEXT("forward vector need not be normalised"), MeridianStealth::IsInViewCone(Sensor, FVector(7, 0, 0), FVector(500, 0, 0), Params));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMeridianStealthSuspicionTest, "Meridian.Stealth.SuspicionIsReadableAndFair", MERIDIAN_TEST_FLAGS)
bool FMeridianStealthSuspicionTest::RunTest(const FString& Parameters)
{
	using namespace MeridianStealthTest;
	FMeridianDetectorParams Params;
	Params.RangeCm = 1000.0f;
	Params.SecondsToAlert = 1.6f;
	Params.SecondsToForget = 3.0f;
	Params.SuspiciousThreshold = 0.3f;
	Params.AlertHoldSeconds = 2.0f;

	// Unseen: nothing ever happens.
	FMeridianDetectorState State;
	TestEqual(TEXT("unseen stays unaware"), Run(State, false, 100.0f, 10.0f, Params), EMeridianAlertState::Unaware);
	TestEqual(TEXT("unseen suspicion stays 0"), State.Suspicion, 0.0f);

	// A glimpse makes the sensor suspicious, not alerted: the player gets a readable warning first.
	State = FMeridianDetectorState();
	TestEqual(TEXT("brief sighting -> suspicious"), Run(State, true, 500.0f, 0.6f, Params), EMeridianAlertState::Suspicious);
	TestTrue(TEXT("not yet alerted"), State.Suspicion < 1.0f);

	// Breaking line of sight lets it drain back to unaware (with hysteresis: not at the threshold itself).
	TestEqual(TEXT("hiding -> unaware again"), Run(State, false, 500.0f, 3.0f, Params), EMeridianAlertState::Unaware);

	// Closer detects faster than farther.
	FMeridianDetectorState Near, Far;
	Run(Near, true, 100.0f, 0.5f, Params);
	Run(Far, true, 900.0f, 0.5f, Params);
	TestTrue(TEXT("closer is noticed faster"), Near.Suspicion > Far.Suspicion);
	TestTrue(TEXT("gain at the edge is a third of point blank"), FMath::IsNearlyEqual(MeridianStealth::GainPerSecond(1000.0f, Params) * 3.0f,
		MeridianStealth::GainPerSecond(0.0f, Params), 0.001f));

	// Sustained sight at mid range alerts in about SecondsToAlert, never instantly.
	State = FMeridianDetectorState();
	TestEqual(TEXT("1.2 s at mid range: not alerted yet"), Run(State, true, 500.0f, 1.2f, Params), EMeridianAlertState::Suspicious);
	TestEqual(TEXT("2.0 s at mid range: alerted"), Run(State, true, 500.0f, 0.8f, Params), EMeridianAlertState::Alerted);

	// The alert holds briefly after losing sight, then drains through Suspicious to Unaware.
	TestEqual(TEXT("alert holds for AlertHoldSeconds"), Run(State, false, 500.0f, 1.5f, Params), EMeridianAlertState::Alerted);
	TestEqual(TEXT("suspicion untouched during the hold"), State.Suspicion, 1.0f);
	TestEqual(TEXT("then drops to suspicious"), Run(State, false, 500.0f, 2.8f, Params), EMeridianAlertState::Suspicious);
	TestEqual(TEXT("and finally unaware"), Run(State, false, 500.0f, 3.0f, Params), EMeridianAlertState::Unaware);

	// No flicker: glimpses that let suspicion drift slowly down across the threshold (seen 1 frame in 3: +0.0104,
	// -0.0111 per cycle) must not toggle Suspicious/Unaware every few frames. Hysteresis holds Suspicious until
	// suspicion falls below half the threshold.
	State = FMeridianDetectorState();
	TestEqual(TEXT("start just above the threshold"), Run(State, true, 500.0f, 0.5f, Params), EMeridianAlertState::Suspicious);
	int32 Changes = 0;
	EMeridianAlertState Last = State.State;
	float Lowest = State.Suspicion;
	for (int32 Frame = 0; Frame < 360; ++Frame)
	{
		const EMeridianAlertState Now = MeridianStealth::Update(State, Frame % 3 == 0, 500.0f, 1.0f / 60.0f, Params);
		Changes += Now != Last ? 1 : 0;
		Last = Now;
		Lowest = FMath::Min(Lowest, State.Suspicion);
	}
	TestTrue(TEXT("suspicion really crossed below the threshold"), Lowest < Params.SuspiciousThreshold);
	TestEqual(TEXT("no state flicker while dithering at the threshold"), Changes, 0);

	// Negative time is ignored.
	State = FMeridianDetectorState();
	MeridianStealth::Update(State, true, 500.0f, -5.0f, Params);
	TestEqual(TEXT("negative delta does nothing"), State.Suspicion, 0.0f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMeridianHijackRulesTest, "Meridian.Stealth.HijackIsBoundedAndExplained", MERIDIAN_TEST_FLAGS)
bool FMeridianHijackRulesTest::RunTest(const FString& Parameters)
{
	using namespace MeridianTest;
	FMeridianSignalNodeState Node;
	Node.Effect = EMeridianHijackEffect::CameraLoop;
	Node.DurationSeconds = 12.0f;

	ExpectResult(*this, TEXT("powered, exposed node"), MeridianHijack::CanHijack(Node, 100.0), EMeridianReason::None);
	ExpectResult(*this, TEXT("hijack"), MeridianHijack::Hijack(Node, 100.0), EMeridianReason::None);
	TestTrue(TEXT("active right after"), MeridianHijack::IsActive(Node, 100.0));
	TestEqual(TEXT("remaining shown to the player"), MeridianHijack::GetRemaining(Node, 104.0), 8.0f);
	ExpectResult(*this, TEXT("no stacking while active"), MeridianHijack::Hijack(Node, 105.0), EMeridianReason::HijackAlreadyActive);
	TestEqual(TEXT("a refused hijack does not extend the effect"), MeridianHijack::GetRemaining(Node, 104.0), 8.0f);
	TestFalse(TEXT("temporary: over after its duration"), MeridianHijack::IsActive(Node, 112.0));
	TestEqual(TEXT("nothing left afterwards"), MeridianHijack::GetRemaining(Node, 130.0), 0.0f);
	ExpectResult(*this, TEXT("can hijack again later"), MeridianHijack::Hijack(Node, 130.0), EMeridianReason::None);

	FMeridianSignalNodeState Dark = Node;
	Dark.ActiveUntil = 0.0;
	Dark.bPowered = false;
	ExpectResult(*this, TEXT("unpowered node explains itself"), MeridianHijack::Hijack(Dark, 0.0), EMeridianReason::HijackNodeUnpowered);
	TestFalse(TEXT("refused: not active"), MeridianHijack::IsActive(Dark, 0.0));

	FMeridianSignalNodeState Isolated = Dark;
	Isolated.bPowered = true;
	Isolated.bExposed = false;
	ExpectResult(*this, TEXT("isolated node explains itself"), MeridianHijack::Hijack(Isolated, 0.0), EMeridianReason::HijackNodeIsolated);

	FMeridianSignalNodeState Long = Dark;
	Long.bPowered = true;
	Long.DurationSeconds = 9999.0f;
	MeridianHijack::Hijack(Long, 0.0);
	TestEqual(TEXT("durations are capped at 120 s"), MeridianHijack::GetRemaining(Long, 0.0), 120.0f);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
