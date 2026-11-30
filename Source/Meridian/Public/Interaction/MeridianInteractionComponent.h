#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Core/MeridianResult.h"
#include "Interaction/MeridianInteractionTypes.h"
#include "MeridianInteractionComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FMeridianFocusChanged, AActor*, NewTarget, const FMeridianInteractionPrompt&, Prompt);

/**
 * Finds the player's interaction target each update and forwards Interact to it.
 * Selection logic is MeridianInteraction::SelectTarget (unit-tested); the world query here
 * (overlap + line of sight) is verified in-level in milestone M1.10 (needs the GPU review machine).
 */
UCLASS(ClassGroup = (Meridian), meta = (BlueprintSpawnableComponent))
class MERIDIAN_API UMeridianInteractionComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UMeridianInteractionComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/** Re-evaluates the focused target. Called on tick; may also be called manually. */
	UFUNCTION(BlueprintCallable, Category = "Meridian|Interaction")
	void UpdateFocus();

	/** Interacts with the focused target. */
	UFUNCTION(BlueprintCallable, Category = "Meridian|Interaction")
	FMeridianResult TryInteract();

	UFUNCTION(BlueprintPure, Category = "Meridian|Interaction")
	AActor* GetFocusedActor() const { return FocusedActor.Get(); }

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Interaction")
	FMeridianInteractionRules Rules;

	/** Collision channel for line-of-sight traces. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Interaction")
	TEnumAsByte<ECollisionChannel> LineOfSightChannel = ECC_Visibility;

	UPROPERTY(BlueprintAssignable, Category = "Meridian|Interaction")
	FMeridianFocusChanged OnFocusChanged;

private:
	bool GetViewPoint(FVector& OutLocation, FVector& OutForward) const;

	TWeakObjectPtr<AActor> FocusedActor;
};
