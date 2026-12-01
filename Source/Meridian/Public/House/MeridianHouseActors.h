#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Game/MeridianInteractableActor.h"
#include "Quest/MeridianQuestTypes.h"
#include "MeridianHouseActors.generated.h"

class UStaticMeshComponent;
class USoundBase;

/**
 * A connection the floor plan never showed (03_The_House_That_Remembers.md, Spatial Echo). It looks like wall
 * until a Spatial Echo pulse within RevealRadius reveals it; then the player may choose to open it (the system
 * never moves the player without consent). StartRevealed/StartOpen conditions restore its state after a load,
 * so progress never depends on repeating a pulse.
 */
UCLASS()
class MERIDIAN_API AMeridianHiddenPassage : public AMeridianInteractableActor
{
	GENERATED_BODY()

public:
	AMeridianHiddenPassage();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|House", meta = (Categories = "Ability"))
	FGameplayTag RevealAbility;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|House")
	float RevealRadius = 900.0f;

	/**
	 * The pulse reveals the passage only when these pass (e.g. the clues that point at it are found); otherwise it
	 * shows RevealHint. This keeps the reveal objective reachable: it can never be used up too early.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|House")
	TArray<FMeridianDialogueCondition> RevealConditions;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|House")
	FText RevealHint;

	/** Run once when the passage is revealed (e.g. complete an objective, show what changed). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|House")
	TArray<FMeridianGameplayAction> RevealActions;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|House")
	TArray<FMeridianDialogueCondition> StartRevealedConditions;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|House")
	TArray<FMeridianDialogueCondition> StartOpenConditions;

	bool IsRevealed() const { return bRevealed; }
	bool IsOpen() const { return bOpen; }

	virtual bool CanInteract_Implementation(AActor* Interactor) const override;
	virtual FMeridianResult Interact_Implementation(AActor* Interactor) override;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
	void HandleWorldAbility(FGameplayTag AbilityId, AActor* User, AActor* Target);
	void Reveal(bool bRunActions);
	void Open();

	bool bRevealed = false;
	bool bOpen = false;
	FDelegateHandle AbilityHandle;
};

/**
 * Geometry that exists only in one room state: a wall, a stair or a door frame that appears or disappears at
 * an authored milestone (quest progress, world state), never at random. Re-evaluated whenever quests change;
 * a change during play plays ChangeSound, the subtle cue every room-state change gets.
 */
UCLASS()
class MERIDIAN_API AMeridianRoomStateActor : public AActor
{
	GENERATED_BODY()

public:
	AMeridianRoomStateActor();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Meridian")
	TObjectPtr<UStaticMeshComponent> Mesh;

	/** When all pass, the room is in its changed state. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|House")
	TArray<FMeridianDialogueCondition> ChangedWhen;

	/** True: the geometry is present before the change and gone after it. False: it appears with the change. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|House")
	bool bRemovedByChange = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|House")
	TSoftObjectPtr<USoundBase> ChangeSound;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|House")
	FText ChangeMessage;

	bool IsChanged() const { return bChanged; }

	/** Re-checks the conditions (called on quest events). */
	void Refresh(bool bAnnounce);

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
	UFUNCTION()
	void HandleQuestChanged(FName QuestId, EMeridianQuestState NewState);

	UFUNCTION()
	void HandleObjectiveCompleted(FName QuestId, FName ObjectiveId);

	UFUNCTION()
	void HandleDialogueEnded(FName DialogueId);

	void ApplyPresence();

	bool bChanged = false;
};
