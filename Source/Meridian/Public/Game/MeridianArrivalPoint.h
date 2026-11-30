#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerStart.h"
#include "GameplayTagContainer.h"
#include "MeridianArrivalPoint.generated.h"

/** Named arrival point (Arrival.* tag). The game mode spawns the player at the one travel or the save asks for. */
UCLASS()
class MERIDIAN_API AMeridianArrivalPoint : public APlayerStart
{
	GENERATED_BODY()

public:
	AMeridianArrivalPoint(const FObjectInitializer& ObjectInitializer);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Meridian", meta = (Categories = "Arrival"))
	FGameplayTag ArrivalId;
};
