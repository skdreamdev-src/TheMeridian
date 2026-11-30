#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Core/MeridianResult.h"
#include "Quest/MeridianQuestTypes.h"
#include "MeridianQuestSubsystem.generated.h"

class UMeridianQuestDefinition;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FMeridianQuestStateEvent, FName, QuestId, EMeridianQuestState, NewState);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FMeridianObjectiveEvent, FName, QuestId, FName, ObjectiveId);

/** Runs quests against the active profile's quest log; applies rewards on completion. */
UCLASS()
class MERIDIAN_API UMeridianQuestSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Meridian|Quest")
	FMeridianResult StartQuest(UMeridianQuestDefinition* Quest);

	UFUNCTION(BlueprintCallable, Category = "Meridian|Quest")
	FMeridianResult CompleteObjective(UMeridianQuestDefinition* Quest, FName ObjectiveId);

	UFUNCTION(BlueprintCallable, Category = "Meridian|Quest")
	FMeridianResult FailQuest(FName QuestId);

	UFUNCTION(BlueprintCallable, Category = "Meridian|Quest")
	FMeridianResult ResetFailedQuest(FName QuestId);

	UFUNCTION(BlueprintPure, Category = "Meridian|Quest")
	EMeridianQuestState GetQuestState(FName QuestId) const;

	UFUNCTION(BlueprintPure, Category = "Meridian|Quest")
	EMeridianObjectiveState GetObjectiveState(FName QuestId, FName ObjectiveId) const;

	UPROPERTY(BlueprintAssignable, Category = "Meridian|Quest")
	FMeridianQuestStateEvent OnQuestStateChanged;

	UPROPERTY(BlueprintAssignable, Category = "Meridian|Quest")
	FMeridianObjectiveEvent OnObjectiveCompleted;
};
