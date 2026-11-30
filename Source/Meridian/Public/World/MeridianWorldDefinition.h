#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameplayTagContainer.h"
#include "Core/MeridianResult.h"
#include "MeridianWorldDefinition.generated.h"

/**
 * Data definition of one world (or the hub). Maps a stable world ID to a soft map reference,
 * so travel never depends on level-name strings (ProjectBrief/TECHNICAL/00_Architecture.md).
 */
UCLASS(BlueprintType)
class MERIDIAN_API UMeridianWorldDefinition : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	/** Asset Manager type name (Config/DefaultGame.ini, AssetManagerSettings). */
	static const FPrimaryAssetType PrimaryAssetType;

	/** Stable world ID, e.g. World.W01.Echoes. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "World", meta = (Categories = "World"))
	FGameplayTag WorldId;

	/** 0 = The Meridian hub, 1-8 = chapters. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "World", meta = (ClampMin = "0", ClampMax = "8"))
	int32 ChapterNumber = 0;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "World")
	FText DisplayName;

	/** Destination map, loaded only when travelling (never load all worlds at once). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "World")
	TSoftObjectPtr<UWorld> Map;

	/** Arrival point used when a travel request does not name one. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "World", meta = (Categories = "Arrival"))
	FGameplayTag DefaultArrivalPointId;

	/** One sentence shown on a locked gate ("Locked gates explain the requirement in a sentence"). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "World")
	FText LockedExplanation;

	/** Checks required fields; returns InvalidArgument with every problem listed in Detail. */
	FMeridianResult Validate() const;

	virtual FPrimaryAssetId GetPrimaryAssetId() const override;

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(class FDataValidationContext& Context) const override;
#endif
};
