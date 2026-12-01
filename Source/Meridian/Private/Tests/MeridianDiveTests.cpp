#include "Tests/MeridianTestHelpers.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Dive/MeridianDiveTypes.h"

namespace MeridianDiveTest
{
	/** Runs Seconds of diving at Depth; returns every event raised, in order. */
	TArray<EMeridianDiveEvent> Dive(FMeridianDiveState& State, bool bUnderwater, float Depth, bool bAir, float Seconds, const FMeridianDiveParams& Params)
	{
		TArray<EMeridianDiveEvent> Events;
		for (int32 Frame = 0, Frames = FMath::RoundToInt(Seconds * 10.0f); Frame < Frames; ++Frame)
		{
			const EMeridianDiveEvent Event = MeridianDive::Update(State, bUnderwater, Depth, bAir, 0.1f, Params);
			if (Event != EMeridianDiveEvent::None)
			{
				Events.Add(Event);
			}
		}
		return Events;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMeridianDiveOxygenTest, "Meridian.Dive.OxygenIsBoundedAndWarned", MERIDIAN_TEST_FLAGS)
bool FMeridianDiveOxygenTest::RunTest(const FString& Parameters)
{
	using namespace MeridianDiveTest;
	FMeridianDiveParams Params;
	Params.MaxOxygenSeconds = 100.0f;
	Params.DepthDrainPerMetre = 0.025f;
	FMeridianDiveState State;
	MeridianDive::Refill(State, Params);

	TestEqual(TEXT("surface: no events, full air"), Dive(State, false, 0.0f, false, 10.0f, Params).Num(), 0);
	TestEqual(TEXT("still full"), State.OxygenSeconds, 100.0f);
	TestTrue(TEXT("deeper drains faster"), MeridianDive::DrainPerSecond(20.0f, Params) > MeridianDive::DrainPerSecond(5.0f, Params));
	TestEqual(TEXT("1.5x at 20 m"), MeridianDive::DrainPerSecond(20.0f, Params), 1.5f);

	// At 20 m: 1.5 s of air per second -> half at 33 s, low at 50 s, critical at 60 s, out at ~66.7 s.
	TArray<EMeridianDiveEvent> Events = Dive(State, true, 20.0f, false, 34.0f, Params);
	TestTrue(TEXT("50% warning, once"), Events.Num() == 1 && Events[0] == EMeridianDiveEvent::OxygenHalf);
	Events = Dive(State, true, 20.0f, false, 17.0f, Params);
	TestTrue(TEXT("25% warning"), Events.Num() == 1 && Events[0] == EMeridianDiveEvent::OxygenLow);
	TestTrue(TEXT("the HUD can say how long is left at this depth"), FMath::IsNearlyEqual(MeridianDive::SecondsLeftAtDepth(State, Params), State.OxygenSeconds / 1.5f));
	Events = Dive(State, true, 20.0f, false, 10.0f, Params);
	TestTrue(TEXT("10% warning"), Events.Num() == 1 && Events[0] == EMeridianDiveEvent::OxygenCritical);
	Events = Dive(State, true, 20.0f, false, 10.0f, Params);
	TestTrue(TEXT("then out of air (the caller recovers the diver)"), Events.Contains(EMeridianDiveEvent::OxygenOut));
	TestEqual(TEXT("never below zero"), State.OxygenSeconds, 0.0f);

	// An air station refills; warnings re-arm for the next dive.
	Dive(State, true, 20.0f, true, 3.0f, Params);
	TestEqual(TEXT("air station refills to full"), State.OxygenSeconds, 100.0f);
	Events = Dive(State, true, 20.0f, false, 34.0f, Params);
	TestTrue(TEXT("warnings re-armed after a refill"), Events.Num() == 1 && Events[0] == EMeridianDiveEvent::OxygenHalf);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMeridianDivePressureTest, "Meridian.Dive.PressureWarnsBeforeAscent", MERIDIAN_TEST_FLAGS)
bool FMeridianDivePressureTest::RunTest(const FString& Parameters)
{
	using namespace MeridianDiveTest;
	FMeridianDiveParams Params;
	Params.SafeDepthMetres = 40.0f;
	Params.PressureGraceSeconds = 4.0f;
	FMeridianDiveState State;
	MeridianDive::Refill(State, Params);

	TestEqual(TEXT("at the rating: fine"), Dive(State, true, 40.0f, false, 5.0f, Params).Num(), 0);
	TArray<EMeridianDiveEvent> Events = Dive(State, true, 45.0f, false, 2.0f, Params);
	TestTrue(TEXT("below the rating: one warning first"), Events.Num() == 1 && Events[0] == EMeridianDiveEvent::PressureWarning);
	Events = Dive(State, true, 38.0f, false, 1.0f, Params);
	TestEqual(TEXT("climbing back above clears it"), Events.Num(), 0);
	Events = Dive(State, true, 45.0f, false, 2.0f, Params);
	TestTrue(TEXT("going down again warns again"), Events.Num() == 1 && Events[0] == EMeridianDiveEvent::PressureWarning);
	Events = Dive(State, true, 45.0f, false, 2.5f, Params);
	TestTrue(TEXT("staying past the grace period forces the ascent"), Events.Contains(EMeridianDiveEvent::PressureAscent));
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
