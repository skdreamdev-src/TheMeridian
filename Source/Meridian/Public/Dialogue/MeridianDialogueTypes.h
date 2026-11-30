#pragma once

#include "CoreMinimal.h"
#include "Core/MeridianResult.h"
#include "Save/MeridianSaveTypes.h"
#include "MeridianDialogueTypes.generated.h"

class UMeridianDialogueDefinition;
class FMeridianWorldStateRegistry;
struct FMeridianDialogueNode;
struct FMeridianDialogueCondition;

/** Where a running conversation is. Not saved: conversations restart from their start node after a load. */
USTRUCT(BlueprintType)
struct MERIDIAN_API FMeridianDialogueSession
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Dialogue")
	FName DialogueId;

	UPROPERTY(BlueprintReadOnly, Category = "Dialogue")
	FName CurrentNodeId;

	UPROPERTY(BlueprintReadOnly, Category = "Dialogue")
	bool bRunning = false;
};

/** What the subtitle widget should show for a line, after applying the player's accessibility settings. */
USTRUCT(BlueprintType)
struct MERIDIAN_API FMeridianSubtitle
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Dialogue")
	bool bVisible = true;

	UPROPERTY(BlueprintReadOnly, Category = "Dialogue")
	FName SpeakerId;

	/** False when speaker labels are off or the line is narration. */
	UPROPERTY(BlueprintReadOnly, Category = "Dialogue")
	bool bShowSpeakerLabel = false;

	UPROPERTY(BlueprintReadOnly, Category = "Dialogue")
	FText Text;

	UPROPERTY(BlueprintReadOnly, Category = "Dialogue")
	float DisplaySeconds = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Dialogue")
	EMeridianSubtitleSize Size = EMeridianSubtitleSize::Medium;

	UPROPERTY(BlueprintReadOnly, Category = "Dialogue")
	float BackgroundOpacity = 0.6f;
};

/**
 * Conversation flow. Rules:
 *  - Choices are never timed: the runner waits for Choose() (02_Core_Gameplay_Systems.md §6).
 *  - A choice is offered only if all its conditions pass; validation guarantees an unconditional fallback.
 *  - Choosing applies all consequences to the profile atomically, then moves to the choice's next node.
 *  - Choice text is always shown; the subtitle setting only affects spoken-line subtitles.
 */
namespace MeridianDialogue
{
	MERIDIAN_API FMeridianResult Start(FMeridianDialogueSession& Session, const UMeridianDialogueDefinition& Dialogue);

	MERIDIAN_API const FMeridianDialogueNode* GetCurrentNode(const FMeridianDialogueSession& Session, const UMeridianDialogueDefinition& Dialogue);

	MERIDIAN_API bool EvaluateCondition(const FMeridianDialogueCondition& Condition, const FMeridianSaveData& Profile,
		const FMeridianWorldStateRegistry& Registry);

	/** IDs of the current node's choices whose conditions pass, in authored order. */
	MERIDIAN_API TArray<FName> GetAvailableChoices(const FMeridianDialogueSession& Session, const UMeridianDialogueDefinition& Dialogue,
		const FMeridianSaveData& Profile, const FMeridianWorldStateRegistry& Registry);

	/** Continues past a line without choices. Fails with DialogueAwaitingChoice if the line has choices. */
	MERIDIAN_API FMeridianResult Advance(FMeridianDialogueSession& Session, const UMeridianDialogueDefinition& Dialogue);

	MERIDIAN_API FMeridianResult Choose(FMeridianDialogueSession& Session, const UMeridianDialogueDefinition& Dialogue, FName ChoiceId,
		FMeridianSaveData& Profile, const FMeridianWorldStateRegistry& Registry);

	/** Authored time, or 1 s + 0.35 s per word clamped to 2-12 s. */
	MERIDIAN_API float GetSubtitleSeconds(const FMeridianDialogueNode& Node);

	MERIDIAN_API FMeridianSubtitle MakeSubtitle(const FMeridianDialogueNode& Node, const FMeridianAccessibilitySettings& Settings);
}
