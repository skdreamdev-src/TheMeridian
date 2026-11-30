#include "Ability/MeridianAbilityDefinition.h"
#include "Core/MeridianGameplayTags.h"

#if WITH_EDITOR
#include "Misc/DataValidation.h"
#endif

const FPrimaryAssetType UMeridianAbilityDefinition::PrimaryAssetType(FName(TEXT("MeridianAbility")));

FMeridianResult UMeridianAbilityDefinition::Validate() const
{
	TArray<FString> Issues;

	if (!MeridianTags::GetAllAbilityIds().Contains(AbilityId))
	{
		Issues.Add(FString::Printf(TEXT("AbilityId '%s' is not one of the eight signature ability IDs"), *AbilityId.ToString()));
	}
	if (!MeridianTags::GetAllWorldIds().Contains(HomeWorldId))
	{
		Issues.Add(FString::Printf(TEXT("HomeWorldId '%s' is not a known world"), *HomeWorldId.ToString()));
	}
	if (DisplayName.IsEmpty())
	{
		Issues.Add(TEXT("DisplayName is empty"));
	}
	if (Activation == EMeridianAbilityActivation::Timed && ActiveDurationSeconds <= 0.0f)
	{
		Issues.Add(TEXT("Timed ability needs ActiveDurationSeconds > 0"));
	}
	if (CooldownSeconds < 0.0f || ChargeRechargeSeconds < 0.0f || ActiveDurationSeconds < 0.0f)
	{
		Issues.Add(TEXT("durations must not be negative"));
	}
	if (MaxCharges < 0)
	{
		Issues.Add(TEXT("MaxCharges must not be negative"));
	}
	if (MaxCharges == 0 && ChargeRechargeSeconds > 0.0f)
	{
		Issues.Add(TEXT("ChargeRechargeSeconds is set but MaxCharges is 0 (no charges to recharge)"));
	}
	if (bRequiresTarget && RequiredTargetTags.IsEmpty())
	{
		Issues.Add(TEXT("bRequiresTarget is set but RequiredTargetTags is empty"));
	}
	if (!UsableInWorlds.HasTagExact(HomeWorldId))
	{
		Issues.Add(TEXT("UsableInWorlds must include HomeWorldId"));
	}

	if (Issues.Num() > 0)
	{
		return FMeridianResult::Fail(EMeridianReason::InvalidArgument,
			FString::Printf(TEXT("%s: %s"), *GetName(), *FString::Join(Issues, TEXT("; "))));
	}
	return FMeridianResult::Ok();
}

FPrimaryAssetId UMeridianAbilityDefinition::GetPrimaryAssetId() const
{
	return FPrimaryAssetId(PrimaryAssetType, GetFName());
}

#if WITH_EDITOR
EDataValidationResult UMeridianAbilityDefinition::IsDataValid(FDataValidationContext& Context) const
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
