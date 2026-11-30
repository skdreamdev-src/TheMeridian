#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "MeridianPlayerController.generated.h"

/** Adds the default Enhanced Input mapping (UMeridianInputConfig) for the local player. */
UCLASS()
class MERIDIAN_API AMeridianPlayerController : public APlayerController
{
	GENERATED_BODY()

protected:
	virtual void BeginPlay() override;
};
