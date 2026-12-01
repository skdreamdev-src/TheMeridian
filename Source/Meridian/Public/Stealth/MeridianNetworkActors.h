#pragma once

#include "CoreMinimal.h"
#include "Engine/TriggerBox.h"
#include "Game/MeridianInteractableActor.h"
#include "Stealth/MeridianStealthTypes.h"
#include "UObject/Interface.h"
#include "MeridianNetworkActors.generated.h"

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UMeridianPowerable : public UInterface
{
	GENERATED_BODY()
};

/** Something a power switch or a Signal Hijack power cut can turn on and off (nodes, hazards, doors). */
class MERIDIAN_API IMeridianPowerable
{
	GENERATED_BODY()

public:
	virtual void SetPowered(bool bPowered) = 0;
	virtual bool IsPowered() const = 0;
};

/**
 * A hackable network node (Signal Hijack target). Interacting explains what it controls; Signal Hijack (Q) on
 * it applies its bounded, temporary effect to its Targets:
 *  - CameraLoop / DroneReroute: the target detectors are blind for the duration;
 *  - Distraction: the target detectors look at this node for the duration;
 *  - DoorUnlock: the target doors open for the duration (never closing on the player);
 *  - PowerCut: the target powerables lose power for the duration.
 * Unpowered or isolated nodes refuse with an explanation, and the ability is not spent.
 */
UCLASS()
class MERIDIAN_API AMeridianSignalNode : public AMeridianInteractableActor, public IMeridianPowerable
{
	GENERATED_BODY()

public:
	AMeridianSignalNode();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Hijack")
	FMeridianSignalNodeState Node;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Hijack")
	TArray<TObjectPtr<AActor>> Targets;

	virtual FMeridianResult CanRespondToAbility(FGameplayTag AbilityId, FText& OutRefusal) const override;
	virtual FMeridianResult HandleAbility(FGameplayTag AbilityId) override;

	virtual void SetPowered(bool bPowered) override { Node.bPowered = bPowered; }
	virtual bool IsPowered() const override { return Node.bPowered; }

	bool IsHijackActive() const;
	float GetHijackRemaining() const;
	FText GetEffectName() const;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	virtual void Tick(float DeltaSeconds) override;

private:
	void EndEffect();
	bool bEffectApplied = false;
};

/** A door a node, a switch or an action opens. Interacting while it is closed explains what controls it. */
UCLASS()
class MERIDIAN_API AMeridianDoor : public AMeridianInteractableActor, public IMeridianPowerable
{
	GENERATED_BODY()

public:
	AMeridianDoor();

	/** Opens for Seconds (0 = stays open). */
	void OpenFor(float Seconds);
	void Close();
	bool IsOpen() const { return bOpen; }

	/** A powered-down door fails open (security doors here are magnetic locks). */
	virtual void SetPowered(bool bPowered) override;
	virtual bool IsPowered() const override { return bPowered; }

	virtual bool CanInteract_Implementation(AActor* Interactor) const override;

protected:
	virtual void Tick(float DeltaSeconds) override;

private:
	void ApplyOpen(bool bInOpen);
	bool PlayerInDoorway() const;

	bool bOpen = false;
	bool bPowered = true;
	double CloseAt = 0.0;
};

/** Toggles power to its targets (power-isolation switch). Its Actions run after each toggle. */
UCLASS()
class MERIDIAN_API AMeridianPowerSwitch : public AMeridianInteractableActor
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Power")
	TArray<TObjectPtr<AActor>> PoweredTargets;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Power")
	bool bPowerOn = true;

	virtual FMeridianResult Interact_Implementation(AActor* Interactor) override;
};

/**
 * Hazard area (live water, arcing cables). While powered, the player entering it is warned and returned to
 * RecoveryLocation; unpowered it is harmless. Readable: the warning names the fix.
 */
UCLASS()
class MERIDIAN_API AMeridianHazardVolume : public ATriggerBox, public IMeridianPowerable
{
	GENERATED_BODY()

public:
	AMeridianHazardVolume();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Hazard")
	FText Warning;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Hazard")
	FVector RecoveryLocation = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Hazard")
	float RecoveryYaw = 0.0f;

	virtual void SetPowered(bool bInPowered) override { bPowered = bInPowered; }
	virtual bool IsPowered() const override { return bPowered; }

	int32 GetTriggerCount() const { return TriggerCount; }

protected:
	virtual void BeginPlay() override;

private:
	UFUNCTION()
	void HandleOverlap(AActor* OverlappedActor, AActor* OtherActor);

	UPROPERTY(EditAnywhere, Category = "Meridian|Hazard")
	bool bPowered = true;

	int32 TriggerCount = 0;
};

namespace MeridianNetwork
{
	/** Sets the power of every IMeridianPowerable among Targets. */
	MERIDIAN_API void SetPowered(const TArray<TObjectPtr<AActor>>& Targets, bool bPowered);

	/** Teleports the local player to Location facing Yaw (detection and hazard recovery). */
	MERIDIAN_API void RecoverPlayer(const UObject* WorldContext, const FVector& Location, float Yaw);
}
