#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Core/MeridianResult.h"
#include "Dialogue/MeridianDialogueDefinition.h"
#include "MeridianGameplayActions.generated.h"

class UMeridianQuestDefinition;
class USoundBase;

UENUM(BlueprintType)
enum class EMeridianActionType : uint8
{
	StartQuest,
	CompleteObjective,
	StartDialogue,
	/** Portal travel; a locked world shows its LockedExplanation instead. */
	Travel,
	RestoreAbilityCharges,
	SaveGame,
	ShowMessage,
	/** Records a clue in the journal immediately (Evidence.* ID); recording it twice is harmless. */
	GrantEvidence,
	/** Moves the player to TargetLocation (a ride the player chose: a submersible, a lift). */
	MovePlayer,
	/** Couples carriage TrainId to the train (unlocks the train). */
	TrainInstallCarriage,
	/** Sets passenger TrainId's state to TrainValue (e.g. Passenger.Mara = Aboard). */
	TrainSetPassenger,
	/** Unlocks ability AbilityId at the moment it is taught (the quest that teaches it also lists it as a reward). */
	UnlockAbility,
	/** Shows the finale's epilogue, composed from the active profile's world state (MeridianEpilogue). */
	ShowEpilogue,
	/** A lure: the detector tagged TargetTag turns toward (or swims to) TargetLocation for DurationSeconds. */
	DistractDetector,
	/** Puts the player in the driving seat of the vehicle tagged TargetTag (a departure lever boarding the train cab). */
	BoardVehicle,
	/** Opens the Field Book on page TargetTag: Journal, Inventory, Map, Train or Console (decision 0021). */
	OpenFieldBook
};

/** One data-driven step run by interactables and trigger volumes (graybox and final content alike). */
USTRUCT(BlueprintType)
struct MERIDIAN_API FMeridianGameplayAction
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Action")
	EMeridianActionType Type = EMeridianActionType::CompleteObjective;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Action", meta = (EditCondition = "Type == EMeridianActionType::StartQuest || Type == EMeridianActionType::CompleteObjective", EditConditionHides))
	TObjectPtr<UMeridianQuestDefinition> Quest = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Action", meta = (EditCondition = "Type == EMeridianActionType::CompleteObjective", EditConditionHides))
	FName ObjectiveId;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Action", meta = (EditCondition = "Type == EMeridianActionType::StartDialogue", EditConditionHides))
	TObjectPtr<UMeridianDialogueDefinition> Dialogue = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Action", meta = (Categories = "World", EditCondition = "Type == EMeridianActionType::Travel", EditConditionHides))
	FGameplayTag WorldId;

	/** Empty = the world's default arrival point. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Action", meta = (Categories = "Arrival", EditCondition = "Type == EMeridianActionType::Travel", EditConditionHides))
	FGameplayTag ArrivalPointId;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Action", meta = (EditCondition = "Type == EMeridianActionType::ShowMessage", EditConditionHides))
	FText Message;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Action", meta = (EditCondition = "Type == EMeridianActionType::GrantEvidence", EditConditionHides))
	FName EvidenceId;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Action", meta = (EditCondition = "Type == EMeridianActionType::MovePlayer || Type == EMeridianActionType::DistractDetector", EditConditionHides))
	FVector TargetLocation = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Action", meta = (EditCondition = "Type == EMeridianActionType::MovePlayer", EditConditionHides))
	float TargetYaw = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Action")
	FName TrainId;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Action")
	FName TrainValue;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Action", meta = (Categories = "Ability", EditCondition = "Type == EMeridianActionType::UnlockAbility", EditConditionHides))
	FGameplayTag AbilityId;

	/** The actor tag the action targets (DistractDetector: the detector). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Action", meta = (EditCondition = "Type == EMeridianActionType::DistractDetector || Type == EMeridianActionType::BoardVehicle || Type == EMeridianActionType::OpenFieldBook", EditConditionHides))
	FName TargetTag;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Action", meta = (ClampMin = "0", EditCondition = "Type == EMeridianActionType::DistractDetector", EditConditionHides))
	float DurationSeconds = 0.0f;

	/** Optional cue played when the action succeeds (DistractDetector: the lure flaring). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Action", meta = (EditCondition = "Type == EMeridianActionType::DistractDetector", EditConditionHides))
	TSoftObjectPtr<USoundBase> Sound;

	/**
	 * If a required action fails, the remaining actions are skipped and the failure is reported to the player.
	 * Optional actions (e.g. re-completing an objective on a replayed gate) only log.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Action")
	bool bRequired = true;
};

namespace MeridianActions
{
	/** Runs one action in WorldContext's game instance. */
	MERIDIAN_API FMeridianResult Execute(const FMeridianGameplayAction& Action, const UObject* WorldContext);

	/**
	 * Runs actions in order; stops at the first failing required action and returns its result.
	 * Conditions (all must pass) are checked first; if one fails, ConditionFailedMessage is shown and
	 * InteractionRejected is returned.
	 */
	MERIDIAN_API FMeridianResult ExecuteAll(const TArray<FMeridianGameplayAction>& Actions, const TArray<FMeridianDialogueCondition>& Conditions,
		const FText& ConditionFailedMessage, const UObject* WorldContext);

	MERIDIAN_API bool ConditionsPass(const TArray<FMeridianDialogueCondition>& Conditions, const UObject* WorldContext);
}
