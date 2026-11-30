#pragma once

#include "CoreMinimal.h"
#include "Core/MeridianResult.h"
#include "MeridianInventoryTypes.generated.h"

/** One stack of an item. A list holds at most one stack per ItemId. */
USTRUCT(BlueprintType)
struct MERIDIAN_API FMeridianItemStack
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Inventory")
	FName ItemId;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Inventory")
	int32 Quantity = 0;
};

/**
 * Pure, atomic inventory operations on a stack list (either all of the change happens or none).
 * MaxStack <= 0 means unlimited (used for Meridian storage).
 */
namespace MeridianInventory
{
	MERIDIAN_API int32 GetQuantity(const TArray<FMeridianItemStack>& Stacks, FName ItemId);
	MERIDIAN_API FMeridianResult Add(TArray<FMeridianItemStack>& Stacks, FName ItemId, int32 Quantity, int32 MaxStack);
	MERIDIAN_API FMeridianResult Remove(TArray<FMeridianItemStack>& Stacks, FName ItemId, int32 Quantity);

	/** Moves Quantity from one list to another (e.g. carried -> Meridian storage). Atomic. */
	MERIDIAN_API FMeridianResult Transfer(TArray<FMeridianItemStack>& From, TArray<FMeridianItemStack>& To, FName ItemId,
		int32 Quantity, int32 ToMaxStack);

	/** Positive quantities, valid Item.* IDs, no duplicate stacks. */
	MERIDIAN_API FMeridianResult Validate(const TArray<FMeridianItemStack>& Stacks);
}
