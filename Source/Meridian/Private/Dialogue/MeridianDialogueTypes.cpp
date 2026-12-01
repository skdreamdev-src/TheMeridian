#include "Dialogue/MeridianDialogueTypes.h"
#include "Dialogue/MeridianDialogueDefinition.h"
#include "Algo/AllOf.h"

namespace
{
	FMeridianResult ApplyDialogueConsequence(const FMeridianDialogueConsequence& Consequence, FMeridianSaveData& Profile,
		const FMeridianWorldStateRegistry& Registry)
	{
		switch (Consequence.Type)
		{
		case EMeridianDialogueConsequenceType::SetChoiceFlag:
			Profile.Narrative.ChoiceFlags.Add(Consequence.Key, Consequence.FlagValue);
			return FMeridianResult::Ok();
		case EMeridianDialogueConsequenceType::AdjustRelationship:
			Profile.Narrative.RelationshipStates.FindOrAdd(Consequence.Key) += Consequence.RelationshipDelta;
			return FMeridianResult::Ok();
		case EMeridianDialogueConsequenceType::RecordEvidence:
			Profile.Journal.EvidenceIds.AddUnique(Consequence.Key);
			return FMeridianResult::Ok();
		case EMeridianDialogueConsequenceType::SetWorldState:
			return Profile.WorldProgress.WorldState.Apply(Registry, Consequence.StateEffect);
		}
		return FMeridianResult::Fail(EMeridianReason::InvalidArgument, TEXT("unknown consequence type"));
	}

	FMeridianResult MoveToNode(FMeridianDialogueSession& Session, const UMeridianDialogueDefinition& Dialogue, FName NextNodeId)
	{
		if (NextNodeId.IsNone())
		{
			Session.bRunning = false;
			Session.CurrentNodeId = NAME_None;
			return FMeridianResult::Ok();
		}
		if (!Dialogue.FindNode(NextNodeId))
		{
			// Validation prevents this; end the conversation rather than leave the player stuck.
			Session.bRunning = false;
			return FMeridianResult::Fail(EMeridianReason::DialogueNodeNotFound,
				FString::Printf(TEXT("%s: node '%s'"), *Dialogue.DialogueId.ToString(), *NextNodeId.ToString()));
		}
		Session.CurrentNodeId = NextNodeId;
		return FMeridianResult::Ok();
	}
}

namespace MeridianDialogue
{
	FMeridianResult Start(FMeridianDialogueSession& Session, const UMeridianDialogueDefinition& Dialogue)
	{
		if (!Dialogue.FindNode(Dialogue.StartNodeId))
		{
			return FMeridianResult::Fail(EMeridianReason::DialogueNodeNotFound,
				FString::Printf(TEXT("%s has no start node '%s'"), *Dialogue.DialogueId.ToString(), *Dialogue.StartNodeId.ToString()));
		}
		Session.DialogueId = Dialogue.DialogueId;
		Session.CurrentNodeId = Dialogue.StartNodeId;
		Session.bRunning = true;
		return FMeridianResult::Ok();
	}

	const FMeridianDialogueNode* GetCurrentNode(const FMeridianDialogueSession& Session, const UMeridianDialogueDefinition& Dialogue)
	{
		return Session.bRunning && Session.DialogueId == Dialogue.DialogueId ? Dialogue.FindNode(Session.CurrentNodeId) : nullptr;
	}

	bool EvaluateCondition(const FMeridianDialogueCondition& Condition, const FMeridianSaveData& Profile,
		const FMeridianWorldStateRegistry& Registry)
	{
		bool bPass = false;
		switch (Condition.Type)
		{
		case EMeridianDialogueConditionType::ChoiceFlagEquals:
		{
			const FName* Value = Profile.Narrative.ChoiceFlags.Find(Condition.Key);
			bPass = Value && *Value == Condition.FlagValue;
			break;
		}
		case EMeridianDialogueConditionType::QuestStateIs:
			bPass = Profile.WorldProgress.QuestLog.GetQuestState(Condition.Key) == Condition.QuestState;
			break;
		case EMeridianDialogueConditionType::WorldStateBoolIs:
		{
			bool bValue = false;
			bPass = Profile.WorldProgress.WorldState.GetBool(Registry, Condition.Key, bValue).IsOk() && bValue == Condition.bBoolValue;
			break;
		}
		case EMeridianDialogueConditionType::HasEvidence:
			bPass = Profile.Journal.EvidenceIds.Contains(Condition.Key);
			break;
		case EMeridianDialogueConditionType::WorldStateEnumIs:
		{
			FName Value;
			bPass = Profile.WorldProgress.WorldState.GetEnum(Registry, Condition.Key, Value).IsOk() && Value == Condition.FlagValue;
			break;
		}
		case EMeridianDialogueConditionType::WorldStateIntAtLeast:
		{
			int32 Value = 0;
			bPass = Profile.WorldProgress.WorldState.GetInt(Registry, Condition.Key, Value).IsOk() && Value >= Condition.IntValue;
			break;
		}
		case EMeridianDialogueConditionType::AbilityUnlocked:
			bPass = Profile.Player.UnlockedAbilities.HasTagExact(Condition.Ability);
			break;
		case EMeridianDialogueConditionType::ObjectiveCompleted:
		{
			const EMeridianObjectiveState State = Profile.WorldProgress.QuestLog.GetObjectiveState(Condition.Key, Condition.FlagValue);
			bPass = State == EMeridianObjectiveState::Completed || State == EMeridianObjectiveState::Skipped
				|| Profile.WorldProgress.QuestLog.GetQuestState(Condition.Key) == EMeridianQuestState::Completed;
			break;
		}
		}
		return Condition.bNegate ? !bPass : bPass;
	}

	TArray<FName> GetAvailableChoices(const FMeridianDialogueSession& Session, const UMeridianDialogueDefinition& Dialogue,
		const FMeridianSaveData& Profile, const FMeridianWorldStateRegistry& Registry)
	{
		TArray<FName> Available;
		if (const FMeridianDialogueNode* Node = GetCurrentNode(Session, Dialogue))
		{
			for (const FMeridianDialogueChoice& Choice : Node->Choices)
			{
				const bool bAllPass = Algo::AllOf(Choice.Conditions, [&](const FMeridianDialogueCondition& Condition)
				{
					return EvaluateCondition(Condition, Profile, Registry);
				});
				if (bAllPass)
				{
					Available.Add(Choice.ChoiceId);
				}
			}
		}
		return Available;
	}

	FMeridianResult Advance(FMeridianDialogueSession& Session, const UMeridianDialogueDefinition& Dialogue)
	{
		const FMeridianDialogueNode* Node = GetCurrentNode(Session, Dialogue);
		if (!Node)
		{
			return FMeridianResult::Fail(EMeridianReason::DialogueNotRunning, Dialogue.DialogueId.ToString());
		}
		if (Node->Choices.Num() > 0)
		{
			return FMeridianResult::Fail(EMeridianReason::DialogueAwaitingChoice,
				FString::Printf(TEXT("%s node '%s'"), *Dialogue.DialogueId.ToString(), *Node->NodeId.ToString()));
		}
		return MoveToNode(Session, Dialogue, Node->NextNodeId);
	}

	FMeridianResult Choose(FMeridianDialogueSession& Session, const UMeridianDialogueDefinition& Dialogue, FName ChoiceId,
		FMeridianSaveData& Profile, const FMeridianWorldStateRegistry& Registry)
	{
		const FMeridianDialogueNode* Node = GetCurrentNode(Session, Dialogue);
		if (!Node)
		{
			return FMeridianResult::Fail(EMeridianReason::DialogueNotRunning, Dialogue.DialogueId.ToString());
		}
		const FMeridianDialogueChoice* Choice = Node->Choices.FindByPredicate(
			[ChoiceId](const FMeridianDialogueChoice& Candidate) { return Candidate.ChoiceId == ChoiceId; });
		if (!Choice || !GetAvailableChoices(Session, Dialogue, Profile, Registry).Contains(ChoiceId))
		{
			return FMeridianResult::Fail(EMeridianReason::DialogueChoiceUnavailable,
				FString::Printf(TEXT("%s node '%s' choice '%s'"), *Dialogue.DialogueId.ToString(), *Node->NodeId.ToString(), *ChoiceId.ToString()));
		}

		FMeridianSaveData Working = Profile;
		for (const FMeridianDialogueConsequence& Consequence : Choice->Consequences)
		{
			const FMeridianResult Result = ApplyDialogueConsequence(Consequence, Working, Registry);
			if (!Result.IsOk())
			{
				return Result;
			}
		}
		Profile = MoveTemp(Working);
		return MoveToNode(Session, Dialogue, Choice->NextNodeId);
	}

	float GetSubtitleSeconds(const FMeridianDialogueNode& Node)
	{
		if (Node.SubtitleSeconds > 0.0f)
		{
			return Node.SubtitleSeconds;
		}
		TArray<FString> Words;
		Node.Text.ToString().ParseIntoArrayWS(Words);
		return FMath::Clamp(1.0f + 0.35f * Words.Num(), 2.0f, 12.0f);
	}

	FMeridianSubtitle MakeSubtitle(const FMeridianDialogueNode& Node, const FMeridianAccessibilitySettings& Settings)
	{
		FMeridianSubtitle Subtitle;
		Subtitle.bVisible = Settings.bSubtitlesEnabled;
		Subtitle.SpeakerId = Node.SpeakerId;
		Subtitle.bShowSpeakerLabel = Settings.bSubtitleSpeakerLabels && !Node.SpeakerId.IsNone();
		Subtitle.Text = Node.Text;
		Subtitle.DisplaySeconds = GetSubtitleSeconds(Node);
		Subtitle.Size = Settings.SubtitleSize;
		Subtitle.BackgroundOpacity = Settings.SubtitleBackgroundOpacity;
		return Subtitle;
	}
}
