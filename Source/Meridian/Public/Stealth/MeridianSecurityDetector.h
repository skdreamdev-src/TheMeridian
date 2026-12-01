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

	/**
	 * Empty = always active. While these conditions fail the detector is dormant: hidden, still, silent and
	 * seeing nothing (e.g. the Deep Blue hunter only patrols during 5.3).
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Stealth")
	TArray<FMeridianDialogueCondition> ActiveWhen;

	/**
	 * Noise (05_Project_Deep_Blue.md: "light, noise, route and concealment"): a HeardAbilities ability used within
	 * HearingRadiusCm turns the sensor toward the user for HeardSeconds, with HeardMessage. 0 = deaf.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Stealth", meta = (ClampMin = "0"))
	float HearingRadiusCm = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Stealth", meta = (Categories = "Ability"))
	FGameplayTagContainer HeardAbilities;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Stealth")
	FText HeardMessage;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Stealth", meta = (ClampMin = "0"))
	float HeardSeconds = 4.0f;

	/** A creature, not a camera: while distracted it leaves its patrol and moves toward the point (a lure), stopping ApproachStopCm short. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Stealth")
	bool bApproachesDistraction = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Stealth", meta = (ClampMin = "0"))
	float ApproachStopCm = 500.0f;

	/**
	 * Pursuit (decision 0018 P1): fully alerted, it chases the player at PursuitSpeed (slower than walking) instead of
	 * recovering them at once. Within CatchRadiusCm it catches them (the usual recovery: position, never progress).
	 * The player escapes by reaching a safe zone or by staying out of its sight for GiveUpSeconds; then it forgets
	 * them and goes back to its patrol. Reduced intensity: slower, and it gives up sooner.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Stealth|Pursuit")
	bool bPursues = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Stealth|Pursuit", meta = (ClampMin = "10"))
	float PursuitSpeed = 330.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Stealth|Pursuit", meta = (ClampMin = "10"))
	float CatchRadiusCm = 120.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Stealth|Pursuit", meta = (ClampMin = "0.5"))
	float GiveUpSeconds = 4.0f;

	/** A creature is stopped by rock and walls (it can be outrun through a gap too narrow for it); a presence is not. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Stealth|Pursuit")
	bool bPursuitBlockedByWalls = true;

	/** World-space boxes it never follows into (a threshold it will not cross, a gap too narrow for it). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Stealth|Pursuit")
	TArray<FVector> SafeZoneCentres;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Stealth|Pursuit")
	TArray<FVector> SafeZoneExtents;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Stealth|Pursuit")
	FText PursuitMessage;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Stealth|Pursuit")
	FText EscapedMessage;

	/** Played when the chase starts and every few seconds while it lasts. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Stealth|Pursuit")
	TSoftObjectPtr<USoundBase> PursuitSound;

	bool IsPursuing() const { return bPursuing; }
	int32 GetPursuits() const { return Pursuits; }
	int32 GetEscapes() const { return Escapes; }

	/** Dormant: ActiveWhen fails (subclasses may add their own reasons, e.g. a dream sentinel in the wrong time). */
	virtual bool IsDormant() const;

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
	void StartPursuit();
	/** Moves toward the player; catches or lets them go. True while the pursuit goes on. */
	bool UpdatePursuit(float DeltaSeconds, const APawn* Pawn);
	void EndPursuit(bool bEscaped);
	bool InSafeZone(const FVector& Location) const;
	bool HasLineOfSight(const AActor* Target) const;
	void HandleWorldAbility(FGameplayTag AbilityId, AActor* User, AActor* Target);
	void SetDormantVisuals(bool bDormant);

	FDelegateHandle AbilityHandle;
	bool bShownDormant = false;
	FMeridianDetectorState DetectorState;
	float BaseYaw = 0.0f;
	double BlindUntil = 0.0;
	double DistractUntil = 0.0;
	FVector DistractPoint = FVector::ZeroVector;
	int32 PatrolTarget = 1;
	int32 PatrolDirection = 1;
	int32 AlertCount = 0;
	bool bRecoveryPending = false;
	bool bPursuing = false;
	double LastSeenTime = 0.0;
	double NextPursuitCue = 0.0;
	int32 Pursuits = 0;
	int32 Escapes = 0;
	bool bReducedIntensity = false;
	bool bWarnOnSuspicious = false;
	double NextMovementCue = 0.0;
};
