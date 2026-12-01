#pragma once

#include "CoreMinimal.h"
#include "Core/MeridianResult.h"
#include "MeridianStealthTypes.generated.h"

/**
 * Detection states (ProjectBrief/DESIGN/Worlds/02_Last_Signal.md: "All detection states are readable and fair").
 * Unaware -> Suspicious -> Alerted, with hysteresis on the way down so the indicator never flickers.
 */
UENUM(BlueprintType)
enum class EMeridianAlertState : uint8
{
	Unaware,
	Suspicious,
	Alerted
};

/** Sensor tuning of a camera, drone or turret. Defaults favour readability over punishment. */
USTRUCT(BlueprintType)
struct MERIDIAN_API FMeridianDetectorParams
{
	GENERATED_BODY()

	/** Sensor range in cm. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stealth", meta = (ClampMin = "100"))
	float RangeCm = 1500.0f;

	/** Half-angle of the view cone. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stealth", meta = (ClampMin = "1", ClampMax = "89"))
	float HalfAngleDegrees = 30.0f;

	/** Seconds of continuous sight at mid range to go from 0 to fully alerted. Closer is faster, farther slower. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stealth", meta = (ClampMin = "0.1"))
	float SecondsToAlert = 1.6f;

	/** Seconds out of sight for full suspicion to drain away (after any alert hold). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stealth", meta = (ClampMin = "0.1"))
	float SecondsToForget = 3.0f;

	/** Suspicion (0-1) at which the state becomes Suspicious. Drops back to Unaware below half of it. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stealth", meta = (ClampMin = "0.05", ClampMax = "0.95"))
	float SuspiciousThreshold = 0.3f;

	/** Seconds an alert holds after the player was last seen, before suspicion starts draining. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stealth", meta = (ClampMin = "0"))
	float AlertHoldSeconds = 2.0f;
};

USTRUCT(BlueprintType)
struct MERIDIAN_API FMeridianDetectorState
{
	GENERATED_BODY()

	/** 0 = nothing noticed, 1 = alerted. */
	UPROPERTY(BlueprintReadOnly, Category = "Stealth")
	float Suspicion = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Stealth")
	EMeridianAlertState State = EMeridianAlertState::Unaware;

	/** Seconds since the player was last seen (alert hold). */
	UPROPERTY(BlueprintReadOnly, Category = "Stealth")
	float SecondsUnseen = 0.0f;
};

/** Signal Hijack effects (02_Last_Signal.md): one bounded, temporary effect per node. */
UENUM(BlueprintType)
enum class EMeridianHijackEffect : uint8
{
	CameraLoop,
	DoorUnlock,
	DroneReroute,
	Distraction,
	PowerCut
};

/** A hackable network node's rules state. */
USTRUCT(BlueprintType)
struct MERIDIAN_API FMeridianSignalNodeState
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hijack")
	EMeridianHijackEffect Effect = EMeridianHijackEffect::CameraLoop;

	/** Seconds the effect lasts (always temporary). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hijack", meta = (ClampMin = "1", ClampMax = "120"))
	float DurationSeconds = 15.0f;

	/** "A node must be exposed, powered and reachable." */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hijack")
	bool bPowered = true;

	/** False for isolated nodes (on a closed network segment). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hijack")
	bool bExposed = true;

	/** Game time at which the current hijack ends (0 = never hijacked). */
	double ActiveUntil = 0.0;
};

namespace MeridianStealth
{
	/** True if Target is inside the cone and range (line of sight is the caller's world query). */
	MERIDIAN_API bool IsInViewCone(const FVector& SensorLocation, const FVector& SensorForward, const FVector& Target, const FMeridianDetectorParams& Params);

	/** Suspicion gained per second while seen at Distance: 1.5x at point blank, 1x at mid range, 0.5x at the edge. */
	MERIDIAN_API float GainPerSecond(float DistanceCm, const FMeridianDetectorParams& Params);

	/**
	 * Advances a detector by DeltaSeconds. bSeen = in cone, in range and in line of sight (and the sensor is not
	 * hijacked). Returns the state after the update.
	 */
	MERIDIAN_API EMeridianAlertState Update(FMeridianDetectorState& State, bool bSeen, float DistanceCm, float DeltaSeconds, const FMeridianDetectorParams& Params);
}

namespace MeridianHijack
{
	/** Whether a node can be hijacked now: unpowered, isolated or already active nodes explain why not. */
	MERIDIAN_API FMeridianResult CanHijack(const FMeridianSignalNodeState& Node, double Now);

	/** Starts the effect; fails with the CanHijack reason. */
	MERIDIAN_API FMeridianResult Hijack(FMeridianSignalNodeState& Node, double Now);

	MERIDIAN_API bool IsActive(const FMeridianSignalNodeState& Node, double Now);

	/** Seconds left of the effect (0 when inactive). */
	MERIDIAN_API float GetRemaining(const FMeridianSignalNodeState& Node, double Now);
}
