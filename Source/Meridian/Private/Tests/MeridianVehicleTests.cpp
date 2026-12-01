#include "Tests/MeridianTestHelpers.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Save/MeridianSaveCodec.h"
#include "Save/MeridianSaveTypes.h"
#include "Vehicle/MeridianVehicleTypes.h"

/**
 * Vehicles (decision 0018): the submersible's handling, tether and autopilot (05_Project_Deep_Blue.md "accessible
 * acceleration, turn rate, vertical movement, braking and tether behavior"), and the Last Train's cab on the Snow Pass
 * (06_The_Last_Train_Home.md "weather, braking and route planning"). The rules are pure, so they are tested here
 * without a world; the autoplay drives the real actors.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMeridianSubmersibleTest, "Meridian.Vehicle.SubmersibleHandling", MERIDIAN_TEST_FLAGS)
bool FMeridianSubmersibleTest::RunTest(const FString& Parameters)
{
	const FMeridianSubmersibleParams Params;
	constexpr float Dt = 1.0f / 60.0f;
	auto Run = [Dt](FMeridianSubmersibleState& State, const FMeridianPilotInput& Input, const FMeridianSubmersibleParams& P, float Seconds)
	{
		FVector Moved = FVector::ZeroVector;
		for (float T = 0.0f; T < Seconds; T += Dt)
		{
			Moved += MeridianSubmersible::Step(State, Input, P, Dt);
		}
		return Moved;
	};

	// Acceleration is gradual and bounded.
	FMeridianSubmersibleState State;
	FMeridianPilotInput Ahead;
	Ahead.Throttle = 1.0f;
	Run(State, Ahead, Params, 1.0f);
	TestTrue(TEXT("one second of throttle: still accelerating"), State.Speed > 200.0f && State.Speed < Params.MaxSpeed);
	Run(State, Ahead, Params, 5.0f);
	TestEqual(TEXT("top speed is the limit"), State.Speed, Params.MaxSpeed, 0.01f);

	// Throttle against the motion brakes faster than coasting.
	FMeridianSubmersibleState Braking = State;
	FMeridianSubmersibleState Coasting = State;
	FMeridianPilotInput Back;
	Back.Throttle = -1.0f;
	Run(Braking, Back, Params, 0.5f);
	Run(Coasting, FMeridianPilotInput(), Params, 0.5f);
	TestTrue(TEXT("braking slows faster than coasting"), Braking.Speed < Coasting.Speed && Coasting.Speed < Params.MaxSpeed);
	Run(Coasting, FMeridianPilotInput(), Params, 10.0f);
	TestEqual(TEXT("with no throttle it coasts to a stop"), Coasting.Speed, 0.0f, 0.01f);

	// Turn rate and vertical speed are bounded.
	FMeridianSubmersibleState Turning;
	FMeridianPilotInput Turn;
	Turn.Turn = 1.0f;
	Run(Turning, Turn, Params, 1.0f);
	TestEqual(TEXT("one second of full turn"), Turning.Yaw, Params.TurnRateDegrees, 1.5f);
	FMeridianSubmersibleState Sinking;
	FMeridianPilotInput Sink;
	Sink.Vertical = -1.0f;
	const FVector Down = Run(Sinking, Sink, Params, 3.0f);
	TestTrue(TEXT("sinks, no faster than its vertical speed"), Down.Z < -300.0f && FMath::Abs(Sinking.VerticalSpeed) <= Params.VerticalSpeed + 0.01f);

	// Tether: never further than its length from the winch.
	FVector Far(10000.0f, 0.0f, 0.0f);
	TestTrue(TEXT("held at the end of the tether"), MeridianSubmersible::ClampToTether(Far, FVector::ZeroVector, 3800.0f));
	TestEqual(TEXT("exactly the tether length"), Far.Size(), 3800.0, 0.01);
	FVector Near(100.0f, 0.0f, 0.0f);
	TestFalse(TEXT("inside the tether nothing changes"), MeridianSubmersible::ClampToTether(Near, FVector::ZeroVector, 3800.0f));
	TestFalse(TEXT("no tether, no limit"), MeridianSubmersible::ClampToTether(Far, FVector::ZeroVector, 0.0f));

	// Autopilot (vehicle assist) flies the authored canyon route (the map's AssistRoute) to the dock with no help.
	const TArray<FVector> Route = { FVector(5900, -300, -1390), FVector(6150, 450, -2200), FVector(6550, 450, -3900), FVector(6880, 0, -4250) };
	FMeridianSubmersibleState Auto;
	FVector Location(5400.0f, -650.0f, -1390.0f);
	int32 Waypoint = 0;
	bool bDocked = false;
	float WidestInCanyon = 0.0f;
	for (int32 Frame = 0; Frame < 60 * 90 && !bDocked; ++Frame)
	{
		if (Waypoint < Route.Num() - 1 && FVector::Dist(Location, Route[Waypoint]) < 150.0f)
		{
			++Waypoint;
		}
		Location += MeridianSubmersible::Step(Auto, MeridianSubmersible::Autopilot(Location, Auto, Route[Waypoint], Params), Params, Dt);
		bDocked = FVector::Dist(Location, Route.Last()) <= 250.0f;
		if (Location.X > 5600.0f)
		{
			WidestInCanyon = FMath::Max(WidestInCanyon, FMath::Abs(static_cast<float>(Location.Y)));
		}
	}
	TestTrue(TEXT("the autopilot reaches the dock within 90 s"), bDocked);
	// The canyon walls stand at |Y| = 800 and the hull is up to 150 cm from its centre: it must stay well inside.
	TestTrue(*FString::Printf(TEXT("the autopilot stays clear of the canyon walls (widest |Y| %.0f cm)"), WidestInCanyon), WidestInCanyon < 600.0f);

	// It brakes into a waypoint rather than coasting past it.
	FMeridianSubmersibleState Fast;
	Fast.Speed = Params.MaxSpeed;
	const FMeridianPilotInput Approach = MeridianSubmersible::Autopilot(FVector::ZeroVector, Fast, FVector(300.0f, 0.0f, 0.0f), Params);
	TestTrue(TEXT("at top speed three metres out, the autopilot brakes"), Approach.Throttle < 0.0f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMeridianTrainDriveTest, "Meridian.Vehicle.TrainDriving", MERIDIAN_TEST_FLAGS)
bool FMeridianTrainDriveTest::RunTest(const FString& Parameters)
{
	const FMeridianTrainDriveParams Params;
	constexpr float Dt = 1.0f / 30.0f;
	auto Drive = [Dt, &Params](FMeridianTrainDriveState& State, TFunction<void(const FMeridianTrainDriveState&, float&, float&)> Driver, float MaxSeconds,
		TArray<EMeridianTrainDriveEvent>& Events)
	{
		for (float T = 0.0f; T < MaxSeconds && !State.bArrived; T += Dt)
		{
			float Throttle = 0.0f;
			float Brake = 0.0f;
			Driver(State, Throttle, Brake);
			const EMeridianTrainDriveEvent Event = MeridianTrainDrive::Step(State, Throttle, Brake, Params, Dt);
			if (Event != EMeridianTrainDriveEvent::None)
			{
				Events.Add(Event);
			}
		}
	};

	// Full power all the way: the limit sign is announced, the wheels slip on the curve, the emergency brake stops the
	// train (nothing worse), and the run is never lost: the train goes on and, running past the platform, is backed up to it.
	FMeridianTrainDriveState Reckless;
	TArray<EMeridianTrainDriveEvent> RecklessEvents;
	Drive(Reckless, [](const FMeridianTrainDriveState&, float& Throttle, float&) { Throttle = 1.0f; }, 600.0f, RecklessEvents);
	TestTrue(TEXT("the limit is announced before the curve"), RecklessEvents.Contains(EMeridianTrainDriveEvent::LimitAhead));
	TestTrue(TEXT("too fast on the curve: the wheels slip"), RecklessEvents.Contains(EMeridianTrainDriveEvent::WheelSlip) && Reckless.WheelSlips >= 1);
	TestTrue(TEXT("running past the platform, the train is backed up to it"), RecklessEvents.Contains(EMeridianTrainDriveEvent::Overshot));
	TestTrue(TEXT("and still arrives"), Reckless.bArrived && Reckless.PositionMetres >= Params.PlatformStartMetres && Reckless.PositionMetres <= Params.PlatformEndMetres);

	// The emergency brake holds until the train has stopped, then releases.
	FMeridianTrainDriveState Slip;
	Slip.PositionMetres = Params.LimitStartMetres + 10.0f;
	Slip.SpeedKmh = Params.LimitKmh + 15.0f;
	for (float T = 0.0f; T < Params.OverspeedGraceSeconds + 0.1f; T += Dt)
	{
		MeridianTrainDrive::Step(Slip, 1.0f, 0.0f, Params, Dt);
	}
	TestTrue(TEXT("overspeed on the curve applies the emergency brake"), Slip.bEmergencyBrake);
	for (float T = 0.0f; T < 10.0f && Slip.bEmergencyBrake; T += Dt)
	{
		MeridianTrainDrive::Step(Slip, 1.0f, 0.0f, Params, Dt); // power is ignored while it holds
	}
	TestTrue(TEXT("it stops the train, then releases"), !Slip.bEmergencyBrake && Slip.SpeedKmh < 1.0f);

	// Ice: the same brake does half as much.
	FMeridianTrainDriveState Dry;
	Dry.PositionMetres = 100.0f;
	Dry.SpeedKmh = 40.0f;
	FMeridianTrainDriveState Icy = Dry;
	Icy.PositionMetres = Params.IceStartMetres + 5.0f;
	MeridianTrainDrive::Step(Dry, 0.0f, 1.0f, Params, 1.0f);
	MeridianTrainDrive::Step(Icy, 0.0f, 1.0f, Params, 1.0f);
	TestEqual(TEXT("dry rail: full braking"), 40.0f - Dry.SpeedKmh, Params.BrakeKmhPerSecond, 0.01f);
	TestEqual(TEXT("ice: weaker braking"), 40.0f - Icy.SpeedKmh, Params.BrakeKmhPerSecond * Params.IceBrakeFactor, 0.01f);

	// Vehicle assist drives the whole line: no wheel slip, stopped at the platform.
	FMeridianTrainDriveState Assisted;
	TArray<EMeridianTrainDriveEvent> AssistEvents;
	Drive(Assisted, [&Params](const FMeridianTrainDriveState& S, float& Throttle, float& Brake) { MeridianTrainDrive::Assist(S, Params, Throttle, Brake); }, 600.0f, AssistEvents);
	TestTrue(TEXT("assist arrives at the platform"), Assisted.bArrived && Assisted.PositionMetres >= Params.PlatformStartMetres
		&& Assisted.PositionMetres <= Params.PlatformEndMetres);
	TestEqual(TEXT("assist never slips"), Assisted.WheelSlips, 0);
	TestFalse(TEXT("assist never overshoots"), AssistEvents.Contains(EMeridianTrainDriveEvent::Overshot));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMeridianSaveV4Test, "Meridian.Save.V3ToV4AddsAssists", MERIDIAN_TEST_FLAGS)
bool FMeridianSaveV4Test::RunTest(const FString& Parameters)
{
	using namespace MeridianTest;
	TestEqual(TEXT("current is 4"), MeridianSave::CurrentSchemaVersion, 4);
	FMeridianSaveData V3 = MeridianSave::MakeNewProfile(TEXT("Older"));
	V3.SchemaVersion = 3;
	V3.Settings.Accessibility.ColourVision = EMeridianColourVision::RedGreen;    // existed in v3 -> keep
	V3.Settings.Accessibility.bVehicleAssist = true;                              // v4 field -> default
	V3.Settings.Accessibility.TimingAssist = EMeridianTimingAssist::Untimed;      // v4 field -> default
	V3.Settings.Accessibility.bInstantGravityTurns = true;                        // v4 field -> default
	ExpectResult(*this, TEXT("v3 -> v4"), MeridianSave::Migrate(V3), EMeridianReason::None);
	TestEqual(TEXT("now current"), V3.SchemaVersion, MeridianSave::CurrentSchemaVersion);
	TestEqual(TEXT("v3 colour vision kept"), V3.Settings.Accessibility.ColourVision, EMeridianColourVision::RedGreen);
	TestFalse(TEXT("vehicle assist off"), V3.Settings.Accessibility.bVehicleAssist);
	TestEqual(TEXT("standard timing"), V3.Settings.Accessibility.TimingAssist, EMeridianTimingAssist::Standard);
	TestFalse(TEXT("gravity turns roll"), V3.Settings.Accessibility.bInstantGravityTurns);
	ExpectResult(*this, TEXT("the migrated save validates"), MeridianSave::Validate(V3), EMeridianReason::None);

	// Round trip: the new assists survive encode/decode.
	FMeridianSaveData V4 = MeridianSave::MakeNewProfile(TEXT("Current"));
	V4.Settings.Accessibility.bVehicleAssist = true;
	V4.Settings.Accessibility.TimingAssist = EMeridianTimingAssist::Relaxed;
	V4.Settings.Accessibility.bInstantGravityTurns = true;
	TArray<uint8> Bytes;
	ExpectResult(*this, TEXT("encode"), MeridianSave::Encode(V4, Bytes), EMeridianReason::None);
	FMeridianSaveData Back;
	ExpectResult(*this, TEXT("decode"), MeridianSave::Decode(Bytes, Back), EMeridianReason::None);
	TestTrue(TEXT("assists kept"), Back.Settings.Accessibility.bVehicleAssist && Back.Settings.Accessibility.bInstantGravityTurns
		&& Back.Settings.Accessibility.TimingAssist == EMeridianTimingAssist::Relaxed);

	// An out-of-range timing value is rejected.
	FMeridianSaveData Bad = MeridianSave::MakeNewProfile(TEXT("Bad"));
	Bad.Settings.Accessibility.TimingAssist = static_cast<EMeridianTimingAssist>(9);
	ExpectResult(*this, TEXT("invalid timing assist"), MeridianSave::Validate(Bad), EMeridianReason::SaveValidationFailed);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
