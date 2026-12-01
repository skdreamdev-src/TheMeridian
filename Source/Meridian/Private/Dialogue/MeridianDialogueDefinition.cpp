#include "Dialogue/MeridianDialogueDefinition.h"
#include "Core/MeridianGameplayTags.h"
#include "Core/MeridianIds.h"

#if WITH_EDITOR
#include "Misc/DataValidation.h"
#endif

const FPrimaryAssetType UMeridianDialogueDefinition::PrimaryAssetType(FName(TEXT("MeridianDialogue")));

namespace
{
	void CheckDialogueCondition(const FMeridianDialogueCondition& Condition, const FString& Where, TArray<FString>& Issues)
	{
		bool bValid = true;
		switch (Condition.Type)
		{
		case EMeridianDialogueConditionType::ChoiceFlagEquals:
			bValid = MeridianIds::IsValidNamespacedId(Condition.Key, TEXT("Choice")) && MeridianIds::IsValidLocalId(Condition.FlagValue);
			break;
		case EMeridianDialogueConditionType::QuestStateIs:
			bValid = MeridianIds::IsValidNamespacedId(Condition.Key, TEXT("Quest"));
			break;
		case EMeridianDialogueConditionType::WorldStateBoolIs:
		{
			const FMeridianStateKeyDef* Def = FMeridianWorldStateRegistry::Project().Find(Condition.Key);
			bValid = Def && Def->Type == EMeridianStateType::Bool;
			break;
		}
		case EMeridianDialogueConditionType::HasEvidence:
			bValid = MeridianIds::IsValidNamespacedId(Condition.Key, TEXT("Evidence"));
			break;
		case EMeridianDialogueConditionType::AbilityUnlocked:
			bValid = MeridianTags::GetAllAbilityIds().Contains(Condition.Ability);
			break;
		case EMeridianDialogueConditionType::ObjectiveCompleted:
			bValid = MeridianIds::IsValidNamespacedId(Condition.Key, TEXT("Quest")) && MeridianIds::IsValidLocalId(Condition.FlagValue);
			break;
		case EMeridianDialogueConditionType::WorldStateEnumIs:
		{
			const FMeridianStateKeyDef* Def = FMeridianWorldStateRegistry::Project().Find(Condition.Key);
			bValid = Def && Def->Type == EMeridianStateType::Enum && Def->EnumValues.Contains(Condition.FlagValue);
			break;
		}
		case EMeridianDialogueConditionType::WorldStateIntAtLeast:
		{
			const FMeridianStateKeyDef* Def = FMeridianWorldStateRegistry::Project().Find(Condition.Key);
			bValid = Def && Def->Type == EMeridianStateType::Int;
			break;
		}
		}
		if (!bValid)
		{
			Issues.Add(FString::Printf(TEXT("%s: invalid %s condition on '%s'"), *Where,
				*StaticEnum<EMeridianDialogueConditionType>()->GetNameStringByValue(static_cast<int64>(Condition.Type)), *Condition.Key.ToString()));
		}
	}

	void CheckDialogueConsequence(const FMeridianDialogueConsequence& Consequence, const FString& Where, TArray<FString>& Issues)
	{
		bool bValid = true;
		switch (Consequence.Type)
		{
		case EMeridianDialogueConsequenceType::SetChoiceFlag:
			bValid = MeridianIds::IsValidNamespacedId(Consequence.Key, TEXT("Choice")) && MeridianIds::IsValidLocalId(Consequence.FlagValue);
			break;
		case EMeridianDialogueConsequenceType::AdjustRelationship:
			bValid = MeridianIds::IsValidNamespacedId(Consequence.Key, TEXT("Character")) && Consequence.RelationshipDelta != 0;
			break;
		case EMeridianDialogueConsequenceType::RecordEvidence:
			bValid = MeridianIds::IsValidNamespacedId(Consequence.Key, TEXT("Evidence"));
			break;
		case EMeridianDialogueConsequenceType::SetWorldState:
		{
			FMeridianWorldStateStore Scratch;
			bValid = Scratch.Apply(FMeridianWorldStateRegistry::Project(), Consequence.StateEffect).IsOk();
			break;
		}
		}
		if (!bValid)
		{
			Issues.Add(FString::Printf(TEXT("%s: invalid %s consequence"), *Where,
				*StaticEnum<EMeridianDialogueConsequenceType>()->GetNameStringByValue(static_cast<int64>(Consequence.Type))));
		}
	}
}

const FMeridianDialogueNode* UMeridianDialogueDefinition::FindNode(FName NodeId) const
{
	return Nodes.FindByPredicate([NodeId](const FMeridianDialogueNode& Node) { return Node.NodeId == NodeId; });
}

FMeridianResult UMeridianDialogueDefinition::Validate() const
{
	TArray<FString> Issues;

	if (!MeridianIds::IsValidNamespacedId(DialogueId, TEXT("Dialogue")))
	{
		Issues.Add(FString::Printf(TEXT("DialogueId '%s' is not a valid Dialogue.* ID"), *DialogueId.ToString()));
	}
	if (!MeridianTags::GetAllWorldIds().Contains(WorldId))
	{
		Issues.Add(FString::Printf(TEXT("WorldId '%s' is not a known world"), *WorldId.ToString()));
	}
	if (!FindNode(StartNodeId))
	{
		Issues.Add(FString::Printf(TEXT("StartNodeId '%s' does not exist"), *StartNodeId.ToString()));
	}

	auto LinkResolves = [this](FName Target) { return Target.IsNone() || FindNode(Target) != nullptr; };

	TSet<FName> NodeIds;
	for (const FMeridianDialogueNode& Node : Nodes)
	{
		const FString Where = FString::Printf(TEXT("node '%s'"), *Node.NodeId.ToString());
		bool bDuplicate = false;
		NodeIds.Add(Node.NodeId, &bDuplicate);
		if (!MeridianIds::IsValidLocalId(Node.NodeId) || bDuplicate)
		{
			Issues.Add(Where + TEXT(": invalid or duplicate node ID"));
		}
		if (!Node.SpeakerId.IsNone() && !MeridianIds::IsValidNamespacedId(Node.SpeakerId, TEXT("Character")))
		{
			Issues.Add(Where + TEXT(": SpeakerId must be None or a Character.* ID"));
		}
		if (Node.Text.IsEmpty())
		{
			Issues.Add(Where + TEXT(": text is empty"));
		}

		if (Node.Choices.Num() == 0)
		{
			if (!LinkResolves(Node.NextNodeId))
			{
				Issues.Add(Where + FString::Printf(TEXT(": NextNodeId '%s' does not exist"), *Node.NextNodeId.ToString()));
			}
			continue;
		}

		if (!Node.NextNodeId.IsNone())
		{
			Issues.Add(Where + TEXT(": has choices, so NextNodeId must be None (choices decide the next node)"));
		}
		TSet<FName> ChoiceIds;
		bool bHasFallback = false;
		for (const FMeridianDialogueChoice& Choice : Node.Choices)
		{
			const FString ChoiceWhere = Where + FString::Printf(TEXT(" choice '%s'"), *Choice.ChoiceId.ToString());
			bDuplicate = false;
			ChoiceIds.Add(Choice.ChoiceId, &bDuplicate);
			if (!MeridianIds::IsValidLocalId(Choice.ChoiceId) || bDuplicate)
			{
				Issues.Add(ChoiceWhere + TEXT(": invalid or duplicate choice ID"));
			}
			if (Choice.Text.IsEmpty())
			{
				Issues.Add(ChoiceWhere + TEXT(": text is empty"));
			}
			if (!LinkResolves(Choice.NextNodeId))
			{
				Issues.Add(ChoiceWhere + FString::Printf(TEXT(": NextNodeId '%s' does not exist"), *Choice.NextNodeId.ToString()));
			}
			bHasFallback |= Choice.Conditions.Num() == 0;
			for (const FMeridianDialogueCondition& Condition : Choice.Conditions)
			{
				CheckDialogueCondition(Condition, ChoiceWhere, Issues);
			}
			for (const FMeridianDialogueConsequence& Consequence : Choice.Consequences)
			{
				CheckDialogueConsequence(Consequence, ChoiceWhere, Issues);
			}
		}
		if (!bHasFallback)
		{
			Issues.Add(Where + TEXT(": every choice is conditional; add one unconditional choice so the conversation cannot dead-end"));
		}
	}

	// Every node must be reachable from the start (no orphaned lines).
	TSet<FName> Reached;
	TArray<FName> Frontier;
	if (FindNode(StartNodeId))
	{
		Frontier.Add(StartNodeId);
	}
	while (Frontier.Num() > 0)
	{
		const FName Current = Frontier.Pop();
		bool bSeen = false;
		Reached.Add(Current, &bSeen);
		const FMeridianDialogueNode* Node = bSeen ? nullptr : FindNode(Current);
		if (!Node)
		{
			continue;
		}
		if (!Node->NextNodeId.IsNone())
		{
			Frontier.Add(Node->NextNodeId);
		}
		for (const FMeridianDialogueChoice& Choice : Node->Choices)
		{
			if (!Choice.NextNodeId.IsNone())
			{
				Frontier.Add(Choice.NextNodeId);
			}
		}
	}
	for (const FMeridianDialogueNode& Node : Nodes)
	{
		if (!Reached.Contains(Node.NodeId))
		{
			Issues.Add(FString::Printf(TEXT("node '%s' is unreachable from the start node"), *Node.NodeId.ToString()));
		}
	}

	if (Issues.Num() > 0)
	{
		return FMeridianResult::Fail(EMeridianReason::InvalidArgument,
			FString::Printf(TEXT("%s: %s"), *GetName(), *FString::Join(Issues, TEXT("; "))));
	}
	return FMeridianResult::Ok();
}

FPrimaryAssetId UMeridianDialogueDefinition::GetPrimaryAssetId() const
{
	return FPrimaryAssetId(PrimaryAssetType, GetFName());
}

#if WITH_EDITOR
EDataValidationResult UMeridianDialogueDefinition::IsDataValid(FDataValidationContext& Context) const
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
