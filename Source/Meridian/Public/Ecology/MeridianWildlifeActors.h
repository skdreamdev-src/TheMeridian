#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Ecology/MeridianEcologyTypes.h"
#include "Game/MeridianInteractableActor.h"
#include "Quest/MeridianQuestTypes.h"
#include "MeridianWildlifeActors.generated.h"

class UStaticMeshComponent;
class USoundBase;

namespace MeridianField
{
	/** Records a sign in the journal (once) and tells the player the species' confidence. Returns true if new. */
	MERIDIAN_API bool RecordSign(const UObject* WorldContext, FName SpeciesId, const FText& SpeciesName, EMeridianSignKind Kind);
}

/**
 * A wild animal (04_Wild_Earth.md "Wildlife AI principles"): one of two behaviour sets (MeridianEcology),
 * a grazing route, a call, and a Field Ecology response. Watching from a respectful distance records a
 * sighting; crowding it records nothing and counts as a disturbance. Skittish animals flee to their retreat;
 * territorial ones display, then bluff-charge (the player is pushed back, never harmed).
 * AlternatePatrolPoints replace the route once AlternateWhen passes (a habitat change the animals respond to).
 */
UCLASS()
class MERIDIAN_API AMeridianWildlife : public AActor
{
	GENERATED_BODY()

public:
	AMeridianWildlife();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Meridian")
	TObjectPtr<UStaticMeshComponent> Body;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Wildlife")
	FName SpeciesId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Wildlife")
	FText SpeciesName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Wildlife")
	FMeridianWildlifeParams Params;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Wildlife")
	TArray<FVector> PatrolPoints;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Wildlife")
	float Speed = 150.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Wildlife")
	FVector RetreatPoint = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Wildlife")
	TArray<FVector> AlternatePatrolPoints;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Wildlife")
	TArray<FMeridianDialogueCondition> AlternateWhen;

	/** Run once when the animal first reaches the end of its alternate route (the visible ecosystem response). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Wildlife")
	TArray<FMeridianGameplayAction> AlternateArrivalActions;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Wildlife")
	float ObserveRange = 2500.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Wildlife")
	bool bCalls = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Wildlife")
	float CallHearingRange = 3000.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Wildlife")
	TSoftObjectPtr<USoundBase> CallSound;

	/** Run once on the first Echo Pulse return from this animal (a "moving creature" observation). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Wildlife")
	TArray<FMeridianGameplayAction> SonarActions;

	/** Run once on the first recorded sighting. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Wildlife")
	TArray<FMeridianGameplayAction> SightingActions;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Wildlife")
	FText WaryMessage;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Wildlife")
	FText ReactMessage;

	const FMeridianWildlifeAwareness& GetAwareness() const { return Awareness; }
	bool IsOnAlternateRoute() const { return bAlternate; }
	bool HasReachedAlternateEnd() const { return bAlternateArrived; }

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	virtual void Tick(float DeltaSeconds) override;

private:
	void HandleWorldAbility(FGameplayTag AbilityId, AActor* User, AActor* Target);
	bool PlayerCanSee(const AActor* Player) const;
	void MoveToward(const FVector& Goal, float MoveSpeed, float DeltaSeconds);
	void Patrol(float DeltaSeconds);
	void BluffCharge(AActor* Player, float DeltaSeconds);
	void RefreshRoute();

	UFUNCTION()
	void HandleQuestEvent(FName QuestId, FName ObjectiveId);

	FMeridianWildlifeAwareness Awareness;
	FDelegateHandle AbilityHandle;
	int32 PatrolIndex = 0;
	int32 PatrolDirection = 1;
	bool bAlternate = false;
	bool bAlternateArrived = false;
	bool bCharged = false;
	bool bSighted = false;
	bool bSonarReturned = false;
	double NextCall = 0.0;
};

/** Tracks, feeding marks: reading one records a sign (and runs Actions, e.g. an objective). */
UCLASS()
class MERIDIAN_API AMeridianFieldSign : public AMeridianInteractableActor
{
	GENERATED_BODY()

public:
	AMeridianFieldSign();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Wildlife")
	FName SpeciesId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Wildlife")
	FText SpeciesName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Wildlife")
	EMeridianSignKind Kind = EMeridianSignKind::Track;

	virtual FMeridianResult Interact_Implementation(AActor* Interactor) override;
};

/** A camera-trap post: once placed, it photographs each species that passes within TriggerRadius (a CameraTrap sign). */
UCLASS()
class MERIDIAN_API AMeridianCameraTrap : public AMeridianInteractableActor
{
	GENERATED_BODY()

public:
	AMeridianCameraTrap();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Wildlife")
	float TriggerRadius = 450.0f;

	/** Run when a species is photographed for the first time (e.g. an objective). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Wildlife")
	TArray<FMeridianGameplayAction> PhotoActions;

	bool IsPlaced() const { return bPlaced; }
	int32 GetPhotoCount() const { return Photographed.Num(); }

	virtual bool CanInteract_Implementation(AActor* Interactor) const override;
	virtual FMeridianResult Interact_Implementation(AActor* Interactor) override;

protected:
	virtual void Tick(float DeltaSeconds) override;

private:
	bool bPlaced = false;
	TSet<FName> Photographed;
};
