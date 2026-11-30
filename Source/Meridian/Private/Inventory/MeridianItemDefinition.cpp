#include "Inventory/MeridianItemDefinition.h"
#include "Core/MeridianIds.h"

#if WITH_EDITOR
#include "Misc/DataValidation.h"
#endif

const FPrimaryAssetType UMeridianItemDefinition::PrimaryAssetType(FName(TEXT("MeridianItem")));

FMeridianResult UMeridianItemDefinition::Validate() const
{
	TArray<FString> Issues;
	if (!MeridianIds::IsValidNamespacedId(ItemId, TEXT("Item")))
	{
		Issues.Add(FString::Printf(TEXT("ItemId '%s' is not a valid Item.* ID"), *ItemId.ToString()));
	}
	if (DisplayName.IsEmpty())
	{
		Issues.Add(TEXT("DisplayName is empty"));
	}
	if (MaxStack < 1)
	{
		Issues.Add(TEXT("MaxStack must be at least 1"));
	}

	if (Issues.Num() > 0)
	{
		return FMeridianResult::Fail(EMeridianReason::InvalidArgument,
			FString::Printf(TEXT("%s: %s"), *GetName(), *FString::Join(Issues, TEXT("; "))));
	}
	return FMeridianResult::Ok();
}

FPrimaryAssetId UMeridianItemDefinition::GetPrimaryAssetId() const
{
	return FPrimaryAssetId(PrimaryAssetType, GetFName());
}

#if WITH_EDITOR
EDataValidationResult UMeridianItemDefinition::IsDataValid(FDataValidationContext& Context) const
{
	const EDataValidationResult SuperResult = Super::IsDataValid(Context);
	const FMeridianResult Check = Validate();
	if (!Check.IsOk())
	{
		Context.AddError(FText::FromString(Check.Detail));
		return EDataValidationResult::Invalid;
	}
	return SuperResult == EDataValidationResult::Invalid ? EDataValidationResult::Invalid : EDataValidationResult::Valid;
}
#endif
