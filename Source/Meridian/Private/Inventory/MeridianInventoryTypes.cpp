#include "Inventory/MeridianInventoryTypes.h"
#include "Core/MeridianIds.h"

namespace
{
	int32 FindStackIndex(const TArray<FMeridianItemStack>& Stacks, FName ItemId)
	{
		return Stacks.IndexOfByPredicate([ItemId](const FMeridianItemStack& Stack) { return Stack.ItemId == ItemId; });
	}

	FMeridianResult CheckArgs(FName ItemId, int32 Quantity)
	{
		if (!MeridianIds::IsValidNamespacedId(ItemId, TEXT("Item")))
		{
			return FMeridianResult::Fail(EMeridianReason::InvalidArgument,
				FString::Printf(TEXT("'%s' is not a valid Item.* ID"), *ItemId.ToString()));
		}
		if (Quantity <= 0)
		{
			return FMeridianResult::Fail(EMeridianReason::InvalidQuantity,
				FString::Printf(TEXT("Quantity must be positive (got %d)"), Quantity));
		}
		return FMeridianResult::Ok();
	}
}

namespace MeridianInventory
{
	int32 GetQuantity(const TArray<FMeridianItemStack>& Stacks, FName ItemId)
	{
		const int32 Index = FindStackIndex(Stacks, ItemId);
		return Index == INDEX_NONE ? 0 : Stacks[Index].Quantity;
	}

	FMeridianResult Add(TArray<FMeridianItemStack>& Stacks, FName ItemId, int32 Quantity, int32 MaxStack)
	{
		FMeridianResult Result = CheckArgs(ItemId, Quantity);
		if (!Result.IsOk())
		{
			return Result;
		}

		const int32 Index = FindStackIndex(Stacks, ItemId);
		const int64 Existing = Index == INDEX_NONE ? 0 : Stacks[Index].Quantity;
		const int64 NewTotal = Existing + Quantity;
		const int64 Limit = MaxStack > 0 ? MaxStack : MAX_int32;
		if (NewTotal > Limit)
		{
			return FMeridianResult::Fail(EMeridianReason::StackLimitReached,
				FString::Printf(TEXT("%s: %lld + %d exceeds stack limit %lld"), *ItemId.ToString(), Existing, Quantity, Limit));
		}

		if (Index == INDEX_NONE)
		{
			Stacks.Add({ ItemId, Quantity });
		}
		else
		{
			Stacks[Index].Quantity = static_cast<int32>(NewTotal);
		}
		return FMeridianResult::Ok();
	}

	FMeridianResult Remove(TArray<FMeridianItemStack>& Stacks, FName ItemId, int32 Quantity)
	{
		FMeridianResult Result = CheckArgs(ItemId, Quantity);
		if (!Result.IsOk())
		{
			return Result;
		}

		const int32 Index = FindStackIndex(Stacks, ItemId);
		const int32 Existing = Index == INDEX_NONE ? 0 : Stacks[Index].Quantity;
		if (Existing < Quantity)
		{
			return FMeridianResult::Fail(EMeridianReason::InsufficientQuantity,
				FString::Printf(TEXT("%s: have %d, need %d"), *ItemId.ToString(), Existing, Quantity));
		}

		Stacks[Index].Quantity -= Quantity;
		if (Stacks[Index].Quantity == 0)
		{
			Stacks.RemoveAt(Index);
		}
		return FMeridianResult::Ok();
	}

	FMeridianResult Transfer(TArray<FMeridianItemStack>& From, TArray<FMeridianItemStack>& To, FName ItemId,
		int32 Quantity, int32 ToMaxStack)
	{
		// Validate the whole move on copies first, then commit, so a failure changes nothing.
		TArray<FMeridianItemStack> NewFrom = From;
		TArray<FMeridianItemStack> NewTo = To;

		FMeridianResult Result = Remove(NewFrom, ItemId, Quantity);
		if (!Result.IsOk())
		{
			return Result;
		}
		Result = Add(NewTo, ItemId, Quantity, ToMaxStack);
		if (!Result.IsOk())
		{
			return Result;
		}

		From = MoveTemp(NewFrom);
		To = MoveTemp(NewTo);
		return FMeridianResult::Ok();
	}

	FMeridianResult Validate(const TArray<FMeridianItemStack>& Stacks)
	{
		TArray<FString> Issues;
		TSet<FName> Seen;
		for (const FMeridianItemStack& Stack : Stacks)
		{
			if (!MeridianIds::IsValidNamespacedId(Stack.ItemId, TEXT("Item")))
			{
				Issues.Add(FString::Printf(TEXT("invalid item ID '%s'"), *Stack.ItemId.ToString()));
			}
			if (Stack.Quantity <= 0)
			{
				Issues.Add(FString::Printf(TEXT("%s has non-positive quantity %d"), *Stack.ItemId.ToString(), Stack.Quantity));
			}
			bool bAlreadySeen = false;
			Seen.Add(Stack.ItemId, &bAlreadySeen);
			if (bAlreadySeen)
			{
				Issues.Add(FString::Printf(TEXT("duplicate stack for %s"), *Stack.ItemId.ToString()));
			}
		}

		if (Issues.Num() > 0)
		{
			return FMeridianResult::Fail(EMeridianReason::SaveValidationFailed, FString::Join(Issues, TEXT("; ")));
		}
		return FMeridianResult::Ok();
	}
}
