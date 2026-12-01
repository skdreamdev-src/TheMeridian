#include "MeridianAudioImport.h"
#include "AssetImportTask.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "AssetToolsModule.h"
#include "Dom/JsonObject.h"
#include "EditorFramework/AssetImportData.h"
#include "IAssetTools.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "Misc/SecureHash.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Sound/SoundWave.h"
#include "UObject/Package.h"
#include "UObject/SavePackage.h"

DEFINE_LOG_CATEGORY_STATIC(LogMeridianAudioImport, Log, All);

namespace
{
	struct FGeneratedSound
	{
		FString Name;
		FString SourceFile;   // absolute
		FString ContentPath;  // /Game/.../SW_Name
		bool bLoop = false;
	};

	bool ReadManifest(TArray<FGeneratedSound>& OutSounds)
	{
		const FString ManifestPath = FPaths::ConvertRelativePathToFull(FPaths::ProjectDir() / TEXT("SourceArt/Audio/Generated/manifest.json"));
		FString Text;
		if (!FFileHelper::LoadFileToString(Text, *ManifestPath))
		{
			UE_LOG(LogMeridianAudioImport, Display, TEXT("No generated-audio manifest at %s; nothing to import."), *ManifestPath);
			return false;
		}
		TSharedPtr<FJsonObject> Root;
		if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), Root) || !Root.IsValid())
		{
			UE_LOG(LogMeridianAudioImport, Error, TEXT("Could not parse %s"), *ManifestPath);
			return false;
		}
		const TArray<TSharedPtr<FJsonValue>>* Entries = nullptr;
		if (!Root->TryGetArrayField(TEXT("sounds"), Entries))
		{
			UE_LOG(LogMeridianAudioImport, Error, TEXT("%s has no 'sounds' array"), *ManifestPath);
			return false;
		}
		for (const TSharedPtr<FJsonValue>& Value : *Entries)
		{
			const TSharedPtr<FJsonObject> Entry = Value->AsObject();
			if (!Entry.IsValid())
			{
				continue;
			}
			FGeneratedSound& Sound = OutSounds.AddDefaulted_GetRef();
			Sound.Name = Entry->GetStringField(TEXT("name"));
			Sound.SourceFile = FPaths::ConvertRelativePathToFull(FPaths::ProjectDir() / Entry->GetStringField(TEXT("file")));
			Sound.ContentPath = Entry->GetStringField(TEXT("contentPath"));
			Sound.bLoop = Entry->GetBoolField(TEXT("loop"));
		}
		return true;
	}

	USoundWave* LoadExisting(const FString& ContentPath)
	{
		if (!FPackageName::DoesPackageExist(ContentPath))
		{
			return nullptr;
		}
		const FString ObjectPath = ContentPath + TEXT(".") + FPackageName::GetShortName(ContentPath);
		return LoadObject<USoundWave>(nullptr, *ObjectPath);
	}

	bool IsCurrent(const USoundWave* Wave, const FMD5Hash& SourceHash, bool bLoop)
	{
		if (!Wave || !Wave->AssetImportData || Wave->AssetImportData->GetSourceFileCount() != 1)
		{
			return false;
		}
		const bool bSameSource = Wave->AssetImportData->GetSourceData().SourceFiles[0].FileHash == SourceHash;
		const bool bSettings = Wave->bLooping == bLoop
			&& (!bLoop || Wave->VirtualizationMode == EVirtualizationMode::PlayWhenSilent);
		return bSameSource && bSettings;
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
		const FSavePackageResultStruct Result = UPackage::Save(Package, Asset, *Filename, Args);
		const bool bSaved = Result.Result == ESavePackageResult::Success;
		UE_LOG(LogMeridianAudioImport, Display, TEXT("%s %s"), bSaved ? TEXT("Saved") : TEXT("FAILED to save"), *Filename);
		return bSaved;
	}
}

namespace MeridianAudioImport
{
	int32 ImportGeneratedSounds()
	{
		TArray<FGeneratedSound> Sounds;
		if (!ReadManifest(Sounds))
		{
			return 0;
		}

		IAssetTools& AssetTools = FModuleManager::LoadModuleChecked<FAssetToolsModule>(TEXT("AssetTools")).Get();
		int32 Failures = 0;
		int32 Imported = 0;
		for (const FGeneratedSound& Sound : Sounds)
		{
			if (!FPaths::FileExists(Sound.SourceFile))
			{
				UE_LOG(LogMeridianAudioImport, Error, TEXT("%s: source %s is missing (run Tools/Audio/generate_placeholder_audio.py)"), *Sound.Name, *Sound.SourceFile);
				++Failures;
				continue;
			}
			const FMD5Hash SourceHash = FMD5Hash::HashFile(*Sound.SourceFile);
			USoundWave* Wave = LoadExisting(Sound.ContentPath);
			if (IsCurrent(Wave, SourceHash, Sound.bLoop))
			{
				continue;
			}

			const bool bSourceChanged = !Wave || !Wave->AssetImportData || Wave->AssetImportData->GetSourceFileCount() != 1
				|| !(Wave->AssetImportData->GetSourceData().SourceFiles[0].FileHash == SourceHash);
			if (bSourceChanged)
			{
				UAssetImportTask* Task = NewObject<UAssetImportTask>();
				Task->Filename = Sound.SourceFile;
				Task->DestinationPath = FPackageName::GetLongPackagePath(Sound.ContentPath);
				Task->DestinationName = FPackageName::GetShortName(Sound.ContentPath);
				Task->bAutomated = true;
				Task->bReplaceExisting = true;
				Task->bReplaceExistingSettings = false;
				Task->bSave = false;
				Task->bAsync = false;
				AssetTools.ImportAssetTasks({ Task });
				Wave = nullptr;
				for (UObject* Object : Task->GetObjects())
				{
					Wave = Cast<USoundWave>(Object);
					if (Wave)
					{
						break;
					}
				}
				if (!Wave)
				{
					UE_LOG(LogMeridianAudioImport, Error, TEXT("%s: import of %s produced no sound wave"), *Sound.Name, *Sound.SourceFile);
					++Failures;
					continue;
				}
				FAssetRegistryModule::AssetCreated(Wave);
			}

			Wave->bLooping = Sound.bLoop;
			if (Sound.bLoop)
			{
				Wave->VirtualizationMode = EVirtualizationMode::PlayWhenSilent;
			}
			Wave->PostEditChange();
			Failures += SaveAsset(Wave) ? 0 : 1;
			++Imported;
			UE_LOG(LogMeridianAudioImport, Display, TEXT("%s -> %s (%s, %.2f s)"), *Sound.Name, *Sound.ContentPath,
				Sound.bLoop ? TEXT("loop") : TEXT("one-shot"), Wave->Duration);
		}
		UE_LOG(LogMeridianAudioImport, Display, TEXT("Generated audio: %d sound(s) in manifest, %d imported or updated, %d failure(s)."),
			Sounds.Num(), Imported, Failures);
		return Failures;
	}
}
