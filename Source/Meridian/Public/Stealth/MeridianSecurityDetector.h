#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Game/MeridianGameplayActions.h"
#include "Stealth/MeridianStealthTypes.h"
#include "MeridianSecurityDetector.generated.h"

class UStaticMeshComponent;
class USoundBase;

/**
 * Security camera or patrol drone (02_Last_Signal.md "Enemies and threats"): a view cone with range, an
 * optional sweep or waypoint patrol, line of sight, and the readable suspicion model (MeridianStealth).
 * Fully alerted, it plays its alert cue, runs OnAlertActions and returns the player to RecoveryLocation:
 * a detection costs position, never progress. Signal Hijack can blind or distract it for a bounded time.
 */
UCLASS()
class MERIDIAN_API AMeridianSecurityDetector : public AActor
{
	GENERATED_BODY()

public:
	AMeridianSecurityDetector();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Meridian")
	TObjectPtr<UStaticMeshComponent> Body;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Stealth")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Stealth")
	FMeridianDetectorParams Params;

	/** Sweep amplitude around the placed yaw (0 = fixed). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Stealth")
	float SweepDegrees = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Stealth", meta = (ClampMin = "1"))
	float SweepPeriodSeconds = 6.0f;

	/** World-space patrol waypoints, travelled back and forth (empty = stationary). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Stealth")
	TArray<FVector> PatrolPoints;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Stealth", meta = (ClampMin = "10"))
	float PatrolSpeed = 250.0f;

	/** Downward tilt of the sensor in degrees (cameras look down at the street). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Stealth")
	float SensorPitchDegrees = -20.0f;

	/** Where a detected player is returned to. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Stealth")
	FVector RecoveryLocation = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Stealth")
	float RecoveryYaw = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Stealth")
	TArray<FMeridianGameplayAction> OnAlertActions;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Stealth")
	TSoftObjectPtr<USoundBase> AlertSound;

	/** Shown on detection instead of the security default (e.g. the House's presence). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Stealth")
	FText AlertMessage;

	/** Played while patrolling, every MovementCueInterval seconds (footsteps: the presence is learnable by sound). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Stealth")
	TSoftObjectPtr<USoundBase> MovementCueSound;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Stealth", meta = (ClampMin = "0.5"))
	float MovementCueInterval = 2.5f;

	/**
	 * Follows the House reduced-intensity setting (03_The_House_That_Remembers.md): when on, the detector notices
	 * half as fast, patrols slower and warns when it becomes suspicious.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Stealth")
	bool bRespectsReducedIntensity = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Stealth")
	FText SuspiciousWarning;

	/** Always shows SuspiciousWarning when it becomes suspicious (a predator telegraphs danger: 08_Primeval.md). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Stealth")
	bool bAlwaysWarnWhenSuspicious = false;

	/** HUD readout label ("Security: Hidden", "Predator: Suspicious"). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Stealth")
	FText ReadoutLabel;

	bool IsReducedIntensity() const { return bReducedIntensity; }

	/** Hijack: no detection for Seconds (camera loop, drone reroute). */
	void Blind(float Seconds);

	/** Hijack: the sensor faces Point for Seconds (distraction broadcast). */
	void Distract(const FVector& Point, float Seconds);

	bool IsBlind() const;
	bool IsDistracted() const;
	const FMeridianDetectorState& GetDetectorState() const { return DetectorState; }
	int32 GetAlertCount() const { return AlertCount; }

	/** Sensor position and look direction this frame (for tests and the debug view). */
	FVector GetSensorLocation() const;
	FVector GetSensorForward() const;

	/** Whether the sensor could see Location right now (cone, range, line of sight; ignores blindness). */
	bool CanSee(const AActor* Target) const;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	virtual void Tick(float DeltaSeconds) override;

private:
	void UpdatePose(float DeltaSeconds);
	void HandleAlerted();

	FMeridianDetectorState DetectorState;
	float BaseYaw = 0.0f;
	double BlindUntil = 0.0;
	double DistractUntil = 0.0;
	FVector DistractPoint = FVector::ZeroVector;
	int32 PatrolTarget = 1;
	int32 PatrolDirection = 1;
	int32 AlertCount = 0;
	bool bRecoveryPending = false;
	bool bReducedIntensity = false;
	bool bWarnOnSuspicious = false;
	double NextMovementCue = 0.0;
};
