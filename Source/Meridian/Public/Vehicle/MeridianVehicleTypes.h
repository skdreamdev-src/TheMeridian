#pragma once

#include "CoreMinimal.h"
#include "MeridianVehicleTypes.generated.h"

/**
 * Vehicle handling rules, kept free of actors so they can be unit tested (02_Core_Gameplay_Systems.md §1:
 * "vehicle-controlled" is one of the player's movement states).
 */

/** Pilot input from the driver's controls: Throttle and Turn in [-1, 1] (stick or WASD); Vertical in [-1, 1] (rise/sink). */
struct FMeridianPilotInput
{
	float Throttle = 0.0f;
	float Turn = 0.0f;
	float Vertical = 0.0f;
};

/**
 * Submersible handling (05_Project_Deep_Blue.md: "Submersible controls use accessible acceleration, turn rate,
 * vertical movement, braking and tether behavior"). Speeds in cm/s, accelerations in cm/s².
 */
USTRUCT(BlueprintType)
struct MERIDIAN_API FMeridianSubmersibleParams
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Vehicle", meta = (ClampMin = "10"))
	float MaxSpeed = 600.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Vehicle", meta = (ClampMin = "0"))
	float MaxReverseSpeed = 200.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Vehicle", meta = (ClampMin = "1"))
	float Acceleration = 250.0f;

	/** Throttle against the motion brakes at this rate. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Vehicle", meta = (ClampMin = "1"))
	float BrakeDeceleration = 600.0f;

	/** With no throttle the submersible coasts to a stop at this rate (water drag). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Vehicle", meta = (ClampMin = "1"))
	float Drag = 150.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Vehicle", meta = (ClampMin = "1"))
	float TurnRateDegrees = 50.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Vehicle", meta = (ClampMin = "1"))
	float VerticalSpeed = 220.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Vehicle", meta = (ClampMin = "1"))
	float VerticalAcceleration = 400.0f;

	/** Cable length from the winch; the submersible cannot go further (0 = no tether). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Vehicle", meta = (ClampMin = "0"))
	float TetherLengthCm = 3800.0f;
};

USTRUCT(BlueprintType)
struct MERIDIAN_API FMeridianSubmersibleState
{
	GENERATED_BODY()

	/** Signed forward speed (negative = reversing). */
	UPROPERTY(BlueprintReadOnly, Category = "Vehicle")
	float Speed = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Vehicle")
	float VerticalSpeed = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Vehicle")
	float Yaw = 0.0f;
};

namespace MeridianSubmersible
{
	/** Advances the handling model; returns this frame's world-space move before collision. */
	MERIDIAN_API FVector Step(FMeridianSubmersibleState& State, const FMeridianPilotInput& Input, const FMeridianSubmersibleParams& Params, float DeltaSeconds);

	/** Keeps Location inside the tether sphere around Anchor. True if it had to be held back. */
	MERIDIAN_API bool ClampToTether(FVector& Location, const FVector& Anchor, float LengthCm);

	/**
	 * Vehicle assist (autopilot): the input a careful pilot gives a craft at Location (heading and speed in State) to
	 * reach Waypoint: turn on the spot before going, never faster than it can brake to a stop at the waypoint, and hold
	 * there while the depth catches up.
	 */
	MERIDIAN_API FMeridianPilotInput Autopilot(const FVector& Location, const FMeridianSubmersibleState& State, const FVector& Waypoint,
		const FMeridianSubmersibleParams& Params);
}

/**
 * The Last Train's cab (06_The_Last_Train_Home.md: "The train can be driven directly only where it creates
 * meaningful gameplay"; Snow Pass: "weather, braking and route planning"). Distances in metres along the line,
 * speeds in km/h.
 */
USTRUCT(BlueprintType)
struct MERIDIAN_API FMeridianTrainDriveParams
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Train", meta = (ClampMin = "1"))
	float MaxSpeedKmh = 70.0f;

	/** km/h gained per second at full throttle. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Train", meta = (ClampMin = "0.1"))
	float AccelerationKmhPerSecond = 6.0f;

	/** km/h lost per second at full brake on dry rail. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Train", meta = (ClampMin = "0.1"))
	float BrakeKmhPerSecond = 12.0f;

	/** km/h lost per second when coasting. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Train", meta = (ClampMin = "0"))
	float CoastKmhPerSecond = 1.0f;

	/** Braking on the icy stretch is this fraction of the dry rate. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Train", meta = (ClampMin = "0.1", ClampMax = "1"))
	float IceBrakeFactor = 0.5f;

	/** Length of the line, in metres. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Train", meta = (ClampMin = "10"))
	float LineLengthMetres = 1600.0f;

	/** The slow stretch (the curve over the ice): its start and end along the line, and its limit. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Train")
	float LimitStartMetres = 700.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Train")
	float LimitEndMetres = 1000.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Train", meta = (ClampMin = "1"))
	float LimitKmh = 30.0f;

	/** Seconds over the limit inside the slow stretch before the wheels slip and the emergency brake goes on. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Train", meta = (ClampMin = "0"))
	float OverspeedGraceSeconds = 1.0f;

	/** Ice under the line (braking is weaker here). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Train")
	float IceStartMetres = 650.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Train")
	float IceEndMetres = 1000.0f;

	/** The platform: stop with the cab between these marks to arrive. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Train")
	float PlatformStartMetres = 1450.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Train")
	float PlatformEndMetres = 1550.0f;
};

UENUM(BlueprintType)
enum class EMeridianTrainDriveEvent : uint8
{
	None,
	/** Entered the slow stretch: the limit sign. */
	LimitAhead,
	/** Over the limit in the slow stretch for too long: the emergency brake. */
	WheelSlip,
	/** Stopped with the cab at the platform. */
	Arrived,
	/** Ran past the platform: the train stops and backs up to it. */
	Overshot
};

USTRUCT(BlueprintType)
struct MERIDIAN_API FMeridianTrainDriveState
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Train")
	float PositionMetres = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Train")
	float SpeedKmh = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Train")
	float SecondsOverLimit = 0.0f;

	/** The emergency brake holds until the train has stopped. */
	UPROPERTY(BlueprintReadOnly, Category = "Train")
	bool bEmergencyBrake = false;

	/** Backing up to the platform after an overshoot (automatic, slow). */
	UPROPERTY(BlueprintReadOnly, Category = "Train")
	bool bReversingToPlatform = false;

	UPROPERTY(BlueprintReadOnly, Category = "Train")
	bool bWarnedLimit = false;

	UPROPERTY(BlueprintReadOnly, Category = "Train")
	bool bArrived = false;

	UPROPERTY(BlueprintReadOnly, Category = "Train")
	int32 WheelSlips = 0;
};

namespace MeridianTrainDrive
{
	/** The speed limit at Position (the line speed outside the slow stretch). */
	MERIDIAN_API float LimitAt(const FMeridianTrainDriveParams& Params, float PositionMetres);

	MERIDIAN_API bool IsOnIce(const FMeridianTrainDriveParams& Params, float PositionMetres);

	/**
	 * Advances the train. Throttle in [0, 1], Brake in [0, 1] (both at once: the brake wins). Returns at most one
	 * event per call. The train never leaves the line and never derails: overspeed costs time, not progress.
	 */
	MERIDIAN_API EMeridianTrainDriveEvent Step(FMeridianTrainDriveState& State, float Throttle, float Brake, const FMeridianTrainDriveParams& Params,
		float DeltaSeconds);

	/** Vehicle assist: the throttle and brake a careful driver would use here (keeps under each limit, stops at the platform). */
	MERIDIAN_API void Assist(const FMeridianTrainDriveState& State, const FMeridianTrainDriveParams& Params, float& OutThrottle, float& OutBrake);
}
