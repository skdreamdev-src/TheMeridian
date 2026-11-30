#include "Quest/MeridianQuestRewards.h"
#include "Quest/MeridianQuestDefinition.h"
#include "Inventory/MeridianItemDefinition.h"
#include "Save/MeridianSaveTypes.h"

namespace MeridianQuest
{
	FMeridianResult ApplyRewards(FMeridianSaveData& Profile, const UMeridianQuestDefinition& Quest)
	{
		// Work on a copy so a failure leaves the profile untouched.
		FMeridianInventoryData Inventory = Profile.Player.Inventory;
		TArray<FString> Overflow;

		for (const FMeridianItemGrant& Grant : Quest.RewardItems)
		{
			if (!Grant.Item)
			{
				return FMeridianResult::Fail(EMeridianReason::InvalidArgument,
					FString::Printf(TEXT("%s has a null reward item"), *Quest.QuestId.ToString()));
			}

			FMeridianResult Result = MeridianInventory::Add(Inventory.Carried, Grant.Item->ItemId, Grant.Quantity, Grant.Item->MaxStack);
			if (Result.Reason == EMeridianReason::StackLimitReached)
			{
				Result = MeridianInventory::Add(Inventory.Stored, Grant.Item->ItemId, Grant.Quantity, /*MaxStack*/ 0);
				if (Result.IsOk())
				{
					Overflow.Add(FString::Printf(TEXT("%s x%d -> Meridian storage"), *Grant.Item->ItemId.ToString(), Grant.Quantity));
				}
			}
			if (!Result.IsOk())
			{
				return Result;
			}
		}

		Profile.Player.Inventory = MoveTemp(Inventory);
		Profile.Player.UnlockedAbilities.AppendTags(Quest.RewardAbilities);

		FMeridianResult Ok = FMeridianResult::Ok();
		Ok.Detail = FString::Join(Overflow, TEXT("; "));
		return Ok;
	}
}
