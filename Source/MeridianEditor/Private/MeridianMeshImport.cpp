#include "MeridianMeshImport.h"
#include "AssetImportTask.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "AssetToolsModule.h"
#include "Dom/JsonObject.h"
#include "EditorFramework/AssetImportData.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Factories/FbxImportUI.h"
#include "Factories/FbxStaticMeshImportData.h"
#include "Factories/MaterialFactoryNew.h"
#include "HAL/IConsoleManager.h"
#include "IAssetTools.h"
#include "MaterialEditingLibrary.h"
#include "Materials/Material.h"
#include "Materials/MaterialExpressionTextureSample.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "Misc/SecureHash.h"
#include "PhysicsEngine/BodySetup.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "UObject/Package.h"
#include "UObject/SavePackage.h"

DEFINE_LOG_CATEGORY_STATIC(LogMeridianMeshImport, Log, All);

namespace
{
	struct FTextureEntry
	{
		FString Id;
		FString File;
		FString ContentPath;
		FString Kind; // color, normal, mask
	};

	struct FMaterialEntry
	{
		FString ContentPath;
		FString BaseColor;
		FString Normal;
		FString Roughness;
	};

	struct FMeshEntry
	{
		FString Id;
		FString File;
		FString ContentPath;
		FString Collision; // ucx or auto
		bool bImportMaterials = false;
		TOptional<FMaterialEntry> Material;
	};

	FString Full(const FString& Relative)
	{
		return FPaths::ConvertRelativePathToFull(FPaths::ProjectDir() / Relative);
	}

	FString ObjectPath(const FString& ContentPath)
	{
		return ContentPath + TEXT(".") + FPackageName::GetShortName(ContentPath);
	}

	template <typename T>
	T* LoadExisting(const FString& ContentPath)
	{
		return FPackageName::DoesPackageExist(ContentPath) ? LoadObject<T>(nullptr, *ObjectPath(ContentPath)) : nullptr;
	}

	bool ReadManifest(TArray<FTextureEntry>& OutTextures, TArray<FMeshEntry>& OutMeshes)
	{
		const FString Path = Full(TEXT("SourceArt/MeshManifest.json"));
		FString Text;
		if (!FFileHelper::LoadFileToString(Text, *Path))
		{
			UE_LOG(LogMeridianMeshImport, Display, TEXT("No mesh manifest at %s; nothing to import."), *Path);
			return false;
		}
		TSharedPtr<FJsonObject> Root;
		if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), Root) || !Root.IsValid())
		{
			UE_LOG(LogMeridianMeshImport, Error, TEXT("Could not parse %s"), *Path);
			return false;
		}
		const TArray<TSharedPtr<FJsonValue>>* Textures = nullptr;
		if (Root->TryGetArrayField(TEXT("textures"), Textures))
		{
			for (const TSharedPtr<FJsonValue>& Value : *Textures)
			{
				const TSharedPtr<FJsonObject> Entry = Value->AsObject();
				FTextureEntry& Texture = OutTextures.AddDefaulted_GetRef();
				Texture.Id = Entry->GetStringField(TEXT("id"));
				Texture.File = Full(Entry->GetStringField(TEXT("file")));
				Texture.ContentPath = Entry->GetStringField(TEXT("contentPath"));
				Texture.Kind = Entry->GetStringField(TEXT("kind"));
			}
		}
		const TArray<TSharedPtr<FJsonValue>>* Meshes = nullptr;
		if (Root->TryGetArrayField(TEXT("meshes"), Meshes))
		{
			for (const TSharedPtr<FJsonValue>& Value : *Meshes)
			{
				const TSharedPtr<FJsonObject> Entry = Value->AsObject();
				FMeshEntry& Mesh = OutMeshes.AddDefaulted_GetRef();
				Mesh.Id = Entry->GetStringField(TEXT("id"));
				Mesh.File = Full(Entry->GetStringField(TEXT("file")));
				Mesh.ContentPath = Entry->GetStringField(TEXT("contentPath"));
				Mesh.Collision = Entry->GetStringField(TEXT("collision"));
				Mesh.bImportMaterials = Entry->GetBoolField(TEXT("importMaterials"));
				const TSharedPtr<FJsonObject>* Material = nullptr;
				if (Entry->TryGetObjectField(TEXT("material"), Material))
				{
					FMaterialEntry Def;
					Def.ContentPath = (*Material)->GetStringField(TEXT("contentPath"));
					Def.BaseColor = (*Material)->GetStringField(TEXT("baseColor"));
					Def.Normal = (*Material)->GetStringField(TEXT("normal"));
					Def.Roughness = (*Material)->GetStringField(TEXT("roughness"));
					Mesh.Material = Def;
				}
			}
		}
		return true;
	}

	bool IsCurrent(const UObject* Asset, const UAssetImportData* ImportData, const FMD5Hash& Hash)
	{
		return Asset && ImportData && ImportData->GetSourceFileCount() == 1 && ImportData->GetSourceData().SourceFiles[0].FileHash == Hash;
	}

	bool SaveAsset(UObject* Asset)
	{
		UPackage* Package = Asset->GetPackage();
		Package->MarkPackageDirty();
		const FString Filename = FPackageName::LongPackageNameToFilename(Package->GetName(), FPackageName::GetAssetPackageExtension());
		FSavePackageArgs Args;
		Args.TopLevelFlags = RF_Public | RF_Standalone;
		Args.SaveFlags = SAVE_NoError;
		Args.Error = GWarn;
		const bool bSaved = UPackage::Save(Package, Asset, *Filename, Args).Result == ESavePackageResult::Success;
		UE_LOG(LogMeridianMeshImport, Display, TEXT("%s %s"), bSaved ? TEXT("Saved") : TEXT("FAILED to save"), *Filename);
		return bSaved;
	}

	/** Runs one automated import task and returns the first object of class T it produced. */
	template <typename T>
	T* RunImport(IAssetTools& AssetTools, const FString& File, const FString& ContentPath, UObject* Options)
	{
		UAssetImportTask* Task = NewObject<UAssetImportTask>();
		Task->Filename = File;
		Task->DestinationPath = FPackageName::GetLongPackagePath(ContentPath);
		Task->DestinationName = FPackageName::GetShortName(ContentPath);
		Task->bAutomated = true;
		Task->bReplaceExisting = true;
		Task->bReplaceExistingSettings = true;
		Task->bSave = false;
		Task->bAsync = false;
		Task->Options = Options;
		AssetTools.ImportAssetTasks({ Task });
		for (UObject* Object : Task->GetObjects())
		{
			if (T* Typed = Cast<T>(Object))
			{
				return Typed;
			}
		}
		return nullptr;
	}

	/** The legacy importers name assets by DestinationName and honour FbxImportUI; Interchange is restored afterwards. */
	struct FLegacyImporters
	{
		TArray<TPair<IConsoleVariable*, bool>> Saved;
		FLegacyImporters()
		{
			for (const TCHAR* Name : { TEXT("Interchange.FeatureFlags.Import.FBX"), TEXT("Interchange.FeatureFlags.Import.JPG") })
			{
				if (IConsoleVariable* Var = IConsoleManager::Get().FindConsoleVariable(Name))
				{
					Saved.Emplace(Var, Var->GetBool());
					Var->Set(false, ECVF_SetByCode);
				}
				else
				{
					UE_LOG(LogMeridianMeshImport, Display, TEXT("%s not found; the default importer is used."), Name);
				}
			}
		}
		~FLegacyImporters()
		{
			for (const TPair<IConsoleVariable*, bool>& Entry : Saved)
			{
				Entry.Key->Set(Entry.Value, ECVF_SetByCode);
			}
		}
	};

	UMaterial* BuildPbrMaterial(const FMaterialEntry& Def, int32& Failures)
	{
		UTexture2D* BaseColor = LoadExisting<UTexture2D>(Def.BaseColor);
		UTexture2D* Normal = LoadExisting<UTexture2D>(Def.Normal);
		UTexture2D* Roughness = LoadExisting<UTexture2D>(Def.Roughness);
		if (!BaseColor || !Normal || !Roughness)
		{
			UE_LOG(LogMeridianMeshImport, Error, TEXT("%s: a texture is missing"), *Def.ContentPath);
			++Failures;
			return nullptr;
		}
		UMaterial* Material = LoadExisting<UMaterial>(Def.ContentPath);
		if (!Material)
		{
			UPackage* Package = CreatePackage(*Def.ContentPath);
			UMaterialFactoryNew* Factory = NewObject<UMaterialFactoryNew>();
			Material = Cast<UMaterial>(Factory->FactoryCreateNew(UMaterial::StaticClass(), Package, FName(*FPackageName::GetShortName(Def.ContentPath)),
				RF_Public | RF_Standalone, nullptr, GWarn));
			FAssetRegistryModule::AssetCreated(Material);
		}
		// Not UMaterialEditingLibrary::DeleteAllMaterialExpressions: it removes from the array it iterates and skips every
		// other node (a rebuilt material kept a stale sample). Copy first, then delete.
		TArray<UMaterialExpression*> Old;
		for (UMaterialExpression* Expression : Material->GetExpressions())
		{
			Old.Add(Expression);
		}
		for (UMaterialExpression* Expression : Old)
		{
			UMaterialEditingLibrary::DeleteMaterialExpression(Material, Expression);
		}
		auto Sample = [Material](UTexture2D* Texture, int32 Y, EMaterialProperty Property, const FString& Output)
		{
			UMaterialExpressionTextureSample* Node = Cast<UMaterialExpressionTextureSample>(
				UMaterialEditingLibrary::CreateMaterialExpression(Material, UMaterialExpressionTextureSample::StaticClass(), -400, Y));
			Node->Texture = Texture;
			Node->AutoSetSampleType();
			UMaterialEditingLibrary::ConnectMaterialProperty(Node, Output, Property);
		};
		Sample(BaseColor, 0, MP_BaseColor, TEXT("RGB"));
		Sample(Normal, 250, MP_Normal, TEXT("RGB"));
		Sample(Roughness, 500, MP_Roughness, TEXT("R"));
		UMaterialEditingLibrary::RecompileMaterial(Material);
		Failures += SaveAsset(Material) ? 0 : 1;
		return Material;
	}
}

namespace MeridianMeshImport
{
	int32 ImportManifest()
	{
		TArray<FTextureEntry> Textures;
		TArray<FMeshEntry> Meshes;
		if (!ReadManifest(Textures, Meshes))
		{
			return 0;
		}
		IAssetTools& AssetTools = FModuleManager::LoadModuleChecked<FAssetToolsModule>(TEXT("AssetTools")).Get();
		const FLegacyImporters Legacy;
		int32 Failures = 0;
		int32 Imported = 0;

		for (const FTextureEntry& Entry : Textures)
		{
			if (!FPaths::FileExists(Entry.File))
			{
				UE_LOG(LogMeridianMeshImport, Error, TEXT("%s: source %s is missing"), *Entry.Id, *Entry.File);
				++Failures;
				continue;
			}
			const FMD5Hash Hash = FMD5Hash::HashFile(*Entry.File);
			UTexture2D* Texture = LoadExisting<UTexture2D>(Entry.ContentPath);
			if (Texture && IsCurrent(Texture, Texture->AssetImportData, Hash))
			{
				continue;
			}
			Texture = RunImport<UTexture2D>(AssetTools, Entry.File, Entry.ContentPath, nullptr);
			if (!Texture || Texture->GetPathName() != ObjectPath(Entry.ContentPath))
			{
				UE_LOG(LogMeridianMeshImport, Error, TEXT("%s: importing %s did not produce %s"), *Entry.Id, *Entry.File, *Entry.ContentPath);
				++Failures;
				continue;
			}
			if (Entry.Kind == TEXT("normal"))
			{
				Texture->CompressionSettings = TC_Normalmap;
				Texture->SRGB = false;
			}
			else if (Entry.Kind == TEXT("mask"))
			{
				Texture->CompressionSettings = TC_Masks;
				Texture->SRGB = false;
			}
			Texture->PostEditChange();
			FAssetRegistryModule::AssetCreated(Texture);
			Failures += SaveAsset(Texture) ? 0 : 1;
			++Imported;
		}

		for (const FMeshEntry& Entry : Meshes)
		{
			if (!FPaths::FileExists(Entry.File))
			{
				UE_LOG(LogMeridianMeshImport, Error, TEXT("%s: source %s is missing"), *Entry.Id, *Entry.File);
				++Failures;
				continue;
			}
			const FMD5Hash Hash = FMD5Hash::HashFile(*Entry.File);
			UStaticMesh* Mesh = LoadExisting<UStaticMesh>(Entry.ContentPath);
			const bool bMaterialMissing = Entry.Material.IsSet() && !LoadExisting<UMaterial>(Entry.Material->ContentPath);
			if (Mesh && IsCurrent(Mesh, Mesh->GetAssetImportData(), Hash) && !bMaterialMissing)
			{
				continue;
			}

			UFbxImportUI* Options = NewObject<UFbxImportUI>();
			Options->bImportMesh = true;
			Options->bImportAsSkeletal = false;
			Options->MeshTypeToImport = FBXIT_StaticMesh;
			Options->bAutomatedImportShouldDetectType = false;
			Options->bImportMaterials = Entry.bImportMaterials;
			Options->bImportTextures = false;
			Options->bImportAnimations = false;
			Options->StaticMeshImportData->bCombineMeshes = true;
			Options->StaticMeshImportData->bAutoGenerateCollision = Entry.Collision != TEXT("ucx"); // UCX_ proxies are used as they are
			Options->StaticMeshImportData->bGenerateLightmapUVs = true;
			Options->StaticMeshImportData->ImportUniformScale = 1.0f;
			// Honour the unit the FBX declares (Blender writes metres): without this a 1 m cube arrives as 1 cm.
			// Found by the calibration cube on the first import (decision 0020).
			Options->StaticMeshImportData->bConvertSceneUnit = true;
			Mesh = RunImport<UStaticMesh>(AssetTools, Entry.File, Entry.ContentPath, Options);
			if (!Mesh || Mesh->GetPathName() != ObjectPath(Entry.ContentPath))
			{
				UE_LOG(LogMeridianMeshImport, Error, TEXT("%s: importing %s did not produce %s"), *Entry.Id, *Entry.File, *Entry.ContentPath);
				++Failures;
				continue;
			}
			if (Entry.Material.IsSet())
			{
				if (UMaterial* Material = BuildPbrMaterial(Entry.Material.GetValue(), Failures))
				{
					Mesh->SetMaterial(0, Material);
				}
			}
			if (UBodySetup* Body = Mesh->GetBodySetup())
			{
				Body->CollisionTraceFlag = CTF_UseDefault; // simple collision for movement, complex for traces
			}
			Mesh->PostEditChange();
			FAssetRegistryModule::AssetCreated(Mesh);
			Failures += SaveAsset(Mesh) ? 0 : 1;
			// Materials the FBX import created (Blender props) are saved with their own packages.
			for (const FStaticMaterial& Slot : Mesh->GetStaticMaterials())
			{
				if (UMaterialInterface* Used = Slot.MaterialInterface; Used && Used->GetPackage() != Mesh->GetPackage() && Used->GetPackage()->IsDirty())
				{
					Failures += SaveAsset(Used) ? 0 : 1;
				}
			}
			++Imported;
			const FBoxSphereBounds Bounds = Mesh->GetBounds();
			UE_LOG(LogMeridianMeshImport, Display, TEXT("%s -> %s: %d triangles, bounds %.0f x %.0f x %.0f cm, %d material slot(s), %d simple collision shape(s)"),
				*Entry.Id, *Entry.ContentPath, Mesh->GetNumTriangles(0), Bounds.BoxExtent.X * 2.0, Bounds.BoxExtent.Y * 2.0, Bounds.BoxExtent.Z * 2.0,
				Mesh->GetStaticMaterials().Num(), Mesh->GetBodySetup() ? Mesh->GetBodySetup()->AggGeom.GetElementCount() : 0);
		}
		UE_LOG(LogMeridianMeshImport, Display, TEXT("Meshes and textures: %d in manifest, %d imported or updated, %d failure(s)."),
			Textures.Num() + Meshes.Num(), Imported, Failures);
		return Failures;
	}
}
