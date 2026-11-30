#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Core/MeridianResult.h"
#include "MeridianItemDefinition.generated.h"

/** Functional item categories (ProjectBrief/DESIGN/02_Core_Gameplay_Systems.md §3). */
UENUM(BlueprintType)
enum class EMeridianItemCategory : uint8
{
	QuestEvidence,
	Tool,
	CraftingResource,
	Consumable,
	KeyCredential,
	ResearchSample,
	WorldEquipment
};

/** Data definition of one item type. */
UCLASS(BlueprintType)
class MERIDIAN_API UMeridianItemDefinition : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	static const FPrimaryAssetType PrimaryAssetType;

	/** Stable ID, e.g. Item.AnchorFragment.W01. Written into saves. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Item")
	FName ItemId;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Item")
	FText DisplayName;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Item", meta = (MultiLine = "true"))
	FText Description;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Item")
	EMeridianItemCategory Category = EMeridianItemCategory::QuestEvidence;

	/** Maximum carried quantity. Meridian storage is unlimited. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Item", meta = (ClampMin = "1"))
	int32 MaxStack = 1;

	FMeridianResult Validate() const;

	virtual FPrimaryAssetId GetPrimaryAssetId() const override;

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(class FDataValidationContext& Context) const override;
#endif
};
