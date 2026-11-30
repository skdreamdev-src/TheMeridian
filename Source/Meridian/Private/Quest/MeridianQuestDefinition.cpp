#include "Quest/MeridianQuestDefinition.h"
#include "Core/MeridianIds.h"
#include "Inventory/MeridianItemDefinition.h"

#if WITH_EDITOR
#include "Misc/DataValidation.h"
#endif

const FPrimaryAssetType UMeridianQuestDefinition::PrimaryAssetType(FName(TEXT("MeridianQuest")));

int32 UMeridianQuestDefinition::FindStageOfObjective(FName ObjectiveId) const
{
	for (int32 StageIndex = 0; StageIndex < Stages.Num(); ++StageIndex)
	{
		for (const FMeridianObjectiveDef& Objective : Stages[StageIndex].Objectives)
		{
			if (Objective.ObjectiveId == ObjectiveId)
			{
				return StageIndex;
			}
		}
	}
	return INDEX_NONE;
}

FMeridianResult UMeridianQuestDefinition::Validate() const
{
	TArray<FString> Issues;

	if (!MeridianIds::IsValidNamespacedId(QuestId, TEXT("Quest")))
	{
		Issues.Add(FString::Printf(TEXT("QuestId '%s' is not a valid Quest.* ID"), *QuestId.ToString()));
	}
	if (!WorldId.IsValid())
	{
		Issues.Add(TEXT("WorldId is not set"));
	}
	if (Title.IsEmpty())
	{
		Issues.Add(TEXT("Title is empty"));
	}
	if (Stages.Num() == 0)
	{
		Issues.Add(TEXT("quest has no stages"));
	}
	if (PrerequisiteQuestIds.Contains(QuestId))
	{
		Issues.Add(TEXT("quest lists itself as a prerequisite"));
	}

	TSet<FName> StageIds;
	TSet<FName> ObjectiveIds;
	for (int32 StageIndex = 0; StageIndex < Stages.Num(); ++StageIndex)
	{
		const FMeridianQuestStageDef& Stage = Stages[StageIndex];
		bool bDuplicate = false;
		StageIds.Add(Stage.StageId, &bDuplicate);
		if (!MeridianIds::IsValidLocalId(Stage.StageId) || bDuplicate)
		{
			Issues.Add(FString::Printf(TEXT("stage %d has an invalid or duplicate StageId '%s'"), StageIndex, *Stage.StageId.ToString()));
		}

		int32 RequiredCount = 0;
		for (const FMeridianObjectiveDef& Objective : Stage.Objectives)
		{
			bDuplicate = false;
			ObjectiveIds.Add(Objective.ObjectiveId, &bDuplicate);
			if (!MeridianIds::IsValidLocalId(Objective.ObjectiveId) || bDuplicate)
			{
				Issues.Add(FString::Printf(TEXT("invalid or duplicate ObjectiveId '%s'"), *Objective.ObjectiveId.ToString()));
			}
			RequiredCount += Objective.bOptional ? 0 : 1;
		}
		if (RequiredCount == 0)
		{
			Issues.Add(FString::Printf(TEXT("stage '%s' has no required objective"), *Stage.StageId.ToString()));
		}
	}

	for (const FMeridianItemGrant& Grant : RewardItems)
	{
		if (!Grant.Item || Grant.Quantity < 1)
		{
			Issues.Add(TEXT("reward item is null or has quantity < 1"));
		}
	}

	for (const FGameplayTag& Ability : RewardAbilities)
	{
		if (!Ability.ToString().StartsWith(TEXT("Ability.")))
		{
			Issues.Add(FString::Printf(TEXT("reward ability '%s' is not an Ability.* tag"), *Ability.ToString()));
		}
	}
	for (const FGameplayTag& World : UnlockWorldIds)
	{
		if (!World.ToString().StartsWith(TEXT("World.")))
		{
			Issues.Add(FString::Printf(TEXT("unlock world '%s' is not a World.* tag"), *World.ToString()));
		}
	}

	auto CheckIdList = [&Issues](const TArray<FName>& Ids, const TCHAR* Prefix, const TCHAR* What)
	{
		TSet<FName> Seen;
		for (const FName Id : Ids)
		{
			bool bDuplicate = false;
			Seen.Add(Id, &bDuplicate);
			if (!MeridianIds::IsValidNamespacedId(Id, Prefix) || bDuplicate)
			{
				Issues.Add(FString::Printf(TEXT("invalid or duplicate %s '%s' (expected %s.*)"), What, *Id.ToString(), Prefix));
			}
		}
	};
	CheckIdList(RewardEvidenceIds, TEXT("Evidence"), TEXT("evidence ID"));
	CheckIdList(UnlockHubRoomIds, TEXT("Hub"), TEXT("hub room ID"));

	// State effects must target documented keys with the right type and an allowed value.
	TSet<FName> EffectKeys;
	for (const FMeridianStateEffect& Effect : CompletionStateEffects)
	{
		bool bDuplicate = false;
		EffectKeys.Add(Effect.Key, &bDuplicate);
		FMeridianWorldStateStore Scratch;
		const FMeridianResult Check = Scratch.Apply(FMeridianWorldStateRegistry::Project(), Effect);
		if (bDuplicate || !Check.IsOk())
		{
			Issues.Add(FString::Printf(TEXT("state effect on '%s' is invalid: %s"), *Effect.Key.ToString(),
				bDuplicate ? TEXT("duplicate key") : *Check.ToString()));
		}
	}

	if (Issues.Num() > 0)
	{
		return FMeridianResult::Fail(EMeridianReason::InvalidArgument,
			FString::Printf(TEXT("%s: %s"), *GetName(), *FString::Join(Issues, TEXT("; "))));
	}
	return FMeridianResult::Ok();
}

FPrimaryAssetId UMeridianQuestDefinition::GetPrimaryAssetId() const
{
	return FPrimaryAssetId(PrimaryAssetType, GetFName());
}

#if WITH_EDITOR
EDataValidationResult UMeridianQuestDefinition::IsDataValid(FDataValidationContext& Context) const
{
	const EDataValidationResult SuperResult = Super::IsDataValid(Context);
	const FMeridianResult Check = Validate();
	if (!Check.IsOk())
	{
		Context.AddError(FText::FromString(Check.Detail));
		return EDataValidationResult::Invalid;
	}
	return SuperResult == EDataValidationResult::Invalid ? EDataValidationResult::Invalid : EDataValidationResult::Valid;
}
#endif
