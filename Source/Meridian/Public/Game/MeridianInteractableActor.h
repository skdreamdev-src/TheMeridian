#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameplayTagAssetInterface.h"
#include "GameplayTagContainer.h"
#include "Interaction/MeridianInteractable.h"
#include "Game/MeridianGameplayActions.h"
#include "MeridianInteractableActor.generated.h"

class UStaticMeshComponent;

/**
 * Data-driven interactable used for graybox and final content: inspectables, NPCs, switches, pickups,
 * memory anchors and portal gates are all this actor with different Actions.
 */
UCLASS()
class MERIDIAN_API AMeridianInteractableActor : public AActor, public IMeridianInteractable, public IGameplayTagAssetInterface
{
	GENERATED_BODY()

public:
	AMeridianInteractableActor();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Meridian")
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Interaction")
	FMeridianInteractionPrompt Prompt;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Interaction")
	int32 Priority = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Interaction")
	bool bEnabled = true;

	/** Disables itself after the first successful interaction (pickups). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Interaction")
	bool bSingleUse = false;

	/** All must pass before Actions run; otherwise ConditionFailedMessage is shown. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Interaction")
	TArray<FMeridianDialogueCondition> Conditions;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Interaction")
	FText ConditionFailedMessage;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Interaction")
	TArray<FMeridianGameplayAction> Actions;

	/** Tags this actor carries, e.g. AbilityTarget.MemoryAnchor. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Ability")
	FGameplayTagContainer OwnedTags;

	/** Ability whose successful use on this actor runs AbilityActions (e.g. Memory Vision at an anchor). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Ability", meta = (Categories = "Ability"))
	FGameplayTag RespondsToAbility;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Ability")
	TArray<FMeridianGameplayAction> AbilityActions;

	/**
	 * Asked before the ability is activated on this actor: a refusal (with a player-facing reason) leaves the
	 * ability unspent. Default: accept.
	 */
	virtual FMeridianResult CanRespondToAbility(FGameplayTag AbilityId, FText& OutRefusal) const { return FMeridianResult::Ok(); }

	/** Called by the player after a successful ability activation targeting this actor. */
	virtual FMeridianResult HandleAbility(FGameplayTag AbilityId);

	// IGameplayTagAssetInterface
	virtual void GetOwnedGameplayTags(FGameplayTagContainer& TagContainer) const override { TagContainer.AppendTags(OwnedTags); }

	// IMeridianInteractable
	virtual bool CanInteract_Implementation(AActor* Interactor) const override;
	virtual FMeridianInteractionPrompt GetInteractionPrompt_Implementation(AActor* Interactor) const override { return Prompt; }
	virtual int32 GetInteractionPriority_Implementation() const override { return Priority; }
	virtual FMeridianResult Interact_Implementation(AActor* Interactor) override;

private:
	bool bUsed = false;
};
