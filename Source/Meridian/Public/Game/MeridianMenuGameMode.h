#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "MeridianMenuGameMode.generated.h"

/**
 * Game mode of the main-menu map (/Game/UI/L_MainMenu): no player character, the main menu on screen and
 * The Meridian's audio state playing, so starting a new game continues the music into the hub without a seam.
 */
UCLASS()
class MERIDIAN_API AMeridianMenuGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AMeridianMenuGameMode();

protected:
	virtual void BeginPlay() override;
};
