#pragma once

#include "CoreMinimal.h"
#include "Commandlets/Commandlet.h"
#include "MeridianAssetReportCommandlet.generated.h"

/**
 * Asset validation and reporting (decision 0023): runs MeridianAssetAudit over /Game and writes
 * Docs/Reports/ASSET_REPORT.md. Exits 1 when any asset breaks a rule (names, texture settings, references,
 * licence rows, collision), so a build script can stop on it.
 *
 *   UnrealEditor-Cmd.exe Meridian.uproject -run=MeridianAssetReport -unattended -nullrhi
 */
UCLASS()
class UMeridianAssetReportCommandlet : public UCommandlet
{
	GENERATED_BODY()

public:
	UMeridianAssetReportCommandlet();

	virtual int32 Main(const FString& Params) override;
};
