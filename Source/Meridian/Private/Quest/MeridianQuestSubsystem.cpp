#include "Quest/MeridianQuestSubsystem.h"
#include "Meridian.h"
#include "Quest/MeridianQuestDefinition.h"
#include "Quest/MeridianQuestRewards.h"
#include "Save/MeridianSaveSubsystem.h"
#include "Core/MeridianProfileAccess.h"

namespace
{
	FMeridianResult ReportQuest(const TCHAR* Operation, const FMeridianResult& Result)
	{
		return MeridianProfile::LogIfFailed(TEXT("Quest"), Operation, Result);
	}
}

FMeridianResult UMeridianQuestSubsystem::StartQuest(UMeridianQuestDefinition* Quest)
{
	FMeridianSaveData* Profile = MeridianProfile::GetActive(this);
	if (!Profile)
	{
		return ReportQuest(TEXT("StartQuest"), FMeridianResult::Fail(EMeridianReason::NoActiveProfile));
	}
	if (!Quest)
	{
		return ReportQuest(TEXT("StartQuest"), FMeridianResult::Fail(EMeridianReason::InvalidArgument, TEXT("null quest")));
	}

	const FMeridianResult Result = MeridianQuest::Start(Profile->WorldProgress.QuestLog, *Quest);
	if (Result.IsOk())
	{
		OnQuestStateChanged.Broadcast(Quest->QuestId, EMeridianQuestState::Active);
	}
	return ReportQuest(TEXT("StartQuest"), Result);
}

FMeridianResult UMeridianQuestSubsystem::CompleteObjective(UMeridianQuestDefinition* Quest, FName ObjectiveId)
{
	FMeridianSaveData* Profile = MeridianProfile::GetActive(this);
	if (!Profile)
	{
		return ReportQuest(TEXT("CompleteObjective"), FMeridianResult::Fail(EMeridianReason::NoActiveProfile));
	}
	if (!Quest)
	{
		return ReportQuest(TEXT("CompleteObjective"), FMeridianResult::Fail(EMeridianReason::InvalidArgument, TEXT("null quest")));
	}

	// Apply to a copy of the profile; commit only if the objective and any rewards both succeed.
	FMeridianSaveData Working = *Profile;
	FMeridianObjectiveUpdate Update;
	FMeridianResult Result = MeridianQuest::CompleteObjective(Working.WorldProgress.QuestLog, *Quest, ObjectiveId, Update);
	if (!Result.IsOk())
	{
		return ReportQuest(TEXT("CompleteObjective"), Result);
	}

	if (Update.bQuestCompleted)
	{
		Result = MeridianQuest::ApplyCompletion(Working, *Quest);
		if (!Result.IsOk())
		{
			return ReportQuest(TEXT("ApplyCompletion"), Result);
		}
		if (!Result.Detail.IsEmpty())
		{
			UE_LOG(LogMeridian, Log, TEXT("Quest %s completion: %s"), *Quest->QuestId.ToString(), *Result.Detail);
		}
	}

	*Profile = MoveTemp(Working);
	OnObjectiveCompleted.Broadcast(Quest->QuestId, ObjectiveId);
	if (Update.bQuestCompleted)
	{
		OnQuestStateChanged.Broadcast(Quest->QuestId, EMeridianQuestState::Completed);
	}
	return Result;
}

FMeridianResult UMeridianQuestSubsystem::FailQuest(FName QuestId)
{
	FMeridianSaveData* Profile = MeridianProfile::GetActive(this);
	if (!Profile)
	{
		return ReportQuest(TEXT("FailQuest"), FMeridianResult::Fail(EMeridianReason::NoActiveProfile));
	}
	const FMeridianResult Result = MeridianQuest::Fail(Profile->WorldProgress.QuestLog, QuestId);
	if (Result.IsOk())
	{
		OnQuestStateChanged.Broadcast(QuestId, EMeridianQuestState::Failed);
	}
	return ReportQuest(TEXT("FailQuest"), Result);
}

FMeridianResult UMeridianQuestSubsystem::ResetFailedQuest(FName QuestId)
{
	FMeridianSaveData* Profile = MeridianProfile::GetActive(this);
	if (!Profile)
	{
		return ReportQuest(TEXT("ResetFailedQuest"), FMeridianResult::Fail(EMeridianReason::NoActiveProfile));
	}
	const FMeridianResult Result = MeridianQuest::ResetFailed(Profile->WorldProgress.QuestLog, QuestId);
	if (Result.IsOk())
	{
		OnQuestStateChanged.Broadcast(QuestId, EMeridianQuestState::NotStarted);
	}
	return ReportQuest(TEXT("ResetFailedQuest"), Result);
}

EMeridianQuestState UMeridianQuestSubsystem::GetQuestState(FName QuestId) const
{
	const FMeridianSaveData* Profile = MeridianProfile::GetActive(this);
	return Profile ? Profile->WorldProgress.QuestLog.GetQuestState(QuestId) : EMeridianQuestState::NotStarted;
}

EMeridianObjectiveState UMeridianQuestSubsystem::GetObjectiveState(FName QuestId, FName ObjectiveId) const
{
	const FMeridianSaveData* Profile = MeridianProfile::GetActive(this);
	return Profile ? Profile->WorldProgress.QuestLog.GetObjectiveState(QuestId, ObjectiveId) : EMeridianObjectiveState::Locked;
}
