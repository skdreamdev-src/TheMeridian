#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Core/MeridianResult.h"
#include "MeridianWorldStateSubsystem.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FMeridianWorldStateChanged, FName, Key);

/**
 * Typed, documented world-state flags on the active profile. Only keys registered in
 * FMeridianWorldStateRegistry::Project() are accepted (World_State_Matrix: no hidden booleans).
 */
UCLASS()
class MERIDIAN_API UMeridianWorldStateSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Meridian|WorldState")
	FMeridianResult SetBool(FName Key, bool Value);

	UFUNCTION(BlueprintCallable, Category = "Meridian|WorldState")
	FMeridianResult SetInt(FName Key, int32 Value);

	UFUNCTION(BlueprintCallable, Category = "Meridian|WorldState")
	FMeridianResult SetEnum(FName Key, FName Value);

	UFUNCTION(BlueprintCallable, Category = "Meridian|WorldState")
	FMeridianResult GetBool(FName Key, bool& OutValue) const;

	UFUNCTION(BlueprintCallable, Category = "Meridian|WorldState")
	FMeridianResult GetInt(FName Key, int32& OutValue) const;

	UFUNCTION(BlueprintCallable, Category = "Meridian|WorldState")
	FMeridianResult GetEnum(FName Key, FName& OutValue) const;

	UPROPERTY(BlueprintAssignable, Category = "Meridian|WorldState")
	FMeridianWorldStateChanged OnWorldStateChanged;
};
