#include "Save/MeridianSaveCodec.h"
#include "Save/MeridianSaveGame.h"
#include "Core/MeridianGameplayTags.h"
#include "Core/MeridianIds.h"
#include "Game/MeridianControls.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/Crc.h"
#include "Serialization/MemoryReader.h"
#include "Serialization/MemoryWriter.h"
#include "UObject/Package.h"
#include "UObject/UnrealType.h"

namespace
{
	bool InUnitRange(float Value)
	{
		return Value >= 0.0f && Value <= 1.0f;
	}
}

namespace MeridianSave
{
	bool IsValidProfileId(const FString& ProfileId)
	{
		if (ProfileId.IsEmpty() || ProfileId.Len() > 32)
		{
			return false;
		}
		for (const TCHAR Ch : ProfileId)
		{
			if (!FChar::IsAlnum(Ch) && Ch != TEXT('_'))
			{
				return false;
			}
		}
		return true;
	}

	FString GetPrimarySlotName(const FString& ProfileId)
	{
		return FString::Printf(TEXT("Meridian_%s"), *ProfileId);
	}

	FString GetBackupSlotName(const FString& ProfileId)
	{
		return FString::Printf(TEXT("Meridian_%s_Backup"), *ProfileId);
	}

	FMeridianSaveData MakeNewProfile(const FString& ProfileId)
	{
		FMeridianSaveData Data;
		Data.SchemaVersion = CurrentSchemaVersion;
		Data.ProfileId = ProfileId;
		Data.Player.CurrentWorldId = MeridianTags::World_W00_Meridian;
		Data.Player.ArrivalPointId = MeridianTags::Arrival_Hub_Main;
		Data.WorldProgress.UnlockedWorldIds.AddTag(MeridianTags::World_W00_Meridian);
		Data.WorldProgress.UnlockedWorldIds.AddTag(MeridianTags::World_W01_Echoes);
		return Data;
	}

	FMeridianResult Validate(const FMeridianSaveData& Data)
	{
		TArray<FString> Issues;

		if (Data.SchemaVersion != CurrentSchemaVersion)
		{
			Issues.Add(FString::Printf(TEXT("schema version %d is not current (%d)"), Data.SchemaVersion, CurrentSchemaVersion));
		}
		if (!IsValidProfileId(Data.ProfileId))
		{
			Issues.Add(FString::Printf(TEXT("invalid profile ID '%s'"), *Data.ProfileId));
		}

		const FMeridianPlayerData& Player = Data.Player;
		if (!Player.CurrentWorldId.IsValid())
		{
			Issues.Add(TEXT("current world ID is not set"));
		}
		else if (!Data.WorldProgress.UnlockedWorldIds.HasTagExact(Player.CurrentWorldId))
		{
			Issues.Add(FString::Printf(TEXT("current world %s is not unlocked"), *Player.CurrentWorldId.ToString()));
		}
		if (!Player.ArrivalPointId.IsValid())
		{
			Issues.Add(TEXT("arrival point ID is not set"));
		}
		if (!InUnitRange(Player.HealthFraction))
		{
			Issues.Add(TEXT("health fraction outside 0-1"));
		}

		const FMeridianResult Carried = MeridianInventory::Validate(Player.Inventory.Carried);
		if (!Carried.IsOk())
		{
			Issues.Add(TEXT("carried inventory: ") + Carried.Detail);
		}
		const FMeridianResult Stored = MeridianInventory::Validate(Player.Inventory.Stored);
		if (!Stored.IsOk())
		{
			Issues.Add(TEXT("stored inventory: ") + Stored.Detail);
		}

		const FMeridianResult State = Data.WorldProgress.WorldState.ValidateAgainst(FMeridianWorldStateRegistry::Project());
		if (!State.IsOk())
		{
			Issues.Add(TEXT("world state: ") + State.Detail);
		}
		if (const FMeridianResult Controls = MeridianControls::Validate(Data.Settings.Controls); !Controls.IsOk())
		{
			Issues.Add(TEXT("controls: ") + Controls.Detail);
		}
		if (static_cast<uint8>(Data.Settings.Accessibility.TimingAssist) > static_cast<uint8>(EMeridianTimingAssist::Untimed))
		{
			Issues.Add(TEXT("timing assist outside its range"));
		}

		for (const TPair<FName, FMeridianQuestRecord>& Quest : Data.WorldProgress.QuestLog.Quests)
		{
			if (Quest.Value.State == EMeridianQuestState::NotStarted || Quest.Value.StageIndex < 0)
			{
				Issues.Add(FString::Printf(TEXT("quest %s has an invalid record"), *Quest.Key.ToString()));
			}
		}

		// Stable-ID lists: correct namespace, no duplicates.
		auto CheckIdList = [&Issues](const TArray<FName>& Ids, const TCHAR* Prefix, const TCHAR* What)
		{
			TSet<FName> Seen;
			for (const FName Id : Ids)
			{
				bool bDuplicate = false;
				Seen.Add(Id, &bDuplicate);
				if (!MeridianIds::IsValidNamespacedId(Id, Prefix) || bDuplicate)
				{
					Issues.Add(FString::Printf(TEXT("%s: invalid or duplicate ID '%s'"), What, *Id.ToString()));
				}
			}
		};
		CheckIdList(Data.Hub.UnlockedRoomIds, TEXT("Hub"), TEXT("hub rooms"));
		CheckIdList(Data.Journal.EvidenceIds, TEXT("Evidence"), TEXT("journal evidence"));

		for (const TPair<FName, FName>& Flag : Data.Narrative.ChoiceFlags)
		{
			if (!MeridianIds::IsValidNamespacedId(Flag.Key, TEXT("Choice")) || !MeridianIds::IsValidLocalId(Flag.Value))
			{
				Issues.Add(FString::Printf(TEXT("choice flag '%s' = '%s' is invalid"), *Flag.Key.ToString(), *Flag.Value.ToString()));
			}
		}
		for (const TPair<FName, int32>& Relationship : Data.Narrative.RelationshipStates)
		{
			if (!MeridianIds::IsValidNamespacedId(Relationship.Key, TEXT("Character")))
			{
				Issues.Add(FString::Printf(TEXT("relationship key '%s' is not a Character.* ID"), *Relationship.Key.ToString()));
			}
		}

		const FMeridianAudioSettings& Audio = Data.Settings.Audio;
		for (const float Volume : { Audio.MasterVolume, Audio.MusicVolume, Audio.AmbienceVolume, Audio.SfxVolume,
			Audio.UiVolume, Audio.DialogueVolume, Audio.VehicleVolume, Audio.CreatureVolume })
		{
			if (!InUnitRange(Volume))
			{
				Issues.Add(TEXT("an audio volume is outside 0-1"));
				break;
			}
		}

		const FMeridianAccessibilitySettings& Access = Data.Settings.Accessibility;
		if (!InUnitRange(Access.SubtitleBackgroundOpacity))
		{
			Issues.Add(TEXT("subtitle background opacity outside 0-1"));
		}
		if (Access.TextScale < 0.5f || Access.TextScale > 2.0f)
		{
			Issues.Add(TEXT("text scale outside 0.5-2.0"));
		}

		if (Issues.Num() > 0)
		{
			return FMeridianResult::Fail(EMeridianReason::SaveValidationFailed, FString::Join(Issues, TEXT("; ")));
		}
		return FMeridianResult::Ok();
	}

	FMeridianResult Migrate(FMeridianSaveData& Data)
	{
		if (Data.SchemaVersion > CurrentSchemaVersion)
		{
			return FMeridianResult::Fail(EMeridianReason::SaveUnsupportedVersion,
				FString::Printf(TEXT("save schema %d is newer than this build (%d)"), Data.SchemaVersion, CurrentSchemaVersion));
		}
		if (Data.SchemaVersion < 1)
		{
			return FMeridianResult::Fail(EMeridianReason::SaveUnsupportedVersion,
				FString::Printf(TEXT("save schema %d is not a known version"), Data.SchemaVersion));
		}

		if (Data.SchemaVersion == 1)
		{
			// v1 = the handoff design sketch (ProjectBrief/TECHNICAL/Schemas/SaveGameSchema.json). It had
			// master/music/sfx/dialogue volumes, subtitles on/size, camera shake and reduced flashes.
			// v2 adds: Meridian storage, quest stage/objective log, journal, ambience/UI/vehicle/creature
			// volumes and the remaining accessibility options. Fields v1 did not have are reset to defaults.
			const FMeridianSaveData Defaults;
			Data.Player.Inventory.Stored.Reset();
			Data.WorldProgress.QuestLog = Defaults.WorldProgress.QuestLog;
			Data.Journal = Defaults.Journal;

			FMeridianAudioSettings& Audio = Data.Settings.Audio;
			Audio.AmbienceVolume = Defaults.Settings.Audio.AmbienceVolume;
			Audio.UiVolume = Defaults.Settings.Audio.UiVolume;
			Audio.VehicleVolume = Defaults.Settings.Audio.VehicleVolume;
			Audio.CreatureVolume = Defaults.Settings.Audio.CreatureVolume;

			FMeridianAccessibilitySettings& Access = Data.Settings.Accessibility;
			const FMeridianAccessibilitySettings& AccessDefaults = Defaults.Settings.Accessibility;
			Access.SubtitleBackgroundOpacity = AccessDefaults.SubtitleBackgroundOpacity;
			Access.bSubtitleSpeakerLabels = AccessDefaults.bSubtitleSpeakerLabels;
			Access.TextScale = AccessDefaults.TextScale;
			Access.bMotionBlur = AccessDefaults.bMotionBlur;
			Access.InteractHoldMode = AccessDefaults.InteractHoldMode;
			Access.bHouseReducedIntensity = AccessDefaults.bHouseReducedIntensity;

			Data.SchemaVersion = 2;
		}

		if (Data.SchemaVersion == 2)
		{
			// v3 adds remapped controls, colour vision and the high-contrast HUD. v2 had none of them: defaults.
			const FMeridianSaveData Defaults;
			Data.Settings.Controls = Defaults.Settings.Controls;
			Data.Settings.Accessibility.ColourVision = Defaults.Settings.Accessibility.ColourVision;
			Data.Settings.Accessibility.bHighContrastHud = Defaults.Settings.Accessibility.bHighContrastHud;
			Data.SchemaVersion = 3;
		}

		if (Data.SchemaVersion == 3)
		{
			// v4 adds vehicle assist, timing assist and instant gravity turns. v3 had none of them: defaults.
			const FMeridianAccessibilitySettings Defaults;
			FMeridianAccessibilitySettings& Access = Data.Settings.Accessibility;
			Access.bVehicleAssist = Defaults.bVehicleAssist;
			Access.TimingAssist = Defaults.TimingAssist;
			Access.bInstantGravityTurns = Defaults.bInstantGravityTurns;
			Data.SchemaVersion = 4;
		}

		// Future steps go here: if (Data.SchemaVersion == 4) { ...; Data.SchemaVersion = 5; }
		check(Data.SchemaVersion == CurrentSchemaVersion);
		return FMeridianResult::Ok();
	}

	FMeridianResult Encode(const FMeridianSaveData& Data, TArray<uint8>& OutBytes)
	{
		OutBytes.Reset();

		const FMeridianResult Valid = Validate(Data);
		if (!Valid.IsOk())
		{
			return Valid;
		}

		UMeridianSaveGame* SaveObject = NewObject<UMeridianSaveGame>(GetTransientPackage());
		SaveObject->Data = Data;

		TArray<uint8> Payload;
		if (!UGameplayStatics::SaveGameToMemory(SaveObject, Payload) || Payload.Num() == 0)
		{
			return FMeridianResult::Fail(EMeridianReason::SaveSerializeFailed, TEXT("SaveGameToMemory failed"));
		}

		uint32 Magic = EnvelopeMagic;
		uint32 Version = EnvelopeVersion;
		int32 Schema = Data.SchemaVersion;
		uint32 PayloadSize = static_cast<uint32>(Payload.Num());
		uint32 PayloadCrc = FCrc::MemCrc32(Payload.GetData(), Payload.Num());

		FMemoryWriter Writer(OutBytes);
		Writer << Magic << Version << Schema << PayloadSize << PayloadCrc;
		check(OutBytes.Num() == EnvelopeHeaderSize);
		OutBytes.Append(Payload);
		return FMeridianResult::Ok();
	}

	FMeridianResult Decode(const TArray<uint8>& Bytes, FMeridianSaveData& OutData)
	{
		if (Bytes.Num() < EnvelopeHeaderSize)
		{
			return FMeridianResult::Fail(EMeridianReason::SaveCorrupt,
				FString::Printf(TEXT("file is %d bytes; header needs %d"), Bytes.Num(), EnvelopeHeaderSize));
		}

		uint32 Magic = 0;
		uint32 Version = 0;
		int32 Schema = 0;
		uint32 PayloadSize = 0;
		uint32 PayloadCrc = 0;
		FMemoryReader Reader(Bytes, /*bIsPersistent*/ true);
		Reader << Magic << Version << Schema << PayloadSize << PayloadCrc;

		if (Magic != EnvelopeMagic)
		{
			return FMeridianResult::Fail(EMeridianReason::SaveCorrupt, TEXT("bad magic (not a Meridian save)"));
		}
		if (Version != EnvelopeVersion)
		{
			return FMeridianResult::Fail(EMeridianReason::SaveUnsupportedVersion,
				FString::Printf(TEXT("envelope version %u is not supported"), Version));
		}
		if (Schema > CurrentSchemaVersion)
		{
			return FMeridianResult::Fail(EMeridianReason::SaveUnsupportedVersion,
				FString::Printf(TEXT("save schema %d is newer than this build (%d)"), Schema, CurrentSchemaVersion));
		}
		if (static_cast<int64>(PayloadSize) != static_cast<int64>(Bytes.Num()) - EnvelopeHeaderSize)
		{
			return FMeridianResult::Fail(EMeridianReason::SaveCorrupt,
				FString::Printf(TEXT("payload size mismatch (header %u, actual %d)"), PayloadSize, Bytes.Num() - EnvelopeHeaderSize));
		}

		const uint8* Payload = Bytes.GetData() + EnvelopeHeaderSize;
		if (FCrc::MemCrc32(Payload, static_cast<int32>(PayloadSize)) != PayloadCrc)
		{
			return FMeridianResult::Fail(EMeridianReason::SaveCorrupt, TEXT("payload checksum mismatch"));
		}

		const TArray<uint8> PayloadBytes(Payload, static_cast<int32>(PayloadSize));
		const UMeridianSaveGame* Loaded = Cast<UMeridianSaveGame>(UGameplayStatics::LoadGameFromMemory(PayloadBytes));
		if (!Loaded)
		{
			return FMeridianResult::Fail(EMeridianReason::SaveCorrupt, TEXT("payload did not deserialize to UMeridianSaveGame"));
		}

		FMeridianSaveData Data = Loaded->Data;
		FMeridianResult Result = Migrate(Data);
		if (!Result.IsOk())
		{
			return Result;
		}
		Result = Validate(Data);
		if (!Result.IsOk())
		{
			return Result;
		}

		OutData = MoveTemp(Data);
		return FMeridianResult::Ok();
	}

	FMeridianResult DecodeWithFallback(const TArray<uint8>* Primary, const TArray<uint8>* Backup,
		FMeridianSaveData& OutData, bool& bOutUsedBackup)
	{
		bOutUsedBackup = false;
		if (!Primary && !Backup)
		{
			return FMeridianResult::Fail(EMeridianReason::SaveNotFound, TEXT("no primary or backup save"));
		}

		FMeridianResult PrimaryResult = FMeridianResult::Fail(EMeridianReason::SaveNotFound, TEXT("primary missing"));
		if (Primary)
		{
			PrimaryResult = Decode(*Primary, OutData);
			if (PrimaryResult.IsOk())
			{
				return PrimaryResult;
			}
		}

		if (Backup)
		{
			const FMeridianResult BackupResult = Decode(*Backup, OutData);
			if (BackupResult.IsOk())
			{
				bOutUsedBackup = true;
				return FMeridianResult::Ok();
			}
			// A newer-version save must not be reported as corrupt; prefer the most specific reason.
			const EMeridianReason Reason = PrimaryResult.Reason == EMeridianReason::SaveUnsupportedVersion
				? EMeridianReason::SaveUnsupportedVersion : EMeridianReason::SaveCorrupt;
			return FMeridianResult::Fail(Reason,
				FString::Printf(TEXT("primary: %s | backup: %s"), *PrimaryResult.ToString(), *BackupResult.ToString()));
		}

		return PrimaryResult;
	}

	bool AreEquivalent(const FMeridianSaveData& A, const FMeridianSaveData& B)
	{
		return FMeridianSaveData::StaticStruct()->CompareScriptStruct(&A, &B, PPF_None);
	}
}
