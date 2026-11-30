#pragma once

#include "CoreMinimal.h"
#include "Engine/TriggerBox.h"
#include "Game/MeridianGameplayActions.h"
#include "MeridianObjectiveVolume.generated.h"

/** Runs Actions when the player's pawn enters (e.g. "reach the outer terrace", checkpoints, autosaves). */
UCLASS()
class MERIDIAN_API AMeridianObjectiveVolume : public ATriggerBox
{
	GENERATED_BODY()

public:
	AMeridianObjectiveVolume();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian")
	TArray<FMeridianDialogueCondition> Conditions;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian")
	TArray<FMeridianGameplayAction> Actions;

	/** Stops reacting after the first successful run. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meridian")
	bool bOnce = true;

	/** Runs the actions as if the player had entered (also used by the autoplay smoke test). */
	FMeridianResult Trigger();

protected:
	virtual void BeginPlay() override;
	virtual void NotifyActorBeginOverlap(AActor* OtherActor) override;

private:
	bool bDone = false;
};
