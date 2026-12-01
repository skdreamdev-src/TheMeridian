#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Subsystems/WorldSubsystem.h"
#include "MeridianAbilityEvents.generated.h"

DECLARE_MULTICAST_DELEGATE_ThreeParams(FMeridianWorldAbilityUsed, FGameplayTag /*AbilityId*/, AActor* /*User*/, AActor* /*Target*/);

/**
 * World-wide notice that the player used a world ability successfully. Untargeted abilities (Spatial Echo's
 * pulse) reach everything that listens here; targeted ones also call the target's HandleAbility.
 */
UCLASS()
class MERIDIAN_API UMeridianAbilityEventSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	FMeridianWorldAbilityUsed OnAbilityUsed;

	void Broadcast(FGameplayTag AbilityId, AActor* User, AActor* Target) { OnAbilityUsed.Broadcast(AbilityId, User, Target); }
};
