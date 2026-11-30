#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayTagContainer.h"
#include "Core/MeridianResult.h"
#include "Ability/MeridianAbilityTypes.h"
#include "MeridianAbilityComponent.generated.h"

class UMeridianAbilityDefinition;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FMeridianAbilityEvent, FGameplayTag, AbilityId);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FMeridianAbilityFailedEvent, FGameplayTag, AbilityId, const FMeridianResult&, Result);

/**
 * Shared activation framework for the eight signature abilities (one component on the player).
 * Unlock state and current world come from the active profile; rules are MeridianAbility::.
 * Rejected activations are returned and broadcast (OnAbilityFailed) so the UI/audio can give feedback.
 */
UCLASS(ClassGroup = (Meridian), meta = (BlueprintSpawnableComponent))
class MERIDIAN_API UMeridianAbilityComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UMeridianAbilityComponent();

	/** Abilities this actor can use (unlocking is per profile). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Meridian|Ability")
	TArray<TObjectPtr<UMeridianAbilityDefinition>> Abilities;

	/** Target may be null for abilities that do not need one. */
	UFUNCTION(BlueprintCallable, Category = "Meridian|Ability")
	FMeridianResult TryActivateAbility(FGameplayTag AbilityId, AActor* Target);

	UFUNCTION(BlueprintCallable, Category = "Meridian|Ability")
	FMeridianResult CancelAbility(FGameplayTag AbilityId);

	/** Refills every ability's charges (checkpoints, anchors, returning to The Meridian). */
	UFUNCTION(BlueprintCallable, Category = "Meridian|Ability")
	void RestoreAllCharges();

	UFUNCTION(BlueprintPure, Category = "Meridian|Ability")
	bool IsAbilityActive(FGameplayTag AbilityId) const;

	UFUNCTION(BlueprintPure, Category = "Meridian|Ability")
	int32 GetCharges(FGameplayTag AbilityId) const;

	UFUNCTION(BlueprintPure, Category = "Meridian|Ability")
	float GetCooldownRemaining(FGameplayTag AbilityId) const;

	UPROPERTY(BlueprintAssignable, Category = "Meridian|Ability")
	FMeridianAbilityEvent OnAbilityActivated;

	/** A Timed activation expired or an active ability was cancelled. */
	UPROPERTY(BlueprintAssignable, Category = "Meridian|Ability")
	FMeridianAbilityEvent OnAbilityEnded;

	UPROPERTY(BlueprintAssignable, Category = "Meridian|Ability")
	FMeridianAbilityFailedEvent OnAbilityFailed;

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

protected:
	virtual void BeginPlay() override;

private:
	const UMeridianAbilityDefinition* FindDefinition(FGameplayTag AbilityId) const;
	FMeridianAbilityRuntime& GetRuntime(const UMeridianAbilityDefinition& Definition);
	double GetNow() const;
	FMeridianResult Fail(FGameplayTag AbilityId, const FMeridianResult& Result);

	UPROPERTY(Transient)
	TMap<FGameplayTag, FMeridianAbilityRuntime> Runtimes;
};
