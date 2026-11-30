#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "Save/MeridianSaveTypes.h"
#include "MeridianSaveGame.generated.h"

/** USaveGame wrapper used only for serialization. Use MeridianSave::Encode/Decode, never raw slot calls. */
UCLASS()
class MERIDIAN_API UMeridianSaveGame : public USaveGame
{
	GENERATED_BODY()

public:
	UPROPERTY()
	FMeridianSaveData Data;
};
