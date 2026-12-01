#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "GameplayTagContainer.h"
#include "Core/MeridianResult.h"
#include "MeridianCharacter.generated.h"

class UCameraComponent;
class USpringArmComponent;
class UMeridianAbilityComponent;
class UMeridianInteractionComponent;
class UMeridianInventoryComponent;
class UMeridianAbilityDefinition;
struct FInputActionValue;

/**
 * The Wayfinder: one locomotion framework for every world (02_Core_Gameplay_Systems.md §1), with the
 * shared interaction, inventory and ability components.
 */
UCLASS()
class MERIDIAN_API AMeridianCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	AMeridianCharacter();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Meridian") TObjectPtr<USpringArmComponent> CameraBoom;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Meridian") TObjectPtr<UCameraComponent> FollowCamera;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Meridian") TObjectPtr<UMeridianInteractionComponent> Interaction;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Meridian") TObjectPtr<UMeridianAbilityComponent> Abilities;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Meridian") TObjectPtr<UMeridianInventoryComponent> Inventory;

	/** Interact button: advances dialogue if one is open, otherwise interacts with the focused target. */
	UFUNCTION(BlueprintCallable, Category = "Meridian")
	FMeridianResult InteractOrAdvance();

	/**
	 * Ability button: the unlocked ability authored for the current world, aimed at the focused target.
	 * Pressing it while that ability is active ends the activation early.
	 */
	UFUNCTION(BlueprintCallable, Category = "Meridian")
	FMeridianResult UseWorldAbility();

	/** The ability UseWorldAbility would use right now (null if none). */
	const UMeridianAbilityDefinition* GetCurrentWorldAbility() const;

	/** Applies camera-related accessibility settings from the active profile. */
	void ApplyAccessibilitySettings();

	virtual void FellOutOfWorld(const UDamageType& DamageType) override;

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

private:
	void HandleMove(const FInputActionValue& Value);
	void HandleLook(const FInputActionValue& Value);
	void HandleInteract();
	void HandleAbility();
	void HandleQuickSave();
	void HandlePause();
	void HandleChoice(int32 Index);

	UFUNCTION()
	void HandleAbilityFailed(FGameplayTag AbilityId, const FMeridianResult& Result);

	/** Last location where the character stood on walkable ground (fall recovery). */
	FVector LastSafeLocation = FVector::ZeroVector;
	float SafeLocationTimer = 0.0f;
};
