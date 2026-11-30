#include "Quest/MeridianQuestTypes.h"
#include "Quest/MeridianQuestDefinition.h"

namespace
{
	void ActivateStage(FMeridianQuestRecord& Record, const FMeridianQuestStageDef& Stage)
	{
		for (const FMeridianObjectiveDef& Objective : Stage.Objectives)
		{
			Record.Objectives.Add(Objective.ObjectiveId, EMeridianObjectiveState::Active);
		}
	}

	bool AreRequiredObjectivesComplete(const FMeridianQuestRecord& Record, const FMeridianQuestStageDef& Stage)
	{
		for (const FMeridianObjectiveDef& Objective : Stage.Objectives)
		{
			if (!Objective.bOptional && Record.Objectives.FindRef(Objective.ObjectiveId) != EMeridianObjectiveState::Completed)
			{
				return false;
			}
		}
		return true;
	}
}

EMeridianQuestState FMeridianQuestLog::GetQuestState(FName QuestId) const
{
	const FMeridianQuestRecord* Record = Quests.Find(QuestId);
	return Record ? Record->State : EMeridianQuestState::NotStarted;
}

EMeridianObjectiveState FMeridianQuestLog::GetObjectiveState(FName QuestId, FName ObjectiveId) const
{
	const FMeridianQuestRecord* Record = Quests.Find(QuestId);
	if (!Record)
	{
		return EMeridianObjectiveState::Locked;
	}
	const EMeridianObjectiveState* State = Record->Objectives.Find(ObjectiveId);
	return State ? *State : EMeridianObjectiveState::Locked;
}

namespace MeridianQuest
{
	FMeridianResult CanStart(const FMeridianQuestLog& Log, const UMeridianQuestDefinition& Quest)
	{
		const FMeridianResult Valid = Quest.Validate();
		if (!Valid.IsOk())
		{
			return Valid;
		}

		switch (Log.GetQuestState(Quest.QuestId))
		{
		case EMeridianQuestState::Active:
			return FMeridianResult::Fail(EMeridianReason::QuestAlreadyStarted, Quest.QuestId.ToString());
		case EMeridianQuestState::Completed:
		case EMeridianQuestState::Failed:
			return FMeridianResult::Fail(EMeridianReason::QuestAlreadyFinished, Quest.QuestId.ToString());
		default:
			break;
		}

		TArray<FString> Missing;
		for (const FName PrereqId : Quest.PrerequisiteQuestIds)
		{
			if (Log.GetQuestState(PrereqId) != EMeridianQuestState::Completed)
			{
				Missing.Add(PrereqId.ToString());
			}
		}
		if (Missing.Num() > 0)
		{
			return FMeridianResult::Fail(EMeridianReason::QuestPrerequisitesNotMet,
				FString::Printf(TEXT("%s needs: %s"), *Quest.QuestId.ToString(), *FString::Join(Missing, TEXT(", "))));
		}
		return FMeridianResult::Ok();
	}

	FMeridianResult Start(FMeridianQuestLog& Log, const UMeridianQuestDefinition& Quest)
	{
		FMeridianResult Result = CanStart(Log, Quest);
		if (!Result.IsOk())
		{
			return Result;
		}

		FMeridianQuestRecord Record;
		Record.State = EMeridianQuestState::Active;
		Record.StageIndex = 0;
		ActivateStage(Record, Quest.Stages[0]);
		Log.Quests.Add(Quest.QuestId, MoveTemp(Record));
		return FMeridianResult::Ok();
	}

	FMeridianResult CompleteObjective(FMeridianQuestLog& Log, const UMeridianQuestDefinition& Quest,
		FName ObjectiveId, FMeridianObjectiveUpdate& OutUpdate)
	{
		OutUpdate = FMeridianObjectiveUpdate();

		FMeridianQuestRecord* Record = Log.Quests.Find(Quest.QuestId);
		if (!Record || Record->State != EMeridianQuestState::Active)
		{
			return FMeridianResult::Fail(EMeridianReason::QuestNotActive, Quest.QuestId.ToString());
		}
		if (!Quest.Stages.IsValidIndex(Record->StageIndex))
		{
			return FMeridianResult::Fail(EMeridianReason::InvalidArgument,
				FString::Printf(TEXT("%s: saved stage index %d does not exist in the definition"), *Quest.QuestId.ToString(), Record->StageIndex));
		}

		const int32 ObjectiveStage = Quest.FindStageOfObjective(ObjectiveId);
		if (ObjectiveStage != Record->StageIndex)
		{
			return FMeridianResult::Fail(EMeridianReason::ObjectiveNotInCurrentStage,
				FString::Printf(TEXT("%s.%s (objective stage %d, current stage %d)"),
					*Quest.QuestId.ToString(), *ObjectiveId.ToString(), ObjectiveStage, Record->StageIndex));
		}

		EMeridianObjectiveState& ObjectiveState = Record->Objectives.FindOrAdd(ObjectiveId, EMeridianObjectiveState::Active);
		if (ObjectiveState == EMeridianObjectiveState::Completed)
		{
			return FMeridianResult::Fail(EMeridianReason::ObjectiveAlreadyComplete,
				FString::Printf(TEXT("%s.%s"), *Quest.QuestId.ToString(), *ObjectiveId.ToString()));
		}
		ObjectiveState = EMeridianObjectiveState::Completed;

		const FMeridianQuestStageDef& Stage = Quest.Stages[Record->StageIndex];
		if (!AreRequiredObjectivesComplete(*Record, Stage))
		{
			return FMeridianResult::Ok();
		}

		// Stage finished: unfinished optional objectives are recorded as Skipped (never silently lost).
		for (const FMeridianObjectiveDef& Objective : Stage.Objectives)
		{
			EMeridianObjectiveState& State = Record->Objectives.FindOrAdd(Objective.ObjectiveId, EMeridianObjectiveState::Active);
			if (State == EMeridianObjectiveState::Active || State == EMeridianObjectiveState::Available)
			{
				State = EMeridianObjectiveState::Skipped;
			}
		}

		if (Record->StageIndex + 1 < Quest.Stages.Num())
		{
			++Record->StageIndex;
			ActivateStage(*Record, Quest.Stages[Record->StageIndex]);
			OutUpdate.bStageAdvanced = true;
		}
		else
		{
			Record->State = EMeridianQuestState::Completed;
			OutUpdate.bQuestCompleted = true;
		}
		return FMeridianResult::Ok();
	}

	FMeridianResult Fail(FMeridianQuestLog& Log, FName QuestId)
	{
		FMeridianQuestRecord* Record = Log.Quests.Find(QuestId);
		if (!Record || Record->State != EMeridianQuestState::Active)
		{
			return FMeridianResult::Fail(EMeridianReason::QuestNotActive, QuestId.ToString());
		}
		Record->State = EMeridianQuestState::Failed;
		for (TPair<FName, EMeridianObjectiveState>& Pair : Record->Objectives)
		{
			if (Pair.Value == EMeridianObjectiveState::Active || Pair.Value == EMeridianObjectiveState::Available)
			{
				Pair.Value = EMeridianObjectiveState::Failed;
			}
		}
		return FMeridianResult::Ok();
	}

	FMeridianResult ResetFailed(FMeridianQuestLog& Log, FName QuestId)
	{
		const FMeridianQuestRecord* Record = Log.Quests.Find(QuestId);
		if (!Record || Record->State != EMeridianQuestState::Failed)
		{
			return FMeridianResult::Fail(EMeridianReason::InvalidArgument,
				FString::Printf(TEXT("%s is not in the Failed state"), *QuestId.ToString()));
		}
		Log.Quests.Remove(QuestId);
		return FMeridianResult::Ok();
	}
}
