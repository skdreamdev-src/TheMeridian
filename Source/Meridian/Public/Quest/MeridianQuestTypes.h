#pragma once

#include "CoreMinimal.h"
#include "Core/MeridianResult.h"
#include "MeridianQuestTypes.generated.h"

class UMeridianQuestDefinition;

UENUM(BlueprintType)
enum class EMeridianQuestState : uint8
{
	NotStarted,
	Active,
	Completed,
	Failed
};

/** Objective states from ProjectBrief/TECHNICAL/02_System_Contracts.md. Locked = stage not yet reached (not stored). */
UENUM(BlueprintType)
enum class EMeridianObjectiveState : uint8
{
	Locked,
	Available,
	Active,
	Completed,
	Failed,
	Skipped
};

/** Persisted progress of one quest. */
USTRUCT(BlueprintType)
struct MERIDIAN_API FMeridianQuestRecord
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Quest")
	EMeridianQuestState State = EMeridianQuestState::NotStarted;

	UPROPERTY(BlueprintReadOnly, Category = "Quest")
	int32 StageIndex = 0;

	/** Every objective of every reached stage. */
	UPROPERTY(BlueprintReadOnly, Category = "Quest")
	TMap<FName, EMeridianObjectiveState> Objectives;
};

/** Persisted quest log (lives inside the save). */
USTRUCT(BlueprintType)
struct MERIDIAN_API FMeridianQuestLog
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Quest")
	TMap<FName, FMeridianQuestRecord> Quests;

	EMeridianQuestState GetQuestState(FName QuestId) const;
	EMeridianObjectiveState GetObjectiveState(FName QuestId, FName ObjectiveId) const;
};

/** What a CompleteObjective call caused. */
USTRUCT(BlueprintType)
struct MERIDIAN_API FMeridianObjectiveUpdate
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Quest")
	bool bStageAdvanced = false;

	UPROPERTY(BlueprintReadOnly, Category = "Quest")
	bool bQuestCompleted = false;
};

/** Pure quest rules operating on a quest log. Rewards are applied separately (MeridianQuestRewards.h). */
namespace MeridianQuest
{
	MERIDIAN_API FMeridianResult CanStart(const FMeridianQuestLog& Log, const UMeridianQuestDefinition& Quest);
	MERIDIAN_API FMeridianResult Start(FMeridianQuestLog& Log, const UMeridianQuestDefinition& Quest);
	MERIDIAN_API FMeridianResult CompleteObjective(FMeridianQuestLog& Log, const UMeridianQuestDefinition& Quest,
		FName ObjectiveId, FMeridianObjectiveUpdate& OutUpdate);

	/** Active -> Failed; active objectives become Failed. */
	MERIDIAN_API FMeridianResult Fail(FMeridianQuestLog& Log, FName QuestId);

	/** Recovery: a Failed quest returns to NotStarted so it can be retried. */
	MERIDIAN_API FMeridianResult ResetFailed(FMeridianQuestLog& Log, FName QuestId);
}
