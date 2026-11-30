#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Core/MeridianResult.h"
#include "MeridianInventoryComponent.generated.h"

class UMeridianItemDefinition;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FMeridianInventoryChanged, FName, ItemId, int32, NewCarriedQuantity);

/**
 * Actor-facing inventory API (pickups, crafting stations, gates). The data lives in the active
 * profile, so inventory survives pawn destruction and world travel; this component holds no state.
 */
UCLASS(ClassGroup = (Meridian), meta = (BlueprintSpawnableComponent))
class MERIDIAN_API UMeridianInventoryComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UMeridianInventoryComponent();

	UFUNCTION(BlueprintCallable, Category = "Meridian|Inventory")
	FMeridianResult AddItem(UMeridianItemDefinition* Item, int32 Quantity);

	UFUNCTION(BlueprintCallable, Category = "Meridian|Inventory")
	FMeridianResult RemoveItem(UMeridianItemDefinition* Item, int32 Quantity);

	/** Moves carried items into Meridian storage (unlimited). */
	UFUNCTION(BlueprintCallable, Category = "Meridian|Inventory")
	FMeridianResult MoveToMeridianStorage(UMeridianItemDefinition* Item, int32 Quantity);

	/** Moves stored items back to the carried inventory, respecting the carry limit. */
	UFUNCTION(BlueprintCallable, Category = "Meridian|Inventory")
	FMeridianResult TakeFromMeridianStorage(UMeridianItemDefinition* Item, int32 Quantity);

	UFUNCTION(BlueprintPure, Category = "Meridian|Inventory")
	int32 GetCarriedQuantity(FName ItemId) const;

	UFUNCTION(BlueprintPure, Category = "Meridian|Inventory")
	int32 GetStoredQuantity(FName ItemId) const;

	UPROPERTY(BlueprintAssignable, Category = "Meridian|Inventory")
	FMeridianInventoryChanged OnInventoryChanged;
};
