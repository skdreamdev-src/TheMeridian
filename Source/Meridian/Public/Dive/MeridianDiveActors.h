#pragma once

#include "CoreMinimal.h"
#include "Engine/TriggerBox.h"
#include "GameFramework/Actor.h"
#include "Subsystems/WorldSubsystem.h"
#include "Dive/MeridianDiveTypes.h"
#include "Game/MeridianInteractableActor.h"
#include "MeridianDiveActors.generated.h"

class UStaticMeshComponent;
class USoundBase;

/** Open water: inside it the player is diving (weighted-boot diving on the seabed; depth = SurfaceZ - player). */
UCLASS()
class MERIDIAN_API AMeridianWaterVolume : public ATriggerBox
{
	GENERATED_BODY()

public:
	AMeridianWaterVolume();

	/** World Z of the water surface (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Dive")
	float SurfaceZ = 0.0f;

	/** Where a diver is recovered to (out of air, emergency ascent). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Dive")
	FVector RecoveryLocation = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Dive")
	float RecoveryYaw = 0.0f;

	/** Audio state while submerged (low-pass bed); the world default returns on leaving the water. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Dive")
	FName UnderwaterAudioStateId;

	bool Contains(const FVector& Location) const;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
};

/** Breathable air: an air bell or dock station. Standing at it (or interacting) refills the suit. */
UCLASS()
class MERIDIAN_API AMeridianAirStation : public AMeridianInteractableActor
{
	GENERATED_BODY()

public:
	AMeridianAirStation();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Dive")
	float Radius = 300.0f;

	virtual FMeridianResult Interact_Implementation(AActor* Interactor) override;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
};

/**
 * Something Echo Pulse can return (05_Project_Deep_Blue.md): a hard structure, a moving creature or clutter.
 * A directional pulse reveals it only inside its cone, within range and with line of sight (no omniscient radar),
 * and tells the player what kind of return it was and how far.
 */
UENUM(BlueprintType)
enum class EMeridianSonarKind : uint8
{
	Structure,
	Creature,
	Clutter
};

UCLASS()
class MERIDIAN_API AMeridianSonarTarget : public AActor
{
	GENERATED_BODY()

public:
	AMeridianSonarTarget();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Meridian")
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Sonar")
	EMeridianSonarKind Kind = EMeridianSonarKind::Structure;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Sonar")
	FText Description;

	/** Run once on the first return (e.g. an objective). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Sonar")
	TArray<FMeridianGameplayAction> RevealActions;

	bool IsRevealed() const { return bRevealed; }

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
	void HandleWorldAbility(FGameplayTag AbilityId, AActor* User, AActor* Target);

	bool bRevealed = false;
	FDelegateHandle AbilityHandle;
};

namespace MeridianSonar
{
	constexpr float PulseRange = 3500.0f;
	constexpr float PulseHalfAngleDegrees = 35.0f;

	/** Whether a directional pulse from User reaches Target (cone, range, line of sight). Distance in cm on success. */
	MERIDIAN_API bool PulseReaches(const AActor* User, const AActor* Target, float& OutDistance);

	MERIDIAN_API FText DescribeReturn(EMeridianSonarKind Kind, const FText& Description, float DistanceCm);
}

/**
 * The diver: tracks water volumes and air stations around the player, runs MeridianDive each frame, gives the
 * warnings, recovers the diver on running out of air or an emergency ascent, and switches the underwater mix.
 */
UCLASS()
class MERIDIAN_API UMeridianDiveSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override
	{
		return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
	}
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

	void RegisterWater(AMeridianWaterVolume* Water) { Waters.AddUnique(Water); }
	void UnregisterWater(AMeridianWaterVolume* Water) { Waters.Remove(Water); }
	void RegisterAir(AMeridianAirStation* Air) { AirStations.AddUnique(Air); }
	void UnregisterAir(AMeridianAirStation* Air) { AirStations.Remove(Air); }

	/** The water volume containing Location, if any. */
	AMeridianWaterVolume* WaterAt(const FVector& Location) const;

	/** True when the map has water (the HUD shows air and depth only then). */
	bool HasWater() const { return Waters.Num() > 0; }
	const FMeridianDiveState& GetState() const { return State; }
	const FMeridianDiveParams& GetParams() const { return Params; }
	int32 GetRecoveries() const { return Recoveries; }

	/** Refills the suit (air stations call this on interaction). */
	void Refill() { MeridianDive::Refill(State, Params); }

	/** For the autoplay and tests: set the remaining air (non-Shipping). */
	void SetOxygenForTesting(float Seconds) { State.OxygenSeconds = FMath::Clamp(Seconds, 0.0f, Params.MaxOxygenSeconds); }

private:
	void Recover(const AMeridianWaterVolume* Water, const FText& Message);

	TArray<TWeakObjectPtr<AMeridianWaterVolume>> Waters;
	TArray<TWeakObjectPtr<AMeridianAirStation>> AirStations;
	FMeridianDiveParams Params;
	FMeridianDiveState State;
	TWeakObjectPtr<AMeridianWaterVolume> CurrentWater;
	int32 Recoveries = 0;
	bool bInitialised = false;
};
