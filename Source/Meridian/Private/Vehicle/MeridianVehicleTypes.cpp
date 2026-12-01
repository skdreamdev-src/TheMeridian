#include "Vehicle/MeridianVehicleTypes.h"

namespace MeridianSubmersible
{
	FVector Step(FMeridianSubmersibleState& State, const FMeridianPilotInput& Input, const FMeridianSubmersibleParams& Params, float DeltaSeconds)
	{
		const float Dt = FMath::Max(DeltaSeconds, 0.0f);
		const float Throttle = FMath::Clamp(Input.Throttle, -1.0f, 1.0f);
		const float Turn = FMath::Clamp(Input.Turn, -1.0f, 1.0f);
		const float Vertical = FMath::Clamp(Input.Vertical, -1.0f, 1.0f);

		State.Yaw = FRotator::NormalizeAxis(State.Yaw + Turn * Params.TurnRateDegrees * Dt);
		if (FMath::IsNearlyZero(Throttle, 0.01f))
		{
			State.Speed = FMath::FInterpConstantTo(State.Speed, 0.0f, Dt, Params.Drag); // coasts to a stop
		}
		else if (State.Speed * Throttle < 0.0f)
		{
			State.Speed = FMath::FInterpConstantTo(State.Speed, 0.0f, Dt, Params.BrakeDeceleration); // throttle against the motion brakes
		}
		else
		{
			const float Target = Throttle > 0.0f ? Throttle * Params.MaxSpeed : Throttle * Params.MaxReverseSpeed;
			State.Speed = FMath::FInterpConstantTo(State.Speed, Target, Dt, Params.Acceleration);
		}
		State.VerticalSpeed = FMath::FInterpConstantTo(State.VerticalSpeed, Vertical * Params.VerticalSpeed, Dt, Params.VerticalAcceleration);

		const FVector Forward = FRotator(0.0f, State.Yaw, 0.0f).Vector();
		return (Forward * State.Speed + FVector::UpVector * State.VerticalSpeed) * Dt;
	}

	bool ClampToTether(FVector& Location, const FVector& Anchor, float LengthCm)
	{
		if (LengthCm <= 0.0f)
		{
			return false;
		}
		const FVector Offset = Location - Anchor;
		if (Offset.SizeSquared() <= FMath::Square(LengthCm))
		{
			return false;
		}
		Location = Anchor + Offset.GetSafeNormal() * LengthCm;
		return true;
	}

	FMeridianPilotInput Autopilot(const FVector& Location, const FMeridianSubmersibleState& State, const FVector& Waypoint,
		const FMeridianSubmersibleParams& Params)
	{
		constexpr float Arrived = 40.0f;
		FMeridianPilotInput Input;
		const FVector To = Waypoint - Location;
		const float Distance2D = To.Size2D();
		float Desired = 0.0f;
		if (Distance2D > Arrived)
		{
			const float Delta = FRotator::NormalizeAxis(To.Rotation().Yaw - State.Yaw);
			Input.Turn = FMath::Clamp(Delta / 25.0f, -1.0f, 1.0f);
			if (FMath::Abs(Delta) < 30.0f)
			{
				// Turn on the spot first, then go, and never faster than the brakes can stop it at the waypoint.
				Desired = FMath::Min(Params.MaxSpeed, 0.7f * FMath::Sqrt(2.0f * Params.BrakeDeceleration * (Distance2D - Arrived)));
			}
		}
		if (State.Speed > Desired + 15.0f)
		{
			Input.Throttle = -1.0f; // against the motion: the brake
		}
		else if (State.Speed < Desired - 15.0f)
		{
			Input.Throttle = 1.0f;
		}
		Input.Vertical = FMath::Clamp(To.Z / 150.0f, -1.0f, 1.0f);
		return Input;
	}
}

namespace MeridianTrainDrive
{
	namespace
	{
		/** The highest speed (km/h) from which the train can still slow to ToKmh within DistanceMetres at RateKmhPerSecond. */
		float SpeedToSlowWithin(float ToKmh, float DistanceMetres, float RateKmhPerSecond)
		{
			const float Decel = RateKmhPerSecond / 3.6f; // m/s²
			const float To = ToKmh / 3.6f;
			return 3.6f * FMath::Sqrt(FMath::Square(To) + 2.0f * Decel * FMath::Max(DistanceMetres, 0.0f));
		}

		float PlatformCentre(const FMeridianTrainDriveParams& Params)
		{
			return (Params.PlatformStartMetres + Params.PlatformEndMetres) * 0.5f;
		}
	}

	float LimitAt(const FMeridianTrainDriveParams& Params, float PositionMetres)
	{
		return PositionMetres >= Params.LimitStartMetres && PositionMetres <= Params.LimitEndMetres ? Params.LimitKmh : Params.MaxSpeedKmh;
	}

	bool IsOnIce(const FMeridianTrainDriveParams& Params, float PositionMetres)
	{
		return PositionMetres >= Params.IceStartMetres && PositionMetres <= Params.IceEndMetres;
	}

	EMeridianTrainDriveEvent Step(FMeridianTrainDriveState& State, float Throttle, float Brake, const FMeridianTrainDriveParams& Params, float DeltaSeconds)
	{
		if (State.bArrived)
		{
			return EMeridianTrainDriveEvent::None;
		}
		const float Dt = FMath::Max(DeltaSeconds, 0.0f);
		Throttle = FMath::Clamp(Throttle, 0.0f, 1.0f);
		Brake = FMath::Clamp(Brake, 0.0f, 1.0f);

		if (State.bReversingToPlatform)
		{
			// Mara backs the train up to the platform at walking pace.
			const float Target = PlatformCentre(Params);
			constexpr float BackKmh = 8.0f;
			State.SpeedKmh = -BackKmh;
			State.PositionMetres = FMath::Max(Target, State.PositionMetres - BackKmh / 3.6f * Dt);
			if (State.PositionMetres <= Target + KINDA_SMALL_NUMBER)
			{
				State.SpeedKmh = 0.0f;
				State.bReversingToPlatform = false;
				State.bArrived = true;
				return EMeridianTrainDriveEvent::Arrived;
			}
			return EMeridianTrainDriveEvent::None;
		}

		const float BrakeRate = Params.BrakeKmhPerSecond * (IsOnIce(Params, State.PositionMetres) ? Params.IceBrakeFactor : 1.0f);
		if (State.bEmergencyBrake)
		{
			// Sand on the rails: the emergency brake bites even on ice.
			State.SpeedKmh = FMath::Max(0.0f, State.SpeedKmh - Params.BrakeKmhPerSecond * 1.5f * Dt);
			if (State.SpeedKmh <= 0.0f)
			{
				State.bEmergencyBrake = false;
				State.SecondsOverLimit = 0.0f;
			}
		}
		else if (Brake > 0.0f)
		{
			State.SpeedKmh = FMath::Max(0.0f, State.SpeedKmh - BrakeRate * Brake * Dt);
		}
		else if (Throttle > 0.0f)
		{
			State.SpeedKmh = FMath::Min(Params.MaxSpeedKmh, State.SpeedKmh + Params.AccelerationKmhPerSecond * Throttle * Dt);
		}
		else
		{
			State.SpeedKmh = FMath::Max(0.0f, State.SpeedKmh - Params.CoastKmhPerSecond * Dt);
		}

		State.PositionMetres += State.SpeedKmh / 3.6f * Dt;
		if (State.PositionMetres >= Params.LineLengthMetres)
		{
			State.PositionMetres = Params.LineLengthMetres; // the buffer stop at the end of the line
			State.SpeedKmh = 0.0f;
		}

		EMeridianTrainDriveEvent Event = EMeridianTrainDriveEvent::None;
		if (!State.bWarnedLimit && State.PositionMetres >= Params.LimitStartMetres - 150.0f)
		{
			State.bWarnedLimit = true;
			Event = EMeridianTrainDriveEvent::LimitAhead;
		}

		const bool bInLimit = State.PositionMetres >= Params.LimitStartMetres && State.PositionMetres <= Params.LimitEndMetres;
		if (bInLimit && !State.bEmergencyBrake && State.SpeedKmh > Params.LimitKmh + 0.5f)
		{
			State.SecondsOverLimit += Dt;
			if (State.SecondsOverLimit >= Params.OverspeedGraceSeconds)
			{
				State.bEmergencyBrake = true;
				++State.WheelSlips;
				return EMeridianTrainDriveEvent::WheelSlip;
			}
		}
		else if (!State.bEmergencyBrake)
		{
			State.SecondsOverLimit = 0.0f;
		}

		if (State.SpeedKmh <= 0.05f && !State.bEmergencyBrake)
		{
			if (State.PositionMetres >= Params.PlatformStartMetres && State.PositionMetres <= Params.PlatformEndMetres)
			{
				State.SpeedKmh = 0.0f;
				State.bArrived = true;
				return EMeridianTrainDriveEvent::Arrived;
			}
			if (State.PositionMetres > Params.PlatformEndMetres)
			{
				State.bReversingToPlatform = true;
				return EMeridianTrainDriveEvent::Overshot;
			}
		}
		return Event;
	}

	void Assist(const FMeridianTrainDriveState& State, const FMeridianTrainDriveParams& Params, float& OutThrottle, float& OutBrake)
	{
		OutThrottle = 0.0f;
		OutBrake = 0.0f;
		if (State.bArrived || State.bReversingToPlatform || State.bEmergencyBrake)
		{
			return;
		}
		const float Position = State.PositionMetres;
		const float Speed = State.SpeedKmh;
		const float IceRate = Params.BrakeKmhPerSecond * Params.IceBrakeFactor;
		float Target = Params.MaxSpeedKmh;

		// The slow stretch: be at a safe margin under its limit before it starts, planning for ice-weak brakes.
		const float SafeLimit = Params.LimitKmh * 0.85f;
		if (Position < Params.LimitEndMetres)
		{
			Target = FMath::Min(Target, Position >= Params.LimitStartMetres ? SafeLimit
				: SpeedToSlowWithin(SafeLimit, Params.LimitStartMetres - Position - 20.0f, IceRate) * 0.9f);
		}

		// The platform: stop at its centre (creeping the last few metres).
		const float ToStop = PlatformCentre(Params) - Position;
		Target = FMath::Min(Target, ToStop > 3.0f ? FMath::Max(5.0f, SpeedToSlowWithin(0.0f, ToStop - 3.0f, IceRate) * 0.9f) : 0.0f);

		if (Speed > Target + 0.3f)
		{
			OutBrake = FMath::Clamp((Speed - Target) / 3.0f, 0.3f, 1.0f);
		}
		else if (Speed < Target - 1.0f)
		{
			OutThrottle = 1.0f;
		}
	}
}
