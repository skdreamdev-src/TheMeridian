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
class AMeridianVehicle;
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

	// --- Vehicles (02_Core_Gameplay_Systems.md §1 "vehicle-controlled") ---

	/** Called by AMeridianVehicle::Board: hides the character inside the vehicle and routes the controls to it. */
	void EnterVehicle(AMeridianVehicle* InVehicle);
	/** Called by AMeridianVehicle::Disembark: the character steps out at Location facing Yaw. */
	void LeaveVehicle(const FVector& Location, float Yaw);
	AMeridianVehicle* GetVehicle() const { return Vehicle.Get(); }
	bool IsInVehicle() const { return Vehicle.IsValid(); }

	// --- Swimming (02_Core_Gameplay_Systems.md §1 "swimming"; 05_Project_Deep_Blue.md "buoyancy") ---

	/**
	 * In open water the diver walks the seabed in weighted boots until they kick off (Jump); then they swim freely in
	 * three dimensions: Jump rises, Descend sinks, sinking onto the seabed puts the boots down again, and at the
	 * surface they float with their head out (breathing) and can climb out onto a ledge within reach.
	 */
	bool TryStartSwimming();
	void StopSwimming();
	bool IsSwimming() const { return bSwimming; }

	/** Rise (+1), sink (-1) or hold depth (0): Jump and Descend while swimming or driving. The autoplay drives this too. */
	void SetVerticalInput(float Value);
	float GetVerticalInput() const { return VerticalInput; }

	/** Swimming speed (cm/s), slower than walking: water is thick. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Swim")
	float SwimSpeed = 300.0f;

	/** The swimmer floats this far below the surface (cm): head and shoulders out. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Swim")
	float SwimSurfaceOffset = 60.0f;

	// --- Real gravity (decision 0018 G2-G3: the Turning Room) ---

	/**
	 * Turns the character's own gravity to NewDown (UE custom gravity) at once, so the fall goes straight to the new
	 * floor. The view follows in the player controller: it rolls over MeridianGravity::TurnSeconds, or cuts with the
	 * "gravity turns cut instantly" option.
	 */
	void TurnGravity(const FVector& NewDown);
	/** Back to normal gravity at once (resets, recoveries, leaving the room, travel); the view cuts, it does not roll. */
	void ResetGravity();
	/** Gravity is away from straight down. */
	bool HasTurnedGravity() const { return !GravityTarget.Equals(FVector::DownVector, 0.01f); }
	FVector GetGravityTarget() const { return GravityTarget; }
	/** True once after a reset: the view should cut to the new floor rather than roll (read by the player controller). */
	bool ConsumeViewCut() { const bool bCut = bViewCut; bViewCut = false; return bCut; }

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

private:
	void HandleMove(const FInputActionValue& Value);
	void HandleMoveReleased(const FInputActionValue& Value);
	void HandleJumpPressed();
	void HandleJumpReleased();
	void HandleDescendPressed();
	void HandleDescendReleased();
	void HandleLook(const FInputActionValue& Value);
	void HandleInteract();
	void HandleAbility();
	void HandleQuickSave();
	void HandlePause();
	void HandleFieldBook();
	void HandleChoice(int32 Index);

	UFUNCTION()
	void HandleAbilityFailed(FGameplayTag AbilityId, const FMeridianResult& Result);

	void TickSwimming();
	bool TryClimbOut(float SurfaceZ);

	/** Last location where the character stood on walkable ground (fall recovery). */
	FVector LastSafeLocation = FVector::ZeroVector;
	float SafeLocationTimer = 0.0f;

	TWeakObjectPtr<AMeridianVehicle> Vehicle;
	FVector GravityTarget = FVector::DownVector;
	bool bViewCut = false;
	bool bSwimming = false;
	bool bToldHowToSwim = false;
	float DiscoveryClock = 0.0f;
	float VerticalInput = 0.0f;
};
