#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "InputCoreTypes.h"
#include "Inventory/MeridianInventoryTypes.h"
#include "Quest/MeridianQuestTypes.h"
#include "World/MeridianWorldStateTypes.h"
#include "MeridianSaveTypes.generated.h"

/**
 * Save schema v2. Documented in Docs/SAVE_SCHEMA.md; any change to these structs needs a schema
 * version bump, a migration step in MeridianSave::Migrate and a test.
 */
namespace MeridianSave
{
	inline constexpr int32 CurrentSchemaVersion = 4;
}

UENUM(BlueprintType)
enum class EMeridianSubtitleSize : uint8
{
	Small,
	Medium,
	Large,
	ExtraLarge
};

UENUM(BlueprintType)
enum class EMeridianInputHoldMode : uint8
{
	Hold,
	Toggle
};

/** HUD colour sets for common colour-vision differences (v3). */
UENUM(BlueprintType)
enum class EMeridianColourVision : uint8
{
	Standard,
	RedGreen UMETA(DisplayName = "Red-green"),
	BlueYellow UMETA(DisplayName = "Blue-yellow")
};

/** How timed challenges are timed (v4). The reward is the same in every mode. */
UENUM(BlueprintType)
enum class EMeridianTimingAssist : uint8
{
	Standard,
	Relaxed UMETA(DisplayName = "Relaxed (+50% time)"),
	Untimed
};

USTRUCT(BlueprintType)
struct MERIDIAN_API FMeridianInventoryData
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Save")
	TArray<FMeridianItemStack> Carried;

	/** Items kept at The Meridian ("do not silently remove items at a portal; preserve them in storage"). */
	UPROPERTY(BlueprintReadOnly, Category = "Save")
	TArray<FMeridianItemStack> Stored;
};

USTRUCT(BlueprintType)
struct MERIDIAN_API FMeridianPlayerData
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Save")
	FGameplayTag CurrentWorldId;

	UPROPERTY(BlueprintReadOnly, Category = "Save")
	FGameplayTag ArrivalPointId;

	UPROPERTY(BlueprintReadOnly, Category = "Save")
	FGameplayTagContainer UnlockedAbilities;

	UPROPERTY(BlueprintReadOnly, Category = "Save")
	FMeridianInventoryData Inventory;

	/** Loadout slot ID -> item ID. */
	UPROPERTY(BlueprintReadOnly, Category = "Save")
	TMap<FName, FName> EquipmentSlots;

	UPROPERTY(BlueprintReadOnly, Category = "Save")
	float HealthFraction = 1.0f;
};

USTRUCT(BlueprintType)
struct MERIDIAN_API FMeridianWorldProgressData
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Save")
	FGameplayTagContainer UnlockedWorldIds;

	UPROPERTY(BlueprintReadOnly, Category = "Save")
	FMeridianWorldStateStore WorldState;

	UPROPERTY(BlueprintReadOnly, Category = "Save")
	TArray<FName> DiscoveredPointIds;

	UPROPERTY(BlueprintReadOnly, Category = "Save")
	FMeridianQuestLog QuestLog;

	UPROPERTY(BlueprintReadOnly, Category = "Save")
	FName TrackedQuestId;
};

USTRUCT(BlueprintType)
struct MERIDIAN_API FMeridianHubData
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Save")
	TArray<FName> UnlockedRoomIds;

	UPROPERTY(BlueprintReadOnly, Category = "Save")
	TArray<FName> InstalledModuleIds;

	UPROPERTY(BlueprintReadOnly, Category = "Save")
	TArray<FName> DisplayedArtifactIds;
};

USTRUCT(BlueprintType)
struct MERIDIAN_API FMeridianTrainData
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Save")
	bool bUnlocked = false;

	UPROPERTY(BlueprintReadOnly, Category = "Save")
	TArray<FName> InstalledCarriageIds;

	UPROPERTY(BlueprintReadOnly, Category = "Save")
	TMap<FName, int32> Resources;

	UPROPERTY(BlueprintReadOnly, Category = "Save")
	TMap<FName, FName> PassengerStates;
};

USTRUCT(BlueprintType)
struct MERIDIAN_API FMeridianNarrativeData
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Save")
	TMap<FName, FName> ChoiceFlags;

	UPROPERTY(BlueprintReadOnly, Category = "Save")
	TMap<FName, int32> RelationshipStates;
};

USTRUCT(BlueprintType)
struct MERIDIAN_API FMeridianJournalData
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Save")
	TArray<FName> EvidenceIds;

	/** Species/subject ID -> confidence 0-100 (Field Ecology / Field Study dossiers). */
	UPROPERTY(BlueprintReadOnly, Category = "Save")
	TMap<FName, int32> DossierConfidence;
};

/** One slider per bus (ProjectBrief/DESIGN/Audio/Audio_Scene_and_Adaptive_Music_Design.md). Range 0-1. */
USTRUCT(BlueprintType)
struct MERIDIAN_API FMeridianAudioSettings
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, Category = "Save") float MasterVolume = 1.0f;
	UPROPERTY(BlueprintReadWrite, Category = "Save") float MusicVolume = 0.8f;
	UPROPERTY(BlueprintReadWrite, Category = "Save") float AmbienceVolume = 1.0f;
	UPROPERTY(BlueprintReadWrite, Category = "Save") float SfxVolume = 1.0f;
	UPROPERTY(BlueprintReadWrite, Category = "Save") float UiVolume = 1.0f;
	UPROPERTY(BlueprintReadWrite, Category = "Save") float DialogueVolume = 1.0f;
	UPROPERTY(BlueprintReadWrite, Category = "Save") float VehicleVolume = 1.0f;
	UPROPERTY(BlueprintReadWrite, Category = "Save") float CreatureVolume = 1.0f;
};

/** ProjectBrief/DESIGN/04_UI_UX.md accessibility list, plus House reduced-intensity mode. */
USTRUCT(BlueprintType)
struct MERIDIAN_API FMeridianAccessibilitySettings
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, Category = "Save") bool bSubtitlesEnabled = true;
	UPROPERTY(BlueprintReadWrite, Category = "Save") EMeridianSubtitleSize SubtitleSize = EMeridianSubtitleSize::Medium;
	UPROPERTY(BlueprintReadWrite, Category = "Save") float SubtitleBackgroundOpacity = 0.6f;
	UPROPERTY(BlueprintReadWrite, Category = "Save") bool bSubtitleSpeakerLabels = true;
	UPROPERTY(BlueprintReadWrite, Category = "Save") float TextScale = 1.0f;
	UPROPERTY(BlueprintReadWrite, Category = "Save") bool bCameraShake = true;
	UPROPERTY(BlueprintReadWrite, Category = "Save") bool bMotionBlur = true;
	UPROPERTY(BlueprintReadWrite, Category = "Save") bool bReducedFlashes = false;
	UPROPERTY(BlueprintReadWrite, Category = "Save") EMeridianInputHoldMode InteractHoldMode = EMeridianInputHoldMode::Hold;
	UPROPERTY(BlueprintReadWrite, Category = "Save") bool bHouseReducedIntensity = false;
	/** HUD signal colours for common colour-vision differences (v3). Text labels always accompany colours. */
	UPROPERTY(BlueprintReadWrite, Category = "Save") EMeridianColourVision ColourVision = EMeridianColourVision::Standard;
	/** Dark plates behind HUD text (v3). */
	UPROPERTY(BlueprintReadWrite, Category = "Save") bool bHighContrastHud = false;
	/** Vehicle assist (v4): the submersible and the train drive themselves; the player watches. */
	UPROPERTY(BlueprintReadWrite, Category = "Save") bool bVehicleAssist = false;
	/** Timed challenges (v4): standard, relaxed (+50% time) or untimed. */
	UPROPERTY(BlueprintReadWrite, Category = "Save") EMeridianTimingAssist TimingAssist = EMeridianTimingAssist::Standard;
	/** Gravity turns cut to the new orientation instead of rolling the camera (v4). */
	UPROPERTY(BlueprintReadWrite, Category = "Save") bool bInstantGravityTurns = false;
};

/** Remapped controls (v3): slot ID (MeridianControls::Slots) -> key. A slot that is not listed uses its default key. */
USTRUCT(BlueprintType)
struct MERIDIAN_API FMeridianControlSettings
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, Category = "Save")
	TMap<FName, FKey> KeyBindings;
};

USTRUCT(BlueprintType)
struct MERIDIAN_API FMeridianSettingsData
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, Category = "Save")
	FMeridianAudioSettings Audio;

	UPROPERTY(BlueprintReadWrite, Category = "Save")
	FMeridianAccessibilitySettings Accessibility;

	UPROPERTY(BlueprintReadWrite, Category = "Save")
	FMeridianControlSettings Controls;
};

/** Root of one profile save. */
USTRUCT(BlueprintType)
struct MERIDIAN_API FMeridianSaveData
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Save")
	int32 SchemaVersion = MeridianSave::CurrentSchemaVersion;

	UPROPERTY(BlueprintReadOnly, Category = "Save")
	FString ProfileId;

	UPROPERTY(BlueprintReadOnly, Category = "Save")
	FDateTime LastSavedUtc;

	UPROPERTY(BlueprintReadOnly, Category = "Save")
	FMeridianPlayerData Player;

	UPROPERTY(BlueprintReadOnly, Category = "Save")
	FMeridianWorldProgressData WorldProgress;

	UPROPERTY(BlueprintReadOnly, Category = "Save")
	FMeridianHubData Hub;

	UPROPERTY(BlueprintReadOnly, Category = "Save")
	FMeridianTrainData Train;

	UPROPERTY(BlueprintReadOnly, Category = "Save")
	FMeridianNarrativeData Narrative;

	UPROPERTY(BlueprintReadOnly, Category = "Save")
	FMeridianJournalData Journal;

	UPROPERTY(BlueprintReadOnly, Category = "Save")
	FMeridianSettingsData Settings;
};
