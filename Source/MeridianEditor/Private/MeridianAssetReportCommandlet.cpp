#include "MeridianAssetReportCommandlet.h"
#include "Dev/MeridianAssetAudit.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

DEFINE_LOG_CATEGORY_STATIC(LogMeridianAssetReport, Log, All);

UMeridianAssetReportCommandlet::UMeridianAssetReportCommandlet()
{
	IsClient = false;
	IsEditor = true;
	IsServer = false;
	LogToConsole = true;
}

int32 UMeridianAssetReportCommandlet::Main(const FString& Params)
{
	const FMeridianAssetAudit Audit = MeridianAssetAudit::Run();
	const FString ReportPath = FPaths::ProjectDir() / TEXT("Docs/Reports/ASSET_REPORT.md");
	if (!FFileHelper::SaveStringToFile(MeridianAssetAudit::ToMarkdown(Audit), *ReportPath, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))
	{
		UE_LOG(LogMeridianAssetReport, Error, TEXT("Could not write %s"), *ReportPath);
		return 1;
	}
	for (const FMeridianAssetFinding& Finding : Audit.Errors)
	{
		UE_LOG(LogMeridianAssetReport, Error, TEXT("%s: %s"), *Finding.Asset, *Finding.Problem);
	}
	UE_LOG(LogMeridianAssetReport, Display, TEXT("Asset report: %d assets, %d errors, %d notes -> %s"), Audit.AssetCount, Audit.Errors.Num(),
		Audit.Notes.Num(), *ReportPath);
	return Audit.Errors.Num() == 0 ? 0 : 1;
}
