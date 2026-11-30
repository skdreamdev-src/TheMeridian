#pragma once

#include "CoreMinimal.h"
#include "Core/MeridianResult.h"
#include "Save/MeridianSaveTypes.h"

/**
 * Save encoding, validation and migration. Pure functions (no slot IO) so every rule is unit-tested.
 *
 * File layout (all little-endian uint32 unless noted):
 *   Magic 'MRDN' | EnvelopeVersion | SchemaVersion (int32) | PayloadSize | PayloadCrc32 | Payload
 * Payload = UGameplayStatics::SaveGameToMemory(UMeridianSaveGame). The CRC detects truncated or
 * corrupted files before any deserialization is attempted.
 */
namespace MeridianSave
{
	inline constexpr uint32 EnvelopeMagic = 0x4E44524Du; // "MRDN"
	inline constexpr uint32 EnvelopeVersion = 1;
	inline constexpr int32 EnvelopeHeaderSize = 20;

	/** 1-32 chars of [A-Za-z0-9_]. Used in slot (file) names. */
	MERIDIAN_API bool IsValidProfileId(const FString& ProfileId);
	MERIDIAN_API FString GetPrimarySlotName(const FString& ProfileId);
	MERIDIAN_API FString GetBackupSlotName(const FString& ProfileId);

	/** New game: starts at The Meridian arrival concourse with the hub and World 1 unlocked. */
	MERIDIAN_API FMeridianSaveData MakeNewProfile(const FString& ProfileId);

	/** Structural validation of a current-version save. Lists every problem found. */
	MERIDIAN_API FMeridianResult Validate(const FMeridianSaveData& Data);

	/** Upgrades older schema versions in place; rejects versions newer than this build. */
	MERIDIAN_API FMeridianResult Migrate(FMeridianSaveData& Data);

	/** Validates, then serializes into the envelope. Invalid data is never written. */
	MERIDIAN_API FMeridianResult Encode(const FMeridianSaveData& Data, TArray<uint8>& OutBytes);

	/** Envelope + CRC check, deserialize, migrate, validate. */
	MERIDIAN_API FMeridianResult Decode(const TArray<uint8>& Bytes, FMeridianSaveData& OutData);

	/**
	 * Fallback rule for an interrupted/corrupted save: use the primary if it decodes, otherwise the
	 * backup (last known-good). Either pointer may be null when that slot does not exist.
	 */
	MERIDIAN_API FMeridianResult DecodeWithFallback(const TArray<uint8>* Primary, const TArray<uint8>* Backup,
		FMeridianSaveData& OutData, bool& bOutUsedBackup);

	/** Deep property-by-property equality (used by persistence tests). */
	MERIDIAN_API bool AreEquivalent(const FMeridianSaveData& A, const FMeridianSaveData& B);
}
