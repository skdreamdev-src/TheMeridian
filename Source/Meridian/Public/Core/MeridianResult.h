#pragma once

#include "CoreMinimal.h"
#include "MeridianResult.generated.h"

/**
 * Explicit reason codes. Every Meridian system returns success/failure plus one of these
 * (ProjectBrief/TECHNICAL/02_System_Contracts.md, "Error handling"). Never fail silently.
 * Append new values at the end; never reorder (values appear in logs and test expectations).
 */
UENUM(BlueprintType)
enum class EMeridianReason : uint8
{
	None = 0,
	InvalidArgument,
	NotFound,

	// Travel
	UnknownWorld,
	WorldLocked,
	TravelAlreadyInProgress,
	AlreadyInWorld,
	MissingMapReference,
	TravelLoadFailed,
	NoTravelInProgress,

	// World state
	UnregisteredStateKey,
	StateTypeMismatch,
	StateValueOutOfRange,

	// Save
	NoActiveProfile,
	InvalidProfileId,
	SaveBlockedDuringTravel,
	SaveSerializeFailed,
	SaveWriteFailed,
	SaveNotFound,
	SaveCorrupt,
	SaveUnsupportedVersion,
	SaveValidationFailed,

	// Quest
	QuestPrerequisitesNotMet,
	QuestNotActive,
	QuestAlreadyStarted,
	QuestAlreadyFinished,
	ObjectiveNotInCurrentStage,
	ObjectiveAlreadyComplete,

	// Inventory
	InvalidQuantity,
	InsufficientQuantity,
	StackLimitReached,

	// Interaction
	NoInteractionTarget,
	InteractionRejected,

	// Content validation (cross-asset references)
	ContentInvalid,

	// Abilities
	AbilityUnknown,
	AbilityLocked,
	AbilityNotUsableInWorld,
	AbilityOnCooldown,
	AbilityNoCharges,
	AbilityAlreadyActive,
	AbilityNotActive,
	AbilityTargetRequired,
	AbilityInvalidTarget,

	// Dialogue
	DialogueNotRunning,
	DialogueNodeNotFound,
	DialogueAwaitingChoice,
	DialogueChoiceUnavailable,

	// Audio
	AudioStateUnknown,

	// Front end
	ConfirmationRequired,
	MapUnavailable,

	// Signal Hijack
	HijackNodeUnpowered,
	HijackNodeIsolated,
	HijackAlreadyActive,

	// Train Command
	TrainPowerShort,
	TrainCarriageUnknown,
	TrainCarriageInstalled,

	// Dream Rules
	/** A world system refused the ability here (it explains why; nothing was spent). */
	AbilityRefusedHere,
	DreamFieldAtRest,
	DreamRuleNotHeld,
	DreamChangeUnsafe,
};

/** Result of any Meridian system call: success flag, reason code and developer-facing detail. */
USTRUCT(BlueprintType)
struct MERIDIAN_API FMeridianResult
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Meridian")
	bool bSuccess = true;

	UPROPERTY(BlueprintReadOnly, Category = "Meridian")
	EMeridianReason Reason = EMeridianReason::None;

	/** Developer-facing detail for logs. UI must map Reason to localized text instead of showing this. */
	UPROPERTY(BlueprintReadOnly, Category = "Meridian")
	FString Detail;

	static FMeridianResult Ok() { return FMeridianResult(); }
	static FMeridianResult Fail(EMeridianReason InReason, const FString& InDetail = FString());

	bool IsOk() const { return bSuccess; }
	FString ToString() const;
};
