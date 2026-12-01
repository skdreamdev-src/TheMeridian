#include "Stealth/MeridianStealthTypes.h"

namespace MeridianStealth
{
	bool IsInViewCone(const FVector& SensorLocation, const FVector& SensorForward, const FVector& Target, const FMeridianDetectorParams& Params)
	{
		const FVector ToTarget = Target - SensorLocation;
		const float Distance = ToTarget.Size();
		if (Distance > Params.RangeCm)
		{
			return false;
		}
		if (Distance < KINDA_SMALL_NUMBER)
		{
			return true;
		}
		const float CosAngle = FVector::DotProduct(ToTarget / Distance, SensorForward.GetSafeNormal());
		return CosAngle >= FMath::Cos(FMath::DegreesToRadians(Params.HalfAngleDegrees));
	}

	float GainPerSecond(float DistanceCm, const FMeridianDetectorParams& Params)
	{
		const float Normalised = FMath::Clamp(DistanceCm / FMath::Max(Params.RangeCm, 1.0f), 0.0f, 1.0f);
		const float DistanceFactor = FMath::Lerp(1.5f, 0.5f, Normalised); // 1.0 at mid range
		return DistanceFactor / FMath::Max(Params.SecondsToAlert, 0.1f);
	}

	EMeridianAlertState Update(FMeridianDetectorState& State, bool bSeen, float DistanceCm, float DeltaSeconds, const FMeridianDetectorParams& Params)
	{
		const float Dt = FMath::Max(DeltaSeconds, 0.0f);
		if (bSeen)
		{
			State.SecondsUnseen = 0.0f;
			State.Suspicion = FMath::Min(1.0f, State.Suspicion + GainPerSecond(DistanceCm, Params) * Dt);
		}
		else
		{
			State.SecondsUnseen += Dt;
			const bool bHolding = State.State == EMeridianAlertState::Alerted && State.SecondsUnseen < Params.AlertHoldSeconds;
			if (!bHolding)
			{
				State.Suspicion = FMath::Max(0.0f, State.Suspicion - Dt / FMath::Max(Params.SecondsToForget, 0.1f));
			}
		}

		// Up: thresholds. Down: hysteresis so the readout never flickers at a boundary.
		if (State.Suspicion >= 1.0f)
		{
			State.State = EMeridianAlertState::Alerted;
		}
		else if (State.State == EMeridianAlertState::Alerted)
		{
			if (State.Suspicion < Params.SuspiciousThreshold)
			{
				State.State = EMeridianAlertState::Suspicious;
			}
		}
		else if (State.Suspicion >= Params.SuspiciousThreshold)
		{
			State.State = EMeridianAlertState::Suspicious;
		}
		else if (State.State == EMeridianAlertState::Suspicious && State.Suspicion < Params.SuspiciousThreshold * 0.5f)
		{
			State.State = EMeridianAlertState::Unaware;
		}
		return State.State;
	}
}

namespace MeridianHijack
{
	FMeridianResult CanHijack(const FMeridianSignalNodeState& Node, double Now)
	{
		if (!Node.bPowered)
		{
			return FMeridianResult::Fail(EMeridianReason::HijackNodeUnpowered, TEXT("the node has no power"));
		}
		if (!Node.bExposed)
		{
			return FMeridianResult::Fail(EMeridianReason::HijackNodeIsolated, TEXT("the node is on an isolated network segment"));
		}
		if (IsActive(Node, Now))
		{
			return FMeridianResult::Fail(EMeridianReason::HijackAlreadyActive, TEXT("the node is already hijacked"));
		}
		return FMeridianResult::Ok();
	}

	FMeridianResult Hijack(FMeridianSignalNodeState& Node, double Now)
	{
		const FMeridianResult Check = CanHijack(Node, Now);
		if (Check.IsOk())
		{
			Node.ActiveUntil = Now + FMath::Clamp(Node.DurationSeconds, 1.0f, 120.0f);
		}
		return Check;
	}

	bool IsActive(const FMeridianSignalNodeState& Node, double Now)
	{
		return Node.ActiveUntil > Now;
	}

	float GetRemaining(const FMeridianSignalNodeState& Node, double Now)
	{
		return static_cast<float>(FMath::Max(0.0, Node.ActiveUntil - Now));
	}
}
