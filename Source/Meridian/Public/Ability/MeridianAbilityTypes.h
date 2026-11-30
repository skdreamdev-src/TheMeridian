#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Core/MeridianResult.h"
#include "MeridianAbilityTypes.generated.h"

class UMeridianAbilityDefinition;

/**
 * Runtime state of one ability for one player. Not saved: charges are full and nothing is active
 * after loading a save (documented in Docs/SAVE_SCHEMA.md).
 */
USTRUCT(BlueprintType)
struct MERIDIAN_API FMeridianAbilityRuntime
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Ability")
	int32 Charges = 0;

	/** Game time when the next charge returns; 0 when not recharging. */
	UPROPERTY(BlueprintReadOnly, Category = "Ability")
	double NextChargeTime = 0.0;

	UPROPERTY(BlueprintReadOnly, Category = "Ability")
	double CooldownEndTime = 0.0;

	UPROPERTY(BlueprintReadOnly, Category = "Ability")
	bool bActive = false;

	/** Timed abilities: game time when the activation ends. */
	UPROPERTY(BlueprintReadOnly, Category = "Ability")
	double ActiveEndTime = 0.0;
};

/** Everything outside the ability that an activation depends on. */
struct MERIDIAN_API FMeridianAbilityContext
{
	/** The profile has the ability unlocked. */
	bool bUnlocked = false;
	FGameplayTag CurrentWorldId;
	/** A target actor was supplied. */
	bool bHasTarget = false;
	/** Tags the target carries (IGameplayTagAssetInterface). */
	FGameplayTagContainer TargetTags;
};

/**
 * Ability rules (Test Plan #8: activation, cooldown, cancellation, target failure):
 *  - Checks run in this order: locked, not usable in this world, already active, cooldown, no charges,
 *    target missing, target invalid. The first failure is returned.
 *  - A rejected activation consumes nothing (no charge, no cooldown).
 *  - Activation consumes one charge (if MaxCharges > 0) and starts the cooldown.
 *  - Cancelling ends an active Timed/Toggle activation. The charge is not refunded and the cooldown,
 *    which started at activation, keeps running.
 *  - Charges return one at a time every ChargeRechargeSeconds; with 0 they return only via RestoreCharges.
 * All functions take the current game time explicitly so they can be tested without a world.
 */
namespace MeridianAbility
{
	MERIDIAN_API FMeridianAbilityRuntime MakeInitial(const UMeridianAbilityDefinition& Def);

	/** Advances to Now: regains charges and ends an expired Timed activation. Returns true if an activation ended. */
	MERIDIAN_API bool Update(FMeridianAbilityRuntime& Runtime, const UMeridianAbilityDefinition& Def, double Now);

	MERIDIAN_API FMeridianResult CanActivate(const FMeridianAbilityRuntime& Runtime, const UMeridianAbilityDefinition& Def,
		double Now, const FMeridianAbilityContext& Context);

	MERIDIAN_API FMeridianResult Activate(FMeridianAbilityRuntime& Runtime, const UMeridianAbilityDefinition& Def,
		double Now, const FMeridianAbilityContext& Context);

	MERIDIAN_API FMeridianResult Cancel(FMeridianAbilityRuntime& Runtime, const UMeridianAbilityDefinition& Def, double Now);

	MERIDIAN_API void RestoreCharges(FMeridianAbilityRuntime& Runtime, const UMeridianAbilityDefinition& Def);

	MERIDIAN_API double GetCooldownRemaining(const FMeridianAbilityRuntime& Runtime, double Now);
}
