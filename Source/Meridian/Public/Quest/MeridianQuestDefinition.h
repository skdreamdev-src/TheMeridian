#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameplayTagContainer.h"
#include "Core/MeridianResult.h"
#include "World/MeridianWorldStateTypes.h"
#include "MeridianQuestDefinition.generated.h"

class UMeridianItemDefinition;

/** Quest categories (ProjectBrief/DESIGN/02_Core_Gameplay_Systems.md §5). */
UENUM(BlueprintType)
enum class EMeridianQuestCategory : uint8
{
	Main,
	Side,
	Character,
	WorldState,
	Tutorial
};

USTRUCT(BlueprintType)
struct MERIDIAN_API FMeridianObjectiveDef
{
	GENERATED_BODY()

	/** Unique within the quest, e.g. ReachOuterTerrace. Written into saves. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Quest")
	FName ObjectiveId;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Quest")
	FText ObjectiveText;

	/** Optional objectives never block stage progress; unfinished ones become Skipped when the stage advances. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Quest")
	bool bOptional = false;
};

USTRUCT(BlueprintType)
struct MERIDIAN_API FMeridianQuestStageDef
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Quest")
	FName StageId;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Quest")
	TArray<FMeridianObjectiveDef> Objectives;
};

USTRUCT(BlueprintType)
struct MERIDIAN_API FMeridianItemGrant
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Quest")
	TObjectPtr<UMeridianItemDefinition> Item = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Quest", meta = (ClampMin = "1"))
	int32 Quantity = 1;
};

/**
 * Data definition of one quest/mission
 * (ProjectBrief/DESIGN/Campaign/Chapter_Sequence_and_Mission_Board.md, "Mission data fields").
 * Fields not yet needed by M1 (dialogue refs, checkpoint rules, QA test IDs) are added with their systems.
 */
UCLASS(BlueprintType)
class MERIDIAN_API UMeridianQuestDefinition : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	static const FPrimaryAssetType PrimaryAssetType;

	/** Stable ID, e.g. Quest.W01.RootsThroughStone. Written into saves. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Quest")
	FName QuestId;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Quest", meta = (Categories = "World"))
	FGameplayTag WorldId;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Quest")
	EMeridianQuestCategory Category = EMeridianQuestCategory::Main;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Quest")
	FText Title;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Quest", meta = (MultiLine = "true"))
	FText Summary;

	/** Quests that must be Completed before this one can start. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Quest")
	TArray<FName> PrerequisiteQuestIds;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Quest")
	TArray<FMeridianQuestStageDef> Stages;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Rewards")
	TArray<FMeridianItemGrant> RewardItems;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Rewards", meta = (Categories = "Ability"))
	FGameplayTagContainer RewardAbilities;

	/** Journal evidence recorded on completion, e.g. Evidence.W01.ArchiveSequence. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Rewards")
	TArray<FName> RewardEvidenceIds;

	/** World-state changes on completion ("state changes" in the mission data fields; World State Matrix "Set by"). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Completion")
	TArray<FMeridianStateEffect> CompletionStateEffects;

	/** Worlds whose gates open on completion. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Completion", meta = (Categories = "World"))
	FGameplayTagContainer UnlockWorldIds;

	/** Meridian hub rooms/wings that open on completion, e.g. Hub.ArchiveWing. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Completion")
	TArray<FName> UnlockHubRoomIds;

	/** Key used by save migrations if this quest's structure changes after release. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Quest")
	FName SaveMigrationKey;

	/** Returns the stage index containing ObjectiveId, or INDEX_NONE. */
	int32 FindStageOfObjective(FName ObjectiveId) const;

	FMeridianResult Validate() const;

	virtual FPrimaryAssetId GetPrimaryAssetId() const override;

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(class FDataValidationContext& Context) const override;
#endif
};
