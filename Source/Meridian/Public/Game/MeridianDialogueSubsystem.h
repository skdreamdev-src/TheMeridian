#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Core/MeridianResult.h"
#include "Dialogue/MeridianDialogueTypes.h"
#include "MeridianDialogueSubsystem.generated.h"

class UMeridianDialogueDefinition;
struct FMeridianDialogueNode;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FMeridianDialogueLineEvent, FName, DialogueId, FName, NodeId);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FMeridianDialogueEndedEvent, FName, DialogueId);

/** Runs the one active conversation against the active profile (MeridianDialogue:: rules). */
UCLASS()
class MERIDIAN_API UMeridianDialogueSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Meridian|Dialogue")
	FMeridianResult StartDialogue(UMeridianDialogueDefinition* Dialogue);

	/** Continues past a line without choices. */
	UFUNCTION(BlueprintCallable, Category = "Meridian|Dialogue")
	FMeridianResult Advance();

	UFUNCTION(BlueprintCallable, Category = "Meridian|Dialogue")
	FMeridianResult Choose(FName ChoiceId);

	/** Picks the Nth currently available choice (0-based), as shown on screen. */
	UFUNCTION(BlueprintCallable, Category = "Meridian|Dialogue")
	FMeridianResult ChooseIndex(int32 Index);

	UFUNCTION(BlueprintPure, Category = "Meridian|Dialogue")
	bool IsRunning() const { return Session.bRunning && Current != nullptr; }

	UFUNCTION(BlueprintPure, Category = "Meridian|Dialogue")
	TArray<FName> GetAvailableChoices() const;

	/** Subtitle for the current line after the player's accessibility settings. */
	UFUNCTION(BlueprintPure, Category = "Meridian|Dialogue")
	FMeridianSubtitle GetCurrentSubtitle() const;

	const FMeridianDialogueNode* GetCurrentNode() const;
	const UMeridianDialogueDefinition* GetCurrentDialogue() const { return Current; }

	UPROPERTY(BlueprintAssignable, Category = "Meridian|Dialogue")
	FMeridianDialogueLineEvent OnLineShown;

	UPROPERTY(BlueprintAssignable, Category = "Meridian|Dialogue")
	FMeridianDialogueEndedEvent OnDialogueEnded;

private:
	FMeridianResult AfterStep(const FMeridianResult& Result);

	UPROPERTY(Transient)
	TObjectPtr<UMeridianDialogueDefinition> Current;

	FMeridianDialogueSession Session;
};
