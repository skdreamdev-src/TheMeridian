#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Game/MeridianInteractableActor.h"
#include "Train/MeridianTrainTypes.h"
#include "MeridianTrainActors.generated.h"

class USoundBase;

namespace MeridianTrainCommand
{
	/** Switches the saved power plan to the next preset and says what it is now. */
	MERIDIAN_API EMeridianPowerPreset CyclePreset(const UObject* WorldContext);

	/** Sets the saved power plan to Preset and says what it is now (the Field Book's train panel). */
	MERIDIAN_API void SetPreset(const UObject* WorldContext, EMeridianPowerPreset Preset);

	/** The current plan of the active profile's train. */
	MERIDIAN_API FMeridianPowerPlan CurrentPlan(const UObject* WorldContext, EMeridianPowerPreset* OutPreset = nullptr);
}

/** The engine carriage's power panel: interacting cycles the power plan (as Train Command [Q] does anywhere aboard). */
UCLASS()
class MERIDIAN_API AMeridianPowerPanel : public AMeridianInteractableActor
{
	GENERATED_BODY()

public:
	AMeridianPowerPanel();
	virtual FMeridianResult Interact_Implementation(AActor* Interactor) override;
};

/**
 * A lever, bench or coupling that only works when the power plan covers its needs (a departure, a repair, an
 * upgrade). Refusals name the purpose, the shortfall and the fix; success runs Actions and plays SuccessSound.
 */
UCLASS()
class MERIDIAN_API AMeridianPowerGate : public AMeridianInteractableActor
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Train")
	FMeridianPowerNeeds Needs;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian|Train")
	TSoftObjectPtr<USoundBase> SuccessSound;

	virtual FMeridianResult Interact_Implementation(AActor* Interactor) override;
};

/** Train Command: the ability cycles the power plan wherever the player is aboard or near the train. */
UCLASS()
class MERIDIAN_API UMeridianTrainSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override
	{
		return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
	}
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

private:
	void HandleWorldAbility(FGameplayTag AbilityId, AActor* User, AActor* Target);
	FDelegateHandle AbilityHandle;
};
