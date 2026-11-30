#include "MeridianBuildContentCommandlet.h"
#include "MeridianSliceMaps.h"
#include "Misc/Parse.h"
#include "Core/MeridianContentCatalog.h"
#include "Dev/MeridianSliceSpec.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Misc/PackageName.h"
#include "UObject/Package.h"
#include "UObject/SavePackage.h"
#include "UObject/UObjectGlobals.h"

DEFINE_LOG_CATEGORY_STATIC(LogMeridianContentBuild, Log, All);

UMeridianBuildContentCommandlet::UMeridianBuildContentCommandlet()
{
	IsClient = false;
	IsEditor = true;
	IsServer = false;
	LogToConsole = true;
}

namespace
{
	/** Finds the existing asset (loading its package) or creates a new public standalone object in its own package. */
	UObject* FindOrCreateDefinition(UClass* Class, const FString& AssetPath, TSet<UObject*>& OutCreated)
	{
		const FString AssetName = FPackageName::GetShortName(AssetPath);
		UPackage* Package = nullptr;
		if (FPackageName::DoesPackageExist(AssetPath))
		{
			Package = LoadPackage(nullptr, *AssetPath, LOAD_None);
		}
		if (!Package)
		{
			Package = CreatePackage(*AssetPath);
		}
		Package->FullyLoad();

		if (UObject* Existing = StaticFindObject(Class, Package, *AssetName))
		{
			return Existing;
		}
		UObject* Created = NewObject<UObject>(Package, Class, *AssetName, RF_Public | RF_Standalone | RF_Transactional);
		OutCreated.Add(Created);
		return Created;
	}

	bool SaveDefinition(UObject* Asset)
	{
		UPackage* Package = Asset->GetPackage();
		Package->MarkPackageDirty();
		const FString Filename = FPackageName::LongPackageNameToFilename(Package->GetName(), FPackageName::GetAssetPackageExtension());
		FSavePackageArgs Args;
		Args.TopLevelFlags = RF_Public | RF_Standalone;
		Args.SaveFlags = SAVE_NoError;
		const bool bSaved = UPackage::SavePackage(Package, Asset, *Filename, Args);
		UE_LOG(LogMeridianContentBuild, Display, TEXT("%s %s"), bSaved ? TEXT("Saved") : TEXT("FAILED to save"), *Filename);
		return bSaved;
	}

	bool AllSoundsExist(const UMeridianAudioStateDefinition& State)
	{
		for (const FMeridianAudioLayerDef& Layer : State.Layers)
		{
			if (!FPackageName::DoesPackageExist(Layer.Sound.ToSoftObjectPath().GetLongPackageName()))
			{
				return false;
			}
		}
		return true;
	}
}

int32 UMeridianBuildContentCommandlet::Main(const FString& Params)
{
	// Decide on audio first: build the audio states transiently and check their sounds.
	const UMeridianAudioStateDefinition* ProbeHub = MeridianSlice::MakeHubAudio();
	const UMeridianAudioStateDefinition* ProbeEchoes = MeridianSlice::MakeEchoesAudio();
	const bool bIncludeAudio = AllSoundsExist(*ProbeHub) && AllSoundsExist(*ProbeEchoes);
	if (!bIncludeAudio)
	{
		UE_LOG(LogMeridianContentBuild, Display, TEXT("Audio states skipped: their sounds under /Game/Core/Audio/Slice do not all exist yet."));
	}

	TSet<UObject*> Created;
	const FMeridianDefFactory Factory = [&Created](UClass* Class, const FString& AssetPath)
	{
		return FindOrCreateDefinition(Class, AssetPath, Created);
	};
	const FMeridianSliceContent Slice = MeridianSlice::BuildSlice(&Factory, bIncludeAudio);

	const FMeridianContentReport Report = MeridianContent::ValidateCatalog(Slice.MakeCatalog());
	for (const FString& Warning : Report.Warnings)
	{
		UE_LOG(LogMeridianContentBuild, Display, TEXT("content warning: %s"), *Warning);
	}
	if (Report.HasErrors())
	{
		for (const FString& Error : Report.Errors)
		{
			UE_LOG(LogMeridianContentBuild, Error, TEXT("content error: %s"), *Error);
		}
		UE_LOG(LogMeridianContentBuild, Error, TEXT("Nothing saved: fix the content errors above."));
		return 1;
	}

	int32 Failures = 0;
	for (UObject* Asset : Slice.AllObjects())
	{
		if (Created.Contains(Asset))
		{
			FAssetRegistryModule::AssetCreated(Asset);
		}
		Failures += SaveDefinition(Asset) ? 0 : 1;
	}

	UE_LOG(LogMeridianContentBuild, Display, TEXT("MeridianBuildContent: %d asset(s) written (%d new), %d failure(s), %d warning(s)."),
		Slice.AllObjects().Num(), Created.Num(), Failures, Report.Warnings.Num());

	if (Failures == 0 && !FParse::Param(*Params, TEXT("NoMaps")))
	{
		Failures += MeridianSliceMaps::Build(Slice) ? 0 : 1;
	}
	return Failures == 0 ? 0 : 1;
}
