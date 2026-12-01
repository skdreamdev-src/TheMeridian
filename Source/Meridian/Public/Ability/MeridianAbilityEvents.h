#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Subsystems/WorldSubsystem.h"
#include "MeridianAbilityEvents.generated.h"

DECLARE_MULTICAST_DELEGATE_ThreeParams(FMeridianWorldAbilityUsed, FGameplayTag /*AbilityId*/, AActor* /*User*/, AActor* /*Target*/);

/** Asked before a world ability is activated; a listener can refuse with a player-facing reason. */
struct FMeridianWorldAbilityQuery
{
	FGameplayTag AbilityId;
	AActor* User = nullptr;
	AActor* Target = nullptr;
	bool bRefused = false;
	FText Refusal;
};

DECLARE_MULTICAST_DELEGATE_OneParam(FMeridianWorldAbilityCheck, FMeridianWorldAbilityQuery& /*InOut*/);

/**
 * World-wide notice that the player used a world ability successfully. Untargeted abilities (Spatial Echo's
 * pulse) reach everything that listens here; targeted ones also call the target's HandleAbility.
 * Before activation, OnAbilityCheck lets a world system refuse where the ability cannot work (Dream Rules outside
 * a rule field); a refused ability is not spent.
 */
UCLASS()
class MERIDIAN_API UMeridianAbilityEventSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	FMeridianWorldAbilityUsed OnAbilityUsed;
	FMeridianWorldAbilityCheck OnAbilityCheck;

	void Broadcast(FGameplayTag AbilityId, AActor* User, AActor* Target) { OnAbilityUsed.Broadcast(AbilityId, User, Target); }

	/** False (with OutRefusal) when a listener refuses the activation. */
	bool CanUse(FGameplayTag AbilityId, AActor* User, AActor* Target, FText& OutRefusal)
	{
		FMeridianWorldAbilityQuery Query;
		Query.AbilityId = AbilityId;
		Query.User = User;
		Query.Target = Target;
		OnAbilityCheck.Broadcast(Query);
		OutRefusal = Query.Refusal;
		return !Query.bRefused;
	}
};
