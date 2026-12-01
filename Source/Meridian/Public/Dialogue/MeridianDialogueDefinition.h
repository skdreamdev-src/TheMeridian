#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameplayTagContainer.h"
#include "Core/MeridianResult.h"
#include "Quest/MeridianQuestTypes.h"
#include "World/MeridianWorldStateTypes.h"
#include "MeridianDialogueDefinition.generated.h"

class USoundBase;

UENUM(BlueprintType)
enum class EMeridianDialogueConditionType : uint8
{
	/** Narrative choice flag Key equals FlagValue. */
	ChoiceFlagEquals,
	/** Quest Key is in QuestState. */
	QuestStateIs,
	/** Bool world-state key Key equals bBoolValue. */
	WorldStateBoolIs,
	/** Journal contains evidence Key. */
	HasEvidence,
	/** Ability tag is unlocked. */
	AbilityUnlocked,
	/** Objective FlagValue of quest Key is Completed (or Skipped). Used by interactables to gate actions. */
	ObjectiveCompleted,
	/** Enum world-state key Key currently equals FlagValue (e.g. Dreamwalker_RuleMastery = Mastered). */
	WorldStateEnumIs,
	/** Int world-state key Key is at least IntValue (e.g. Train_Crew_Trust >= 6). Negate for "below". */
	WorldStateIntAtLeast
};

/** A condition on a choice. All conditions on a choice must pass for it to be offered. */
USTRUCT(BlueprintType)
struct MERIDIAN_API FMeridianDialogueCondition
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dialogue")
	EMeridianDialogueConditionType Type = EMeridianDialogueConditionType::ChoiceFlagEquals;

	/** Choice.* flag, Quest.* ID, world-state key or Evidence.* ID, depending on Type. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dialogue")
	FName Key;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dialogue", meta = (EditCondition = "Type == EMeridianDialogueConditionType::ChoiceFlagEquals || Type == EMeridianDialogueConditionType::ObjectiveCompleted || Type == EMeridianDialogueConditionType::WorldStateEnumIs", EditConditionHides))
	FName FlagValue;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dialogue", meta = (EditCondition = "Type == EMeridianDialogueConditionType::QuestStateIs", EditConditionHides))
	EMeridianQuestState QuestState = EMeridianQuestState::Completed;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dialogue", meta = (EditCondition = "Type == EMeridianDialogueConditionType::WorldStateBoolIs", EditConditionHides))
	bool bBoolValue = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dialogue", meta = (EditCondition = "Type == EMeridianDialogueConditionType::WorldStateIntAtLeast", EditConditionHides))
	int32 IntValue = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dialogue", meta = (Categories = "Ability", EditCondition = "Type == EMeridianDialogueConditionType::AbilityUnlocked", EditConditionHides))
	FGameplayTag Ability;

	/** Inverts the result. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dialogue")
	bool bNegate = false;
};

UENUM(BlueprintType)
enum class EMeridianDialogueConsequenceType : uint8
{
	/** Narrative.ChoiceFlags[Key] = FlagValue. */
	SetChoiceFlag,
	/** Narrative.RelationshipStates[Key] += RelationshipDelta. */
	AdjustRelationship,
	/** Journal evidence Key is recorded. */
	RecordEvidence,
	/** World-state change (documented keys only). */
	SetWorldState
};

/** A recorded consequence of picking a choice (Test Plan #9). */
USTRUCT(BlueprintType)
struct MERIDIAN_API FMeridianDialogueConsequence
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dialogue")
	EMeridianDialogueConsequenceType Type = EMeridianDialogueConsequenceType::SetChoiceFlag;

	/** Choice.* flag, Character.* ID or Evidence.* ID, depending on Type (unused for SetWorldState). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dialogue")
	FName Key;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dialogue", meta = (EditCondition = "Type == EMeridianDialogueConsequenceType::SetChoiceFlag", EditConditionHides))
	FName FlagValue;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dialogue", meta = (EditCondition = "Type == EMeridianDialogueConsequenceType::AdjustRelationship", EditConditionHides))
	int32 RelationshipDelta = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dialogue", meta = (EditCondition = "Type == EMeridianDialogueConsequenceType::SetWorldState", EditConditionHides))
	FMeridianStateEffect StateEffect;
};

USTRUCT(BlueprintType)
struct MERIDIAN_API FMeridianDialogueChoice
{
	GENERATED_BODY()

	/** Unique within its node, e.g. AskAboutGates. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dialogue")
	FName ChoiceId;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dialogue")
	FText Text;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dialogue")
	TArray<FMeridianDialogueCondition> Conditions;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dialogue")
	TArray<FMeridianDialogueConsequence> Consequences;

	/** Node to continue with; None ends the conversation. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dialogue")
	FName NextNodeId;
};

/** One spoken/displayed line, optionally followed by choices. */
USTRUCT(BlueprintType)
struct MERIDIAN_API FMeridianDialogueNode
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dialogue")
	FName NodeId;

	/** Character.* speaker ID; None = narration/no speaker label. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dialogue")
	FName SpeakerId;

	/** Localized line text; also the subtitle. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dialogue", meta = (MultiLine = "true"))
	FText Text;

	/** Subtitle display time; 0 = derived from text length (MeridianDialogue::GetSubtitleSeconds). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dialogue", meta = (ClampMin = "0"))
	float SubtitleSeconds = 0.0f;

	/** Optional voice line. Lines are always readable without it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dialogue")
	TSoftObjectPtr<USoundBase> Voice;

	/** If non-empty, the player must pick one; at least one choice must have no conditions. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dialogue")
	TArray<FMeridianDialogueChoice> Choices;

	/** Used when there are no choices; None ends the conversation. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dialogue")
	FName NextNodeId;
};

/**
 * One conversation (ProjectBrief/DESIGN/02_Core_Gameplay_Systems.md §6). Runtime flow is MeridianDialogue::.
 */
UCLASS(BlueprintType)
class MERIDIAN_API UMeridianDialogueDefinition : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	static const FPrimaryAssetType PrimaryAssetType;

	/** Stable ID, e.g. Dialogue.W00.KeeperIntro. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dialogue")
	FName DialogueId;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dialogue", meta = (Categories = "World"))
	FGameplayTag WorldId;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dialogue")
	FName StartNodeId;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dialogue")
	TArray<FMeridianDialogueNode> Nodes;

	const FMeridianDialogueNode* FindNode(FName NodeId) const;

	/**
	 * Structure checks: valid IDs, unique node/choice IDs, every link resolves, every node reachable from
	 * the start, every choice node has an unconditional fallback choice (no softlocks), consequences valid.
	 */
	FMeridianResult Validate() const;

	virtual FPrimaryAssetId GetPrimaryAssetId() const override;

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(class FDataValidationContext& Context) const override;
#endif
};
