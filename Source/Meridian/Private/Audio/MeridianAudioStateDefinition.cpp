#include "Audio/MeridianAudioStateDefinition.h"
#include "Core/MeridianGameplayTags.h"
#include "Core/MeridianIds.h"

#if WITH_EDITOR
#include "Misc/DataValidation.h"
#endif

const FPrimaryAssetType UMeridianAudioStateDefinition::PrimaryAssetType(FName(TEXT("MeridianAudioState")));

FMeridianResult UMeridianAudioStateDefinition::Validate() const
{
	TArray<FString> Issues;

	if (!MeridianIds::IsValidNamespacedId(AudioStateId, TEXT("Audio")))
	{
		Issues.Add(FString::Printf(TEXT("AudioStateId '%s' is not a valid Audio.* ID"), *AudioStateId.ToString()));
	}
	if (!MeridianTags::GetAllWorldIds().Contains(WorldId))
	{
		Issues.Add(FString::Printf(TEXT("WorldId '%s' is not a known world"), *WorldId.ToString()));
	}
	if (!AlertStateId.IsNone() && (!MeridianIds::IsValidNamespacedId(AlertStateId, TEXT("Audio")) || AlertStateId == AudioStateId))
	{
		Issues.Add(FString::Printf(TEXT("AlertStateId '%s' is not another valid Audio.* ID"), *AlertStateId.ToString()));
	}
	if (Layers.Num() == 0)
	{
		Issues.Add(TEXT("state has no layers (the hub and worlds must never be silent)"));
	}
	if (FadeInSeconds < 0.0f || FadeInSeconds > 30.0f || FadeOutSeconds < 0.0f || FadeOutSeconds > 30.0f)
	{
		Issues.Add(TEXT("fade times must be 0-30 s"));
	}
	if (LowPassCutoffHz < 0.0f)
	{
		Issues.Add(TEXT("LowPassCutoffHz must not be negative"));
	}

	TSet<FName> LayerIds;
	for (const FMeridianAudioLayerDef& Layer : Layers)
	{
		bool bDuplicate = false;
		LayerIds.Add(Layer.LayerId, &bDuplicate);
		if (!MeridianIds::IsValidLocalId(Layer.LayerId) || bDuplicate)
		{
			Issues.Add(FString::Printf(TEXT("invalid or duplicate LayerId '%s'"), *Layer.LayerId.ToString()));
		}
		if (Layer.Sound.IsNull())
		{
			Issues.Add(FString::Printf(TEXT("layer '%s' has no sound"), *Layer.LayerId.ToString()));
		}
		if (Layer.Volume < 0.0f || Layer.Volume > 1.0f)
		{
			Issues.Add(FString::Printf(TEXT("layer '%s' volume outside 0-1"), *Layer.LayerId.ToString()));
		}
	}

	if (Issues.Num() > 0)
	{
		return FMeridianResult::Fail(EMeridianReason::InvalidArgument,
			FString::Printf(TEXT("%s: %s"), *GetName(), *FString::Join(Issues, TEXT("; "))));
	}
	return FMeridianResult::Ok();
}

FPrimaryAssetId UMeridianAudioStateDefinition::GetPrimaryAssetId() const
{
	return FPrimaryAssetId(PrimaryAssetType, GetFName());
}

#if WITH_EDITOR
EDataValidationResult UMeridianAudioStateDefinition::IsDataValid(FDataValidationContext& Context) const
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
