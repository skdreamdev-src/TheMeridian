#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Subsystems/WorldSubsystem.h"
#include "Dream/MeridianDreamTypes.h"
#include "Game/MeridianInteractableActor.h"
#include "Stealth/MeridianSecurityDetector.h"
#include "MeridianDreamActors.generated.h"

class UBoxComponent;
class USoundBase;
class UStaticMeshComponent;
struct FMeridianWorldAbilityQuery;

/** An authored rule field (07 "use authored rule volumes"): Dream Rules works only inside one. */
UCLASS()
class MERIDIAN_API AMeridianDreamField : public AActor
{
	GENERATED_BODY()

public:
	AMeridianDreamField();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Dream")
	FName FieldId;

	/** The rules the field holds and its resting state. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Dream")
	FMeridianDreamFieldState Rules;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Meridian|Dream")
	TObjectPtr<UBoxComponent> Bounds;

	bool Contains(const FVector& Location) const;
};

/**
 * A stable anchor (gravity: turning it carries the player to TwinLocation) or a time lens (time: the field shows
 * the other age). Interacting previews what turning it will do; Dream Rules [Q] while standing on it turns it.
 */
UCLASS()
class MERIDIAN_API AMeridianDreamAnchor : public AMeridianInteractableActor
{
	GENERATED_BODY()

public:
	AMeridianDreamAnchor();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Dream")
	FName FieldId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Dream")
	EMeridianDreamRule Rule = EMeridianDreamRule::Gravity;

	/** Gravity anchors: where the turn carries the player (capsule centre) and which way they face. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Dream")
	FVector TwinLocation = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Dream")
	float TwinYaw = 0.0f;

	/** How close (horizontally) the player must stand to the anchor's centre to turn it. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Dream")
	float StandRadius = 150.0f;

	/** Shown after a successful turn; empty uses a plain description of the new state. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Dream")
	FText TurnMessage;

	/** The rule's own short cue (07: "each dream rule gets a short identifiable cue"). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Dream")
	TSoftObjectPtr<USoundBase> TurnSound;

	bool IsStandingOn(const FVector& PlayerLocation) const;
};

/** Loose dream matter: a bridge, bell or vine that moves with the field's gravity or exists in one age only. */
UCLASS()
class MERIDIAN_API AMeridianDreamMatter : public AActor
{
	GENERATED_BODY()

public:
	AMeridianDreamMatter();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Meridian|Dream")
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Dream")
	FName FieldId;

	/** Used in refusals: "The fallen scaffold would appear where you stand." */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Dream")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Dream")
	FMeridianDreamMatterRule Rule;

	/** Moves, shows or hides the matter for State (collision follows visibility). */
	void ApplyState(const FMeridianDreamFieldState& State);
};

/** Puts a field back to rest and returns the player to the field's start (07: "every puzzle has a reset path"). */
UCLASS()
class MERIDIAN_API AMeridianDreamResetStone : public AMeridianInteractableActor
{
	GENERATED_BODY()

public:
	AMeridianDreamResetStone();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Dream")
	FName FieldId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Dream")
	FVector ReturnLocation = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Dream")
	float ReturnYaw = 0.0f;

	virtual FMeridianResult Interact_Implementation(AActor* Interactor) override;
};

/**
 * Restores the local rule: works only when the field is in the state the stone remembers (the puzzle's solution),
 * then stabilises the field and runs Actions. Otherwise it explains what is still unsettled.
 */
UCLASS()
class MERIDIAN_API AMeridianDreamRuleStone : public AMeridianInteractableActor
{
	GENERATED_BODY()

public:
	AMeridianDreamRuleStone();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Dream")
	FName FieldId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Dream")
	bool bRequireGravity = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Dream")
	EMeridianDreamGravity RequiredGravity = EMeridianDreamGravity::Up;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Dream")
	bool bRequireTime = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Dream")
	EMeridianDreamTime RequiredTime = EMeridianDreamTime::Past;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Dream")
	FText UnsettledMessage;

	virtual FMeridianResult Interact_Implementation(AActor* Interactor) override;
};

/**
 * Dreamwalker's guardian (07_Dreamwalker.md: "one guardian encounter. Threats should test understanding of rules"):
 * a stone sentinel that exists in one time only. Turn the field's time at a lens and it is not there (not carved
 * yet, or long fallen), so the rule, not reflexes, gets the player past it. Being seen folds the player back.
 */
UCLASS()
class MERIDIAN_API AMeridianDreamSentinel : public AMeridianSecurityDetector
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Dream")
	FName FieldId;

	/** The time the sentinel exists in; in the other time it is dormant. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Dream")
	EMeridianDreamTime ExistsIn = EMeridianDreamTime::Present;

	virtual bool IsDormant() const override;
};

/**
 * Runs the rule fields of a world: refuses Dream Rules where it cannot work (before the ability is spent), turns
 * the rule of the anchor or lens the player stands on, moves the matter and carries the player on gravity turns.
 */
UCLASS()
class MERIDIAN_API UMeridianDreamSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override
	{
		return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
	}
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

	bool HasFields() const { return Fields.Num() > 0; }
	const FMeridianDreamFieldState* GetField(FName FieldId) const { return Fields.Find(FieldId); }

	/** The field containing Location, if any (for the HUD and refusals). */
	FName FieldAt(const FVector& Location) const;

	/**
	 * Whether Dream Rules would work for User right now (OutRefusal says why not); with bApply it also turns the
	 * rule, moves the matter, carries the player on a gravity turn and plays the rule's cue.
	 */
	FMeridianResult TryTurn(AActor* User, bool bApply, FText& OutRefusal);

	void ResetField(FName FieldId);
	void StabilizeField(FName FieldId);

private:
	void HandleAbilityCheck(FMeridianWorldAbilityQuery& Query);
	void HandleWorldAbility(FGameplayTag AbilityId, AActor* User, AActor* Target);
	AMeridianDreamAnchor* AnchorAt(const FVector& Location) const;
	void ApplyMatter(FName FieldId);

	TMap<FName, FMeridianDreamFieldState> Fields;
	TArray<TWeakObjectPtr<AMeridianDreamField>> FieldActors;
	TArray<TWeakObjectPtr<AMeridianDreamAnchor>> Anchors;
	TArray<TWeakObjectPtr<AMeridianDreamMatter>> Matter;
	FDelegateHandle CheckHandle;
	FDelegateHandle AbilityHandle;
};
