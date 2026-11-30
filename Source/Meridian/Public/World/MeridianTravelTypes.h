#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Core/MeridianResult.h"
#include "MeridianTravelTypes.generated.h"

class UMeridianWorldDefinition;

UENUM(BlueprintType)
enum class EMeridianTravelPhase : uint8
{
	Idle,
	Transitioning
};

/** Where a travel started and where it is going. The "From" half is the safe restore point. */
USTRUCT(BlueprintType)
struct MERIDIAN_API FMeridianTravelContext
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Travel")
	FGameplayTag FromWorldId;

	UPROPERTY(BlueprintReadOnly, Category = "Travel")
	FGameplayTag FromArrivalPointId;

	UPROPERTY(BlueprintReadOnly, Category = "Travel")
	FGameplayTag ToWorldId;

	UPROPERTY(BlueprintReadOnly, Category = "Travel")
	FGameplayTag ToArrivalPointId;
};

/**
 * Pure travel state machine: validation, duplicate-request guard, completion and failure restore.
 * Holds no engine/world references, so it is fully covered by headless automation tests.
 * Contract: ProjectBrief/TECHNICAL/00_Architecture.md "Travel sequence contract".
 */
struct MERIDIAN_API FMeridianTravelStateMachine
{
	EMeridianTravelPhase Phase = EMeridianTravelPhase::Idle;
	FGameplayTag CurrentWorldId;
	FGameplayTag CurrentArrivalPointId;

	/** Valid only while Phase == Transitioning. */
	FMeridianTravelContext Pending;

	/** Validation only; changes nothing. Destination is null when the requested ID is not registered. */
	FMeridianResult CanTravel(const UMeridianWorldDefinition* Destination, const FGameplayTagContainer& UnlockedWorldIds) const;

	/** Validates and enters Transitioning. An invalid ArrivalPointId uses the destination's default. */
	FMeridianResult Begin(const UMeridianWorldDefinition* Destination, FGameplayTag ArrivalPointId, const FGameplayTagContainer& UnlockedWorldIds);

	/** Destination loaded and player placed: commit the new location and return to Idle. */
	FMeridianResult Complete();

	/** Load failed or was cancelled: keep the pre-travel location (safe restore) and return to Idle. */
	FMeridianResult Fail();

	bool IsTransitioning() const { return Phase == EMeridianTravelPhase::Transitioning; }
};
