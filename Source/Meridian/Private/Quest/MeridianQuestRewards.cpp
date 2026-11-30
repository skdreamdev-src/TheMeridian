#include "Quest/MeridianQuestRewards.h"
#include "Quest/MeridianQuestDefinition.h"
#include "Inventory/MeridianItemDefinition.h"
#include "Save/MeridianSaveTypes.h"

namespace MeridianQuest
{
	FMeridianResult ApplyCompletion(FMeridianSaveData& Profile, const UMeridianQuestDefinition& Quest,
		const FMeridianWorldStateRegistry& Registry)
	{
		// Work on a copy so any failure leaves the profile untouched.
		FMeridianSaveData Working = Profile;
		TArray<FString> Overflow;

		FMeridianInventoryData& Inventory = Working.Player.Inventory;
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

		for (const FMeridianStateEffect& Effect : Quest.CompletionStateEffects)
		{
			const FMeridianResult Result = Working.WorldProgress.WorldState.Apply(Registry, Effect);
			if (!Result.IsOk())
			{
				return FMeridianResult::Fail(Result.Reason,
					FString::Printf(TEXT("%s completion effect: %s"), *Quest.QuestId.ToString(), *Result.Detail));
			}
		}

		Working.Player.UnlockedAbilities.AppendTags(Quest.RewardAbilities);
		Working.WorldProgress.UnlockedWorldIds.AppendTags(Quest.UnlockWorldIds);
		for (const FName Evidence : Quest.RewardEvidenceIds)
		{
			Working.Journal.EvidenceIds.AddUnique(Evidence);
		}
		for (const FName Room : Quest.UnlockHubRoomIds)
		{
			Working.Hub.UnlockedRoomIds.AddUnique(Room);
		}

		Profile = MoveTemp(Working);

		FMeridianResult Ok = FMeridianResult::Ok();
		Ok.Detail = FString::Join(Overflow, TEXT("; "));
		return Ok;
	}

	FMeridianResult ApplyCompletion(FMeridianSaveData& Profile, const UMeridianQuestDefinition& Quest)
	{
		return ApplyCompletion(Profile, Quest, FMeridianWorldStateRegistry::Project());
	}
}
