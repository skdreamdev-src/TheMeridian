#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameplayTagContainer.h"
#include "Core/MeridianResult.h"
#include "MeridianAbilityDefinition.generated.h"

class UInputAction;
class USoundBase;

/** How an activation behaves over time. */
UENUM(BlueprintType)
enum class EMeridianAbilityActivation : uint8
{
	/** One-shot effect; never "active". */
	Instant,
	/** Active for ActiveDurationSeconds; can be cancelled early. */
	Timed,
	/** Active until cancelled. */
	Toggle
};

/**
 * Data definition of one signature ability
 * (ProjectBrief/TECHNICAL/02_System_Contracts.md, "Ability definition"; 02_Core_Gameplay_Systems.md §4).
 * Runtime rules live in MeridianAbility:: (MeridianAbilityTypes.h).
 */
UCLASS(BlueprintType)
class MERIDIAN_API UMeridianAbilityDefinition : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	static const FPrimaryAssetType PrimaryAssetType;

	/** Stable ID, e.g. Ability.MemoryVision. Written into saves (unlocked abilities). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ability", meta = (Categories = "Ability"))
	FGameplayTag AbilityId;

	/** World that teaches the ability. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ability", meta = (Categories = "World"))
	FGameplayTag HomeWorldId;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ability")
	FText DisplayName;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ability", meta = (MultiLine = "true"))
	FText Description;

	/** Enhanced Input action that triggers the ability (authored with the player controller, M1.8). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TSoftObjectPtr<UInputAction> InputAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Activation")
	EMeridianAbilityActivation Activation = EMeridianAbilityActivation::Instant;

	/** Timed abilities only: how long one activation lasts. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Activation", meta = (ClampMin = "0", EditCondition = "Activation == EMeridianAbilityActivation::Timed"))
	float ActiveDurationSeconds = 0.0f;

	/** Minimum time between activations, starting at activation. 0 = none. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Charges", meta = (ClampMin = "0"))
	float CooldownSeconds = 0.0f;

	/** Activations available before recharging. 0 = no charge limit (cooldown only). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Charges", meta = (ClampMin = "0"))
	int32 MaxCharges = 0;

	/**
	 * Seconds to regain one charge. 0 = charges never return over time; they are restored only by
	 * explicit RestoreCharges (e.g. at a checkpoint or anchor).
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Charges", meta = (ClampMin = "0"))
	float ChargeRechargeSeconds = 0.0f;

	/** If true, activation needs a target actor carrying every tag in RequiredTargetTags. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Targeting")
	bool bRequiresTarget = false;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Targeting", meta = (Categories = "AbilityTarget", EditCondition = "bRequiresTarget"))
	FGameplayTagContainer RequiredTargetTags;

	/** Worlds where the ability works. Must include HomeWorldId; cross-world uses are authored, never implicit. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Targeting", meta = (Categories = "World"))
	FGameplayTagContainer UsableInWorlds;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Feedback")
	TSoftObjectPtr<USoundBase> ActivateSound;

	/** Played on a rejected activation: useful feedback, no punishment (Echoes "wrong inferences"). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Feedback")
	TSoftObjectPtr<USoundBase> FailSound;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Feedback", meta = (AllowedClasses = "/Script/Niagara.NiagaraSystem"))
	TSoftObjectPtr<UObject> ActivateVfx;

	FMeridianResult Validate() const;

	virtual FPrimaryAssetId GetPrimaryAssetId() const override;

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(class FDataValidationContext& Context) const override;
#endif
};
