#include "Dev/MeridianAssetAudit.h"

#if WITH_EDITOR

#include "AssetRegistry/AssetData.h"
#include "AssetRegistry/IAssetRegistry.h"
#include "Dom/JsonObject.h"
#include "Engine/DataAsset.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "PhysicsEngine/BodySetup.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Sound/SoundWave.h"
#include "StaticMeshResources.h"

namespace MeridianAssetAudit
{
	namespace
	{
		FString KindOf(const FString& ClassPath, bool bIsDataAsset)
		{
			static const TMap<FString, FString> Kinds = {
				{ TEXT("/Script/Engine.World"), TEXT("Map") },
				{ TEXT("/Script/Engine.StaticMesh"), TEXT("Static mesh") },
				{ TEXT("/Script/Engine.SkeletalMesh"), TEXT("Skeletal mesh") },
				{ TEXT("/Script/Engine.Material"), TEXT("Material") },
				{ TEXT("/Script/Engine.MaterialInstanceConstant"), TEXT("Material instance") },
				{ TEXT("/Script/Engine.Texture2D"), TEXT("Texture") },
				{ TEXT("/Script/Engine.SoundWave"), TEXT("Sound") },
				{ TEXT("/Script/Engine.SoundCue"), TEXT("Sound cue") },
				{ TEXT("/Script/Engine.Blueprint"), TEXT("Blueprint") },
			};
			if (const FString* Kind = Kinds.Find(ClassPath))
			{
				return *Kind;
			}
			return bIsDataAsset ? FString(TEXT("Data asset")) : ClassPath;
		}

		/** Field 0 or 1 of every data line of a register (its IDs or its asset names). */
		TSet<FString> RegisterColumn(const TCHAR* File, int32 Column)
		{
			TSet<FString> Values;
			TArray<FString> Lines;
			if (FFileHelper::LoadFileToStringArray(Lines, *(FPaths::ProjectDir() / File)))
			{
				for (int32 Index = 1; Index < Lines.Num(); ++Index)
				{
					const TArray<FString> Fields = ParseCsvLine(Lines[Index]);
					if (Fields.IsValidIndex(Column) && !Fields[Column].IsEmpty())
					{
						Values.Add(Fields[Column]);
					}
				}
			}
			return Values;
		}

		struct FManifest
		{
			/** Content path (package name) -> register ID, for every imported mesh, texture and built material. */
			TMap<FString, FString> IdByPath;
			/** Folders of the imported meshes (the FBX importer puts a mesh's own materials beside it). */
			TSet<FString> MeshFolders;
			bool bRead = false;
		};

		FManifest ReadManifest()
		{
			FManifest Manifest;
			FString Text;
			if (!FFileHelper::LoadFileToString(Text, *(FPaths::ProjectDir() / TEXT("SourceArt/MeshManifest.json"))))
			{
				return Manifest;
			}
			TSharedPtr<FJsonObject> Root;
			if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), Root) || !Root.IsValid())
			{
				return Manifest;
			}
			Manifest.bRead = true;
			for (const TCHAR* Section : { TEXT("meshes"), TEXT("textures") })
			{
				const TArray<TSharedPtr<FJsonValue>>* Entries = nullptr;
				if (!Root->TryGetArrayField(Section, Entries))
				{
					continue;
				}
				for (const TSharedPtr<FJsonValue>& Value : *Entries)
				{
					const TSharedPtr<FJsonObject> Entry = Value->AsObject();
					FString Id, Path;
					if (!Entry.IsValid() || !Entry->TryGetStringField(TEXT("id"), Id) || !Entry->TryGetStringField(TEXT("contentPath"), Path))
					{
						continue;
					}
					Manifest.IdByPath.Add(Path, Id);
					if (FCString::Strcmp(Section, TEXT("meshes")) == 0)
					{
						Manifest.MeshFolders.Add(FPackageName::GetLongPackagePath(Path));
						const TSharedPtr<FJsonObject>* Material = nullptr;
						FString MaterialPath;
						if (Entry->TryGetObjectField(TEXT("material"), Material) && (*Material)->TryGetStringField(TEXT("contentPath"), MaterialPath))
						{
							Manifest.IdByPath.Add(MaterialPath, Id);
						}
					}
				}
			}
			return Manifest;
		}
	}

	FString ExpectedPrefix(const FString& ClassPath, bool bIsDataAsset)
	{
		static const TMap<FString, FString> Prefixes = {
			{ TEXT("/Script/Engine.World"), TEXT("L_") },
			{ TEXT("/Script/Engine.StaticMesh"), TEXT("SM_") },
			{ TEXT("/Script/Engine.SkeletalMesh"), TEXT("SK_") },
			{ TEXT("/Script/Engine.Material"), TEXT("M_") },
			{ TEXT("/Script/Engine.MaterialInstanceConstant"), TEXT("MI_") },
			{ TEXT("/Script/Engine.Texture2D"), TEXT("T_") },
			{ TEXT("/Script/Engine.SoundWave"), TEXT("SW_") },
			{ TEXT("/Script/Engine.SoundCue"), TEXT("SC_") },
			{ TEXT("/Script/MetasoundEngine.MetaSoundSource"), TEXT("MS_") },
			{ TEXT("/Script/Engine.Blueprint"), TEXT("BP_") },
			{ TEXT("/Script/Niagara.NiagaraSystem"), TEXT("NS_") },
			{ TEXT("/Script/Niagara.NiagaraEmitter"), TEXT("NE_") },
		};
		if (const FString* Prefix = Prefixes.Find(ClassPath))
		{
			return *Prefix;
		}
		return bIsDataAsset ? FString(TEXT("DA_")) : FString();
	}

	FString TextureProblem(const FString& Name, bool bSRGB, bool bNormalMapCompression)
	{
		int32 Underscore = INDEX_NONE;
		if (!Name.FindLastChar(TEXT('_'), Underscore) || Underscore == 1) // "T_Name": no purpose suffix after the prefix
		{
			return TEXT("texture name has no purpose suffix (_BC, _N, _R, _M or _AO)");
		}
		const FString Suffix = Name.Mid(Underscore + 1);
		if (Suffix == TEXT("N"))
		{
			return bNormalMapCompression && !bSRGB ? FString() : FString(TEXT("a _N texture must use normal-map compression and be linear (not sRGB)"));
		}
		if (Suffix == TEXT("BC"))
		{
			return bSRGB && !bNormalMapCompression ? FString() : FString(TEXT("a _BC texture is colour: sRGB, not normal-map compression"));
		}
		if (Suffix == TEXT("R") || Suffix == TEXT("M") || Suffix == TEXT("AO"))
		{
			return !bSRGB && !bNormalMapCompression ? FString() : FString(TEXT("a _R, _M or _AO texture is data: linear (not sRGB), not normal-map compression"));
		}
		return FString::Printf(TEXT("unknown texture purpose suffix _%s (use _BC, _N, _R, _M or _AO)"), *Suffix);
	}

	TArray<FString> ParseCsvLine(const FString& Line)
	{
		TArray<FString> Fields;
		FString Field;
		bool bQuoted = false;
		for (int32 Index = 0; Index < Line.Len(); ++Index)
		{
			const TCHAR Ch = Line[Index];
			if (bQuoted)
			{
				if (Ch == TEXT('"') && Index + 1 < Line.Len() && Line[Index + 1] == TEXT('"'))
				{
					Field.AppendChar(TEXT('"'));
					++Index;
				}
				else if (Ch == TEXT('"'))
				{
					bQuoted = false;
				}
				else
				{
					Field.AppendChar(Ch);
				}
			}
			else if (Ch == TEXT('"'))
			{
				bQuoted = true;
			}
			else if (Ch == TEXT(','))
			{
				Fields.Add(Field);
				Field.Reset();
			}
			else if (Ch != TEXT('\r'))
			{
				Field.AppendChar(Ch);
			}
		}
		Fields.Add(Field);
		return Fields;
	}

	FMeridianAssetAudit Run()
	{
		FMeridianAssetAudit Audit;
		IAssetRegistry& Registry = IAssetRegistry::GetChecked();
		Registry.SearchAllAssets(/*bSynchronousSearch*/ true);
		TArray<FAssetData> Assets;
		Registry.GetAssetsByPath(FName(TEXT("/Game")), Assets, /*bRecursive*/ true);
		Assets.Sort([](const FAssetData& A, const FAssetData& B) { return A.PackageName.LexicalLess(B.PackageName); });

		const TSet<FString> AudioNames = RegisterColumn(TEXT("Docs/AUDIO_REGISTER.csv"), 1);
		const TSet<FString> AssetIds = RegisterColumn(TEXT("Docs/ASSET_REGISTER.csv"), 0);
		const FManifest Manifest = ReadManifest();
		if (!Manifest.bRead)
		{
			Audit.Errors.Add({ TEXT("SourceArt/MeshManifest.json"), TEXT("could not be read") });
		}
		auto Error = [&Audit](const FString& Asset, const FString& Problem) { Audit.Errors.Add({ Asset, Problem }); };
		// Settings name some assets by path (the UI and gate sounds in DefaultGame.ini): that is a use too.
		FString ConfigText;
		TArray<FString> ConfigFiles;
		IFileManager::Get().FindFiles(ConfigFiles, *(FPaths::ProjectConfigDir() / TEXT("*.ini")), true, false);
		for (const FString& File : ConfigFiles)
		{
			FString Text;
			if (FFileHelper::LoadFileToString(Text, *(FPaths::ProjectConfigDir() / File)))
			{
				ConfigText += Text;
			}
		}

		for (const FAssetData& Asset : Assets)
		{
			const FString Package = Asset.PackageName.ToString();
			if (Package.Contains(TEXT("/__ExternalActors__/")) || Package.Contains(TEXT("/__ExternalObjects__/")))
			{
				continue;
			}
			++Audit.AssetCount;
			const FString Name = Asset.AssetName.ToString();
			const FString ClassPath = Asset.AssetClassPath.ToString();
			const UClass* Class = Asset.GetClass();
			const bool bIsDataAsset = Class && Class->IsChildOf(UDataAsset::StaticClass());
			const FString Kind = KindOf(ClassPath, bIsDataAsset);
			++Audit.CountByKind.FindOrAdd(Kind);

			// Names.
			const FString Prefix = ExpectedPrefix(ClassPath, bIsDataAsset);
			if (Prefix.IsEmpty())
			{
				Audit.Notes.Add({ Package, FString::Printf(TEXT("no naming rule for class %s"), *ClassPath) });
			}
			else if (!Name.StartsWith(Prefix, ESearchCase::CaseSensitive) && !(Prefix == TEXT("BP_") && Name.StartsWith(TEXT("BPC_"), ESearchCase::CaseSensitive)))
			{
				Error(Package, FString::Printf(TEXT("a %s must be named %s... (01_UE_Project_Structure.md)"), *Kind, *Prefix));
			}

			// References: every /Game package this one needs must exist.
			TArray<FName> Dependencies;
			Registry.GetDependencies(Asset.PackageName, Dependencies, UE::AssetRegistry::EDependencyCategory::Package);
			for (const FName Dependency : Dependencies)
			{
				const FString DependencyName = Dependency.ToString();
				if (DependencyName.StartsWith(TEXT("/Game/")) && !FPackageName::DoesPackageExist(DependencyName))
				{
					Error(Package, FString::Printf(TEXT("refers to %s, which does not exist"), *DependencyName));
				}
			}

			// Figures and per-kind rules.
			FString Details;
			UObject* Object = Kind == TEXT("Map") ? nullptr : Asset.GetAsset();
			if (const UStaticMesh* Mesh = Cast<UStaticMesh>(Object))
			{
				const FVector Size = Mesh->GetBoundingBox().GetSize();
				const int32 Triangles = Mesh->GetRenderData() && Mesh->GetRenderData()->LODResources.Num() > 0 ? Mesh->GetNumTriangles(0) : -1;
				const int32 Collision = Mesh->GetBodySetup() ? Mesh->GetBodySetup()->AggGeom.GetElementCount() : 0;
				Details = FString::Printf(TEXT("%d triangles; %.1f x %.1f x %.1f cm; %d collision shape(s)"), Triangles, Size.X, Size.Y, Size.Z, Collision);
				if (Collision == 0)
				{
					Error(Package, TEXT("has no collision"));
				}
			}
			else if (const UTexture2D* Texture = Cast<UTexture2D>(Object))
			{
				const bool bNormal = Texture->CompressionSettings == TC_Normalmap;
				Details = FString::Printf(TEXT("%d x %d; %s; %s"), Texture->Source.GetSizeX(), Texture->Source.GetSizeY(), Texture->SRGB ? TEXT("sRGB") : TEXT("linear"),
					*StaticEnum<TextureCompressionSettings>()->GetNameStringByValue(Texture->CompressionSettings));
				const FString Problem = TextureProblem(Name, Texture->SRGB, bNormal);
				if (!Problem.IsEmpty())
				{
					Error(Package, Problem);
				}
			}
			else if (const USoundWave* Wave = Cast<USoundWave>(Object))
			{
				Details = FString::Printf(TEXT("%.2f s; %d channel(s)%s"), Wave->Duration, Wave->NumChannels, Wave->bLooping ? TEXT("; loops") : TEXT(""));
			}
			else if (Kind == TEXT("Data asset") && Class)
			{
				Details = Class->GetName();
			}

			// Licences.
			if (Kind == TEXT("Sound") && !AudioNames.Contains(Package))
			{
				Error(Package, TEXT("has no row in Docs/AUDIO_REGISTER.csv"));
			}
			if (Kind == TEXT("Static mesh") || Kind == TEXT("Skeletal mesh") || Kind == TEXT("Texture"))
			{
				const FString* Id = Manifest.IdByPath.Find(Package);
				if (!Id)
				{
					Error(Package, TEXT("is not imported from SourceArt/MeshManifest.json (no source or register ID)"));
				}
				else if (!AssetIds.Contains(*Id))
				{
					Error(Package, FString::Printf(TEXT("register ID %s has no row in Docs/ASSET_REGISTER.csv"), **Id));
				}
				else
				{
					Details += FString::Printf(TEXT("; %s"), **Id);
				}
			}
			if ((Kind == TEXT("Material") || Kind == TEXT("Material instance")) && !Manifest.IdByPath.Contains(Package)
				&& !Manifest.MeshFolders.Contains(FPackageName::GetLongPackagePath(Package)))
			{
				Error(Package, TEXT("is neither built for nor imported with a registered mesh"));
			}

			// Something nothing uses (maps and data assets are loaded by name).
			if (Kind != TEXT("Map") && Kind != TEXT("Data asset"))
			{
				TArray<FName> Referencers;
				Registry.GetReferencers(Asset.PackageName, Referencers, UE::AssetRegistry::EDependencyCategory::Package);
				if (Referencers.Num() == 0 && !ConfigText.Contains(Package + TEXT(".")))
				{
					Audit.Notes.Add({ Package, TEXT("nothing refers to it (no asset, no project setting)") });
				}
			}
			Audit.Rows.Add({ Kind, Package, Details });
		}
		Audit.Rows.Sort([](const FMeridianAssetRow& A, const FMeridianAssetRow& B) { return A.Kind != B.Kind ? A.Kind < B.Kind : A.Asset < B.Asset; });
		return Audit;
	}

	FString ToMarkdown(const FMeridianAssetAudit& Audit)
	{
		TArray<FString> Lines = {
			TEXT("# Asset report"),
			TEXT(""),
			TEXT("Generated from the project by `UnrealEditor-Cmd.exe Meridian.uproject -run=MeridianAssetReport -unattended -nullrhi` (decision 0023). Do not edit by hand."),
			TEXT(""),
			TEXT("Checked for every asset under `/Game`: the name prefix (`ProjectBrief/TECHNICAL/01_UE_Project_Structure.md`), texture suffix against its settings, "
				"that every `/Game` package it depends on exists, a licence row (sounds: `Docs/AUDIO_REGISTER.csv`; meshes and textures: `SourceArt/MeshManifest.json` and `Docs/ASSET_REGISTER.csv`) "
				"and collision on every static mesh."),
			TEXT(""),
			FString::Printf(TEXT("**%d assets, %d errors.**"), Audit.AssetCount, Audit.Errors.Num()),
			TEXT(""),
			TEXT("| Kind | Count |"),
			TEXT("|---|---|"),
		};
		TArray<FString> Kinds;
		Audit.CountByKind.GetKeys(Kinds);
		Kinds.Sort();
		for (const FString& Kind : Kinds)
		{
			Lines.Add(FString::Printf(TEXT("| %s | %d |"), *Kind, Audit.CountByKind.FindRef(Kind)));
		}
		Lines.Append({ TEXT(""), TEXT("## Errors"), TEXT("") });
		if (Audit.Errors.Num() == 0)
		{
			Lines.Add(TEXT("None."));
		}
		for (const FMeridianAssetFinding& Finding : Audit.Errors)
		{
			Lines.Add(FString::Printf(TEXT("- `%s`: %s"), *Finding.Asset, *Finding.Problem));
		}
		Lines.Append({ TEXT(""), TEXT("## Notes"), TEXT("") });
		if (Audit.Notes.Num() == 0)
		{
			Lines.Add(TEXT("None."));
		}
		for (const FMeridianAssetFinding& Finding : Audit.Notes)
		{
			Lines.Add(FString::Printf(TEXT("- `%s`: %s"), *Finding.Asset, *Finding.Problem));
		}
		FString CurrentKind;
		for (const FMeridianAssetRow& Row : Audit.Rows)
		{
			if (Row.Kind != CurrentKind)
			{
				CurrentKind = Row.Kind;
				Lines.Append({ TEXT(""), FString::Printf(TEXT("## %s"), *CurrentKind), TEXT(""), TEXT("| Asset | Details |"), TEXT("|---|---|") });
			}
			Lines.Add(FString::Printf(TEXT("| `%s` | %s |"), *Row.Asset, Row.Details.IsEmpty() ? TEXT("") : *Row.Details));
		}
		Lines.Add(TEXT(""));
		return FString::Join(Lines, TEXT("\n"));
	}
}

#endif // WITH_EDITOR
