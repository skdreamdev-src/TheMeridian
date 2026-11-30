#pragma once

#include "CoreMinimal.h"
#include "Commandlets/Commandlet.h"
#include "MeridianBuildContentCommandlet.generated.h"

/**
 * Writes the vertical-slice data assets from Dev/MeridianSliceSpec (the same code the tests use).
 * The spec owns the fields it sets; re-running updates existing assets in place.
 *
 *   UnrealEditor-Cmd.exe Meridian.uproject -run=MeridianBuildContent -unattended -nullrhi
 *
 * Refuses to save anything if the generated content has validation errors (Docs/CONTENT_VALIDATION.md).
 * Audio-state assets are only written once every sound they reference exists.
 */
UCLASS()
class UMeridianBuildContentCommandlet : public UCommandlet
{
	GENERATED_BODY()

public:
	UMeridianBuildContentCommandlet();

	virtual int32 Main(const FString& Params) override;
};
