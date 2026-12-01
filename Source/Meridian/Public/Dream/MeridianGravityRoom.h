#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Game/MeridianInteractableActor.h"
#include "Save/MeridianSaveTypes.h"
#include "MeridianGravityRoom.generated.h"

class UBoxComponent;
class UStaticMeshComponent;
class USoundBase;

/**
 * Real gravity (decision 0018 G1-G3): the Wayfinder's own gravity direction turns (UE custom character gravity) and
 * the camera and controls follow the new "down". Kept free of actors where possible so it can be unit tested.
 */
namespace MeridianGravity
{
	/** A world-space rotation expressed relative to Gravity (so yaw/pitch are measured on the current floor). */
	MERIDIAN_API FRotator ToGravityRelative(const FRotator& WorldRotation, const FVector& Gravity);

	/** The inverse of ToGravityRelative. */
	MERIDIAN_API FRotator ToWorld(const FRotator& GravityRelative, const FVector& Gravity);

	/**
	 * Gravity part-way through a smooth turn from From to To (Alpha 0..1). Opposite directions turn about RollAxis
	 * (the view's forward), so the camera rolls over instead of tumbling.
	 */
	MERIDIAN_API FVector Blend(const FVector& From, const FVector& To, float Alpha, const FVector& RollAxis);

	/** Seconds a smooth gravity turn takes. */
	constexpr float TurnSeconds = 0.6f;
}

/** Timed challenges (decision 0018 G4): the limit after the timing assist (0 = untimed). */
namespace MeridianTrial
{
	MERIDIAN_API float LimitFor(float BaseSeconds, EMeridianTimingAssist Assist);

	/** Tenths of a second, rounded up (the saved best time). */
	MERIDIAN_API int32 ToTenths(float Seconds);
}

/**
 * A gravity plate in the Turning Room: stepping onto it turns the player's gravity to NewGravity (the floor's plate
 * sends you to the ceiling, the ceiling's plate brings you down). It only fires when the player's gravity differs.
 */
UCLASS()
class MERIDIAN_API AMeridianGravityPlate : public AActor
{
	GENERATED_BODY()

public:
	AMeridianGravityPlate();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Meridian")
	TObjectPtr<UStaticMeshComponent> Mesh;

	/** The new "down" (unit vector). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Gravity")
	FVector NewGravity = FVector::UpVector;

	/** How close the player's feet must be (across the plate and along its normal). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Gravity")
	float Radius = 120.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Gravity")
	FText TurnMessage;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Gravity")
	TSoftObjectPtr<USoundBase> TurnSound;

	int32 GetTurns() const { return Turns; }

protected:
	virtual void Tick(float DeltaSeconds) override;

private:
	int32 Turns = 0;
};

/**
 * The Turning Room's bounds: a player with turned gravity who leaves them (falling "up" past the ceiling's end) is
 * brought back to ResetLocation the right way up. Nothing is lost.
 */
UCLASS()
class MERIDIAN_API AMeridianGravityRoom : public AActor
{
	GENERATED_BODY()

public:
	AMeridianGravityRoom();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Meridian")
	TObjectPtr<UBoxComponent> Bounds;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Gravity")
	FVector ResetLocation = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Gravity")
	float ResetYaw = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Gravity")
	FText ResetMessage;

	bool Contains(const FVector& Location) const;
	int32 GetResets() const { return Resets; }

protected:
	virtual void Tick(float DeltaSeconds) override;

private:
	int32 Resets = 0;
};

/**
 * A time trial (07_Dreamwalker.md optional content: "time-trial traversal"): interacting with the plinth puts the
 * player at the start and starts the clock; the gates must be passed in order (the last one is the finish). The limit
 * follows the timing assist (standard, relaxed +50%, untimed). Finishing inside it runs RewardActions (the first time)
 * and keeps the best time in the world-state Int BestTimeKey (tenths of a second). Running out of time returns the
 * player to the start, nothing lost.
 */
UCLASS()
class MERIDIAN_API AMeridianTimeTrial : public AMeridianInteractableActor
{
	GENERATED_BODY()

public:
	AMeridianTimeTrial();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Trial", meta = (ClampMin = "1"))
	float BaseTimeLimitSeconds = 14.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Trial")
	FVector StartLocation = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Trial")
	float StartYaw = 0.0f;

	/** Gates in order (world-space boxes); the last is the finish. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Trial")
	TArray<FVector> GateCentres;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Trial")
	TArray<FVector> GateExtents;

	/** Run when the player first finishes inside the limit (any timing mode). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Trial")
	TArray<FMeridianGameplayAction> RewardActions;

	/** World-state Int holding the best time in tenths of a second (0 = none yet). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Trial")
	FName BestTimeKey;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Trial")
	TSoftObjectPtr<USoundBase> GateSound;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Trial")
	TSoftObjectPtr<USoundBase> FinishSound;

	virtual FMeridianResult Interact_Implementation(AActor* Interactor) override;

	bool IsRunning() const { return bRunning; }
	float GetElapsed() const;
	float GetLimit() const { return Limit; }
	int32 GetNextGate() const { return NextGate; }
	int32 GetFinishes() const { return Finishes; }
	int32 GetTimeouts() const { return Timeouts; }
	float GetLastTime() const { return LastTime; }

	/** The HUD line while the trial runs. */
	FText GetStatusText() const;

protected:
	virtual void Tick(float DeltaSeconds) override;

private:
	void Finish();
	void TimeOut();

	bool bRunning = false;
	double StartTime = 0.0;
	float Limit = 0.0f;
	int32 NextGate = 0;
	int32 Finishes = 0;
	int32 Timeouts = 0;
	float LastTime = 0.0f;
};
