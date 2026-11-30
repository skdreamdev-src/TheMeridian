#include "Quest/MeridianQuestSubsystem.h"
#include "Meridian.h"
#include "Quest/MeridianQuestDefinition.h"
#include "Quest/MeridianQuestRewards.h"
#include "Save/MeridianSaveSubsystem.h"
#include "Core/MeridianProfileAccess.h"
#include "Engine/AssetManager.h"

namespace
{
	FMeridianResult ReportQuest(const TCHAR* Operation, const FMeridianResult& Result)
	{
		return MeridianProfile::LogIfFailed(TEXT("Quest"), Operation, Result);
	}
}

void UMeridianQuestSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	if (UAssetManager* AssetManager = UAssetManager::GetIfInitialized())
	{
		TArray<FPrimaryAssetId> Ids;
		AssetManager->GetPrimaryAssetIdList(UMeridianQuestDefinition::PrimaryAssetType, Ids);
		for (const FPrimaryAssetId& Id : Ids)
		{
			// Quest definitions are small data assets; loading them all up front keeps lookups simple.
			Remember(Cast<UMeridianQuestDefinition>(AssetManager->GetPrimaryAssetPath(Id).TryLoad()));
		}
	}
	UE_LOG(LogMeridian, Log, TEXT("Quest: %d quest definition(s) known."), KnownQuests.Num());
}

void UMeridianQuestSubsystem::Remember(UMeridianQuestDefinition* Quest)
{
	if (Quest && !Quest->QuestId.IsNone())
	{
		KnownQuests.Add(Quest->QuestId, Quest);
	}
}

UMeridianQuestDefinition* UMeridianQuestSubsystem::FindQuestDefinition(FName QuestId) const
{
	const TObjectPtr<UMeridianQuestDefinition>* Found = KnownQuests.Find(QuestId);
	return Found ? Found->Get() : nullptr;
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

	Remember(Quest);
	const FMeridianResult Result = MeridianQuest::Start(Profile->WorldProgress.QuestLog, *Quest);
	if (Result.IsOk())
	{
		Profile->WorldProgress.TrackedQuestId = Quest->QuestId;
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

	Remember(Quest);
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
		// Track another active quest, if any, once the tracked one is done.
		if (Working.WorldProgress.TrackedQuestId == Quest->QuestId)
		{
			Working.WorldProgress.TrackedQuestId = NAME_None;
			for (const TPair<FName, FMeridianQuestRecord>& Record : Working.WorldProgress.QuestLog.Quests)
			{
				if (Record.Value.State == EMeridianQuestState::Active)
				{
					Working.WorldProgress.TrackedQuestId = Record.Key;
					break;
				}
			}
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
