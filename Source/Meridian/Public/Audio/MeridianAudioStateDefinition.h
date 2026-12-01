#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameplayTagContainer.h"
#include "Core/MeridianResult.h"
#include "MeridianAudioStateDefinition.generated.h"

class USoundBase;
class UReverbEffect;

/** Category buses, one player slider each (ProjectBrief/TECHNICAL/04_Audio_Implementation.md). Master scales all. */
UENUM(BlueprintType)
enum class EMeridianAudioBus : uint8
{
	Music,
	Ambience,
	Sfx,
	Ui,
	Dialogue,
	Vehicle,
	Creature
};

/** One looping layer of a world audio state (an ambience bed, a music stem, ...). */
USTRUCT(BlueprintType)
struct MERIDIAN_API FMeridianAudioLayerDef
{
	GENERATED_BODY()

	/**
	 * Unique within the state. A layer with the same LayerId and Sound in the next state keeps playing
	 * across the transition (it only changes volume), so shared beds never restart.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Audio")
	FName LayerId;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Audio")
	EMeridianAudioBus Bus = EMeridianAudioBus::Ambience;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Audio")
	TSoftObjectPtr<USoundBase> Sound;

	/** Layer volume before the player's bus sliders, 0-1. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Audio", meta = (ClampMin = "0", ClampMax = "1"))
	float Volume = 1.0f;
};

/**
 * Data-driven audio state of a world or area (04_Audio_Implementation.md, "World audio state").
 * Transition behaviour is FMeridianAudioCrossfader (MeridianAudioMix.h).
 */
UCLASS(BlueprintType)
class MERIDIAN_API UMeridianAudioStateDefinition : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	static const FPrimaryAssetType PrimaryAssetType;

	/** Stable ID, e.g. Audio.W01.CanopyApproach. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Audio")
	FName AudioStateId;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Audio", meta = (Categories = "World"))
	FGameplayTag WorldId;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Audio")
	TArray<FMeridianAudioLayerDef> Layers;

	/** The state a world starts in when entered. False for variants (alert, areas) that something else selects. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Audio")
	bool bWorldDefault = true;

	/** Variant played while security is alerted (adds a tension layer); none = no change on detection. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Audio")
	FName AlertStateId;

	/** Time for this state's layers to fade in when it becomes active. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Transition", meta = (ClampMin = "0", ClampMax = "30"))
	float FadeInSeconds = 2.0f;

	/** Time for this state's layers to fade out when another state replaces it. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Transition", meta = (ClampMin = "0", ClampMax = "30"))
	float FadeOutSeconds = 2.0f;

	/** Low-pass cutoff for filtered spaces (e.g. underwater); 0 = no filter. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Space", meta = (ClampMin = "0"))
	float LowPassCutoffHz = 0.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Space")
	TSoftObjectPtr<UReverbEffect> Reverb;

	FMeridianResult Validate() const;

	virtual FPrimaryAssetId GetPrimaryAssetId() const override;

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(class FDataValidationContext& Context) const override;
#endif
};
