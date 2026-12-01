#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "MeridianPlayerController.generated.h"

/**
 * Adds the default Enhanced Input mapping (UMeridianInputConfig) for the local player. With turned gravity (decision
 * 0018) the view is kept relative to the player's floor: looking works as usual on a ceiling and the camera rolls with
 * a gravity turn. With normal gravity it is the engine's own rotation update.
 */
UCLASS()
class MERIDIAN_API AMeridianPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	virtual void UpdateRotation(float DeltaTime) override;

protected:
	virtual void BeginPlay() override;

private:
	FVector LastGravity = FVector::DownVector;
};
