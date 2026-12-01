#include "MeridianBuildContentCommandlet.h"
#include "MeridianAudioImport.h"
#include "MeridianMeshImport.h"
#include "MeridianSliceMaps.h"
#include "Misc/Parse.h"
#include "Core/MeridianContentCatalog.h"
#include "Dev/MeridianSliceSpec.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Misc/PackageName.h"
#include "UObject/Package.h"
#include "UObject/SavePackage.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UnrealType.h"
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
	using FSnapshots = TMap<UObject*, TStrongObjectPtr<UObject>>;

	/** Transient copy of an existing asset, taken before the spec writes to it. */
	TStrongObjectPtr<UObject> Snapshot(UObject* Object)
	{
		return TStrongObjectPtr<UObject>(DuplicateObject<UObject>(Object, GetTransientPackage()));
	}

	/**
	 * Same saved property values? Uses each property's own comparison, so texts compare by display string
	 * (a regenerated FText::FromString has no localization key yet, but is the same text).
	 */
	bool SameProperties(const UObject* A, const UObject* B)
	{
		for (TFieldIterator<FProperty> It(A->GetClass()); It; ++It)
		{
			if (It->HasAnyPropertyFlags(CPF_Transient | CPF_DuplicateTransient))
			{
				continue;
			}
			for (int32 Index = 0; Index < It->ArrayDim; ++Index)
			{
				if (!It->Identical_InContainer(A, B, Index, PPF_None))
				{
					UE_LOG(LogMeridianContentBuild, Verbose, TEXT("%s: %s changed"), *A->GetName(), *It->GetName());
					return false;
				}
			}
		}
		return true;
	}

	/**
	 * Finds the existing asset (loading its package) or creates a new public standalone object in its own package.
	 * Existing assets are snapshotted first, so unchanged ones are not re-saved (every save rewrites the file's
	 * bytes, which would churn Git LFS).
	 */
	UObject* FindOrCreateDefinition(UClass* Class, const FString& AssetPath, TSet<UObject*>& OutCreated, FSnapshots& OutSnapshots)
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
			if (!OutSnapshots.Contains(Existing))
			{
				OutSnapshots.Add(Existing, Snapshot(Existing));
			}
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
	// Generated placeholder sounds first (decision 0004), so the audio states below can reference them.
	if (!FParse::Param(*Params, TEXT("NoAudioImport")) && MeridianAudioImport::ImportGeneratedSounds() > 0)
	{
		UE_LOG(LogMeridianContentBuild, Error, TEXT("Nothing else built: generated-audio import failed."));
		return 1;
	}

	// Meshes and textures (decision 0020): the original Blender props and the first free asset, before the maps use them.
	if (!FParse::Param(*Params, TEXT("NoMeshImport")) && MeridianMeshImport::ImportManifest() > 0)
	{
		UE_LOG(LogMeridianContentBuild, Error, TEXT("Nothing else built: mesh import failed."));
		return 1;
	}

	// Decide on audio: build the content transiently and check that every audio state's sounds exist.
	bool bIncludeAudio = true;
	const FMeridianSliceContent Probe = MeridianSlice::BuildSlice(nullptr, /*bIncludeAudio*/ true);
	for (const UMeridianAudioStateDefinition* State : Probe.MakeCatalog().AudioStates)
	{
		bIncludeAudio &= State && AllSoundsExist(*State);
	}
	if (!bIncludeAudio)
	{
		UE_LOG(LogMeridianContentBuild, Display, TEXT("Audio states skipped: their sounds under /Game/Core/Audio do not all exist yet."));
	}

	TSet<UObject*> Created;
	FSnapshots Snapshots;
	const FMeridianDefFactory Factory = [&Created, &Snapshots](UClass* Class, const FString& AssetPath)
	{
		return FindOrCreateDefinition(Class, AssetPath, Created, Snapshots);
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
	int32 Written = 0;
	for (UObject* Asset : Slice.AllObjects())
	{
		if (Created.Contains(Asset))
		{
			FAssetRegistryModule::AssetCreated(Asset);
		}
		else if (const TStrongObjectPtr<UObject>* Before = Snapshots.Find(Asset); Before && Before->IsValid() && SameProperties(Asset, Before->Get()))
		{
			continue; // unchanged
		}
		Failures += SaveDefinition(Asset) ? 0 : 1;
		++Written;
	}

	UE_LOG(LogMeridianContentBuild, Display, TEXT("MeridianBuildContent: %d asset(s) in the slice, %d written (%d new), %d unchanged, %d failure(s), %d warning(s)."),
		Slice.AllObjects().Num(), Written, Created.Num(), Slice.AllObjects().Num() - Written, Failures, Report.Warnings.Num());

	if (Failures == 0 && !FParse::Param(*Params, TEXT("NoMaps")))
	{
		Failures += MeridianSliceMaps::Build(Slice) ? 0 : 1;
	}
	return Failures == 0 ? 0 : 1;
}
