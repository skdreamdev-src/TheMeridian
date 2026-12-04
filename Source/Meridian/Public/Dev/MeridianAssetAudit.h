#pragma once

#include "CoreMinimal.h"

#if WITH_EDITOR

/**
 * Automated asset validation and reporting (ProjectBrief/EXECUTION/TASK_BACKLOG.md P2; decision 0023). Scans every
 * asset under /Game and checks it against the brief's rules:
 *  - names: the class prefix of 01_UE_Project_Structure.md (L_, SM_, SK_, M_, MI_, T_ + purpose suffix, BP_, BPC_,
 *    DA_, NS_, NE_, SC_, SW_, MS_);
 *  - textures: the purpose suffix matches the settings (_N is a normal map, _BC is sRGB colour, _R/_M/_AO are linear);
 *  - references: every /Game package an asset depends on exists;
 *  - licences: every sound has its row in Docs/AUDIO_REGISTER.csv; every mesh and texture is imported from
 *    SourceArt/MeshManifest.json under an ID with a row in Docs/ASSET_REGISTER.csv; every material sits with a
 *    registered mesh.
 * The report lists every asset with its figures (triangles, size, texture settings, sound length).
 */
struct FMeridianAssetFinding
{
	FString Asset;
	FString Problem;
};

struct FMeridianAssetRow
{
	FString Kind;
	FString Asset;
	FString Details;
};

struct MERIDIAN_API FMeridianAssetAudit
{
	int32 AssetCount = 0;
	TMap<FString, int32> CountByKind;
	TArray<FMeridianAssetFinding> Errors;
	/** Not wrong, but worth a look (an asset nothing refers to). */
	TArray<FMeridianAssetFinding> Notes;
	TArray<FMeridianAssetRow> Rows;
};

namespace MeridianAssetAudit
{
	/** The name prefix for an asset class (its path, e.g. "/Script/Engine.StaticMesh"); empty when the brief has no rule. */
	MERIDIAN_API FString ExpectedPrefix(const FString& ClassPath, bool bIsDataAsset);

	/** The problem with a texture's name or settings, or empty: the suffix must be one of _BC, _N, _R, _M, _AO and agree with sRGB and compression. */
	MERIDIAN_API FString TextureProblem(const FString& Name, bool bSRGB, bool bNormalMapCompression);

	/** The fields of one CSV line (double quotes may hold commas; "" is a quote). */
	MERIDIAN_API TArray<FString> ParseCsvLine(const FString& Line);

	/** Scans /Game (loading each asset for its figures) and checks every rule above. */
	MERIDIAN_API FMeridianAssetAudit Run();

	/** The report as Markdown (Docs/Reports/ASSET_REPORT.md). */
	MERIDIAN_API FString ToMarkdown(const FMeridianAssetAudit& Audit);
}

#endif // WITH_EDITOR
