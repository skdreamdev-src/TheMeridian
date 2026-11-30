#include "World/MeridianWorldDefinition.h"

#if WITH_EDITOR
#include "Misc/DataValidation.h"
#endif

const FPrimaryAssetType UMeridianWorldDefinition::PrimaryAssetType(FName(TEXT("MeridianWorld")));

FMeridianResult UMeridianWorldDefinition::Validate() const
{
	TArray<FString> Issues;

	if (!WorldId.IsValid() || !WorldId.ToString().StartsWith(TEXT("World.")))
	{
		Issues.Add(TEXT("WorldId must be a valid World.* tag"));
	}
	if (ChapterNumber < 0 || ChapterNumber > 8)
	{
		Issues.Add(FString::Printf(TEXT("ChapterNumber %d is outside 0-8"), ChapterNumber));
	}
	if (DisplayName.IsEmpty())
	{
		Issues.Add(TEXT("DisplayName is empty"));
	}
	if (Map.IsNull())
	{
		Issues.Add(TEXT("Map soft reference is not set"));
	}
	if (!DefaultArrivalPointId.IsValid() || !DefaultArrivalPointId.ToString().StartsWith(TEXT("Arrival.")))
	{
		Issues.Add(TEXT("DefaultArrivalPointId must be a valid Arrival.* tag"));
	}
	if (ChapterNumber > 0 && LockedExplanation.IsEmpty())
	{
		Issues.Add(TEXT("LockedExplanation is required for chapter worlds"));
	}

	if (Issues.Num() > 0)
	{
		return FMeridianResult::Fail(EMeridianReason::InvalidArgument,
			FString::Printf(TEXT("%s: %s"), *GetName(), *FString::Join(Issues, TEXT("; "))));
	}
	return FMeridianResult::Ok();
}

FPrimaryAssetId UMeridianWorldDefinition::GetPrimaryAssetId() const
{
	return FPrimaryAssetId(PrimaryAssetType, GetFName());
}

#if WITH_EDITOR
EDataValidationResult UMeridianWorldDefinition::IsDataValid(FDataValidationContext& Context) const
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
