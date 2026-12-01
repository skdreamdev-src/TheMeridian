#include "Tests/MeridianTestHelpers.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Dream/MeridianGravityRoom.h"

/**
 * Real gravity and timed challenges (decision 0018 G1-G4): the view and the controls follow the player's own gravity,
 * a smooth turn rolls rather than tumbles, and the timing assist changes only the limit.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMeridianGravityRulesTest, "Meridian.Dream.RealGravityFollowsTheFloor", MERIDIAN_TEST_FLAGS)
bool FMeridianGravityRulesTest::RunTest(const FString& Parameters)
{
	const FVector Up(0, 0, 1);
	const FVector Side(0, 1, 0);

	// Normal gravity changes nothing.
	const FRotator Look(-20.0f, 35.0f, 0.0f);
	TestTrue(TEXT("down: relative = world"), MeridianGravity::ToGravityRelative(Look, FVector::DownVector).Equals(Look, 0.01f));

	// Round trips for turned gravity.
	for (const FVector& Gravity : { Up, Side, FVector(1, 0, 0) })
	{
		const FRotator Relative = MeridianGravity::ToGravityRelative(Look, Gravity);
		const FRotator Back = MeridianGravity::ToWorld(Relative, Gravity);
		TestTrue(*FString::Printf(TEXT("round trip under gravity (%.0f, %.0f, %.0f)"), Gravity.X, Gravity.Y, Gravity.Z),
			Back.Quaternion().Equals(Look.Quaternion(), 1.0e-4f) || Back.Quaternion().Equals(-Look.Quaternion(), 1.0e-4f));
	}

	// On the ceiling, "forward" (as the character computes it) is the way the camera looks, flat along the ceiling.
	const FRotator UpsideDownView(0.0f, 0.0f, 180.0f); // looking along +X, rolled over with the floor
	const FRotator OnFloor = MeridianGravity::ToGravityRelative(UpsideDownView, Up);
	const FVector Forward = FRotationMatrix(MeridianGravity::ToWorld(FRotator(0.0f, OnFloor.Yaw, 0.0f), Up)).GetUnitAxis(EAxis::X);
	TestTrue(TEXT("ceiling forward follows the view (+X)"), Forward.Equals(FVector(1, 0, 0), 0.01f));

	// A smooth turn from down to up rolls about the view's forward: halfway, gravity is sideways (never through the
	// view direction), and it ends exactly on the target.
	const FVector Half = MeridianGravity::Blend(FVector::DownVector, Up, 0.5f, FVector(1, 0, 0));
	TestTrue(TEXT("halfway is perpendicular to the view and to the old gravity"), FMath::Abs(Half.X) < 0.01f && FMath::Abs(Half.Z) < 0.01f);
	TestTrue(TEXT("the end is the target"), MeridianGravity::Blend(FVector::DownVector, Up, 1.0f, FVector(1, 0, 0)).Equals(Up, 0.001f));
	TestTrue(TEXT("the start is the old gravity"), MeridianGravity::Blend(FVector::DownVector, Up, 0.0f, FVector(1, 0, 0)).Equals(FVector::DownVector, 0.001f));
	TestTrue(TEXT("a quarter turn blends in its own plane"), MeridianGravity::Blend(FVector::DownVector, Side, 0.5f, FVector(1, 0, 0))
		.Equals(FVector(0.0f, UE_INV_SQRT_2, -UE_INV_SQRT_2), 0.01f));

	// Timing assist: only the limit changes; untimed has none.
	TestEqual(TEXT("standard"), MeridianTrial::LimitFor(14.0f, EMeridianTimingAssist::Standard), 14.0f);
	TestEqual(TEXT("relaxed: +50%"), MeridianTrial::LimitFor(14.0f, EMeridianTimingAssist::Relaxed), 21.0f);
	TestEqual(TEXT("untimed: no limit"), MeridianTrial::LimitFor(14.0f, EMeridianTimingAssist::Untimed), 0.0f);
	TestEqual(TEXT("best time in tenths, rounded up"), MeridianTrial::ToTenths(8.41f), 85);
	TestEqual(TEXT("an exact tenth stays"), MeridianTrial::ToTenths(8.4f), 84);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
