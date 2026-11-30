#include "Ability/MeridianAbilityComponent.h"
#include "Ability/MeridianAbilityDefinition.h"
#include "Core/MeridianProfileAccess.h"
#include "Meridian.h"
#include "Save/MeridianSaveTypes.h"
#include "Engine/AssetManager.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "GameplayTagAssetInterface.h"

UMeridianAbilityComponent::UMeridianAbilityComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickInterval = 0.05f; // charges/expiry need ~20 Hz, not every frame
}

void UMeridianAbilityComponent::BeginPlay()
{
	Super::BeginPlay();
	if (Abilities.Num() == 0)
	{
		// Data-driven default: every ability definition registered with the Asset Manager.
		if (UAssetManager* AssetManager = UAssetManager::GetIfInitialized())
		{
			TArray<FPrimaryAssetId> Ids;
			AssetManager->GetPrimaryAssetIdList(UMeridianAbilityDefinition::PrimaryAssetType, Ids);
			for (const FPrimaryAssetId& Id : Ids)
			{
				if (UMeridianAbilityDefinition* Loaded = Cast<UMeridianAbilityDefinition>(AssetManager->GetPrimaryAssetPath(Id).TryLoad()))
				{
					Abilities.Add(Loaded);
				}
			}
		}
	}
	for (const UMeridianAbilityDefinition* Definition : Abilities)
	{
		if (!Definition)
		{
			UE_LOG(LogMeridian, Warning, TEXT("Ability: %s has a null ability definition"), *GetNameSafe(GetOwner()));
			continue;
		}
		const FMeridianResult Valid = Definition->Validate();
		if (!Valid.IsOk())
		{
			UE_LOG(LogMeridian, Warning, TEXT("Ability: %s"), *Valid.ToString());
		}
		GetRuntime(*Definition);
	}
}

void UMeridianAbilityComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	const double Now = GetNow();
	for (const UMeridianAbilityDefinition* Definition : Abilities)
	{
		if (Definition && MeridianAbility::Update(GetRuntime(*Definition), *Definition, Now))
		{
			OnAbilityEnded.Broadcast(Definition->AbilityId);
		}
	}
}

FMeridianResult UMeridianAbilityComponent::TryActivateAbility(FGameplayTag AbilityId, AActor* Target)
{
	const UMeridianAbilityDefinition* Definition = FindDefinition(AbilityId);
	if (!Definition)
	{
		return Fail(AbilityId, FMeridianResult::Fail(EMeridianReason::AbilityUnknown, AbilityId.ToString()));
	}
	const FMeridianSaveData* Profile = MeridianProfile::GetActive(this);
	if (!Profile)
	{
		return Fail(AbilityId, FMeridianResult::Fail(EMeridianReason::NoActiveProfile));
	}

	FMeridianAbilityContext Context;
	Context.bUnlocked = Profile->Player.UnlockedAbilities.HasTagExact(AbilityId);
	Context.CurrentWorldId = Profile->Player.CurrentWorldId;
	Context.bHasTarget = Target != nullptr;
	if (const IGameplayTagAssetInterface* Tagged = Cast<IGameplayTagAssetInterface>(Target))
	{
		Tagged->GetOwnedGameplayTags(Context.TargetTags);
	}

	const FMeridianResult Result = MeridianAbility::Activate(GetRuntime(*Definition), *Definition, GetNow(), Context);
	if (!Result.IsOk())
	{
		return Fail(AbilityId, Result);
	}
	OnAbilityActivated.Broadcast(AbilityId);
	return Result;
}

FMeridianResult UMeridianAbilityComponent::CancelAbility(FGameplayTag AbilityId)
{
	const UMeridianAbilityDefinition* Definition = FindDefinition(AbilityId);
	if (!Definition)
	{
		return Fail(AbilityId, FMeridianResult::Fail(EMeridianReason::AbilityUnknown, AbilityId.ToString()));
	}
	const FMeridianResult Result = MeridianAbility::Cancel(GetRuntime(*Definition), *Definition, GetNow());
	if (!Result.IsOk())
	{
		return Fail(AbilityId, Result);
	}
	OnAbilityEnded.Broadcast(AbilityId);
	return Result;
}

void UMeridianAbilityComponent::RestoreAllCharges()
{
	for (const UMeridianAbilityDefinition* Definition : Abilities)
	{
		if (Definition)
		{
			MeridianAbility::RestoreCharges(GetRuntime(*Definition), *Definition);
		}
	}
}

bool UMeridianAbilityComponent::IsAbilityActive(FGameplayTag AbilityId) const
{
	const FMeridianAbilityRuntime* Runtime = Runtimes.Find(AbilityId);
	return Runtime && Runtime->bActive;
}

int32 UMeridianAbilityComponent::GetCharges(FGameplayTag AbilityId) const
{
	const FMeridianAbilityRuntime* Runtime = Runtimes.Find(AbilityId);
	return Runtime ? Runtime->Charges : 0;
}

float UMeridianAbilityComponent::GetCooldownRemaining(FGameplayTag AbilityId) const
{
	const FMeridianAbilityRuntime* Runtime = Runtimes.Find(AbilityId);
	return Runtime ? static_cast<float>(MeridianAbility::GetCooldownRemaining(*Runtime, GetNow())) : 0.0f;
}

const UMeridianAbilityDefinition* UMeridianAbilityComponent::FindDefinition(FGameplayTag AbilityId) const
{
	for (const UMeridianAbilityDefinition* Definition : Abilities)
	{
		if (Definition && Definition->AbilityId == AbilityId)
		{
			return Definition;
		}
	}
	return nullptr;
}

FMeridianAbilityRuntime& UMeridianAbilityComponent::GetRuntime(const UMeridianAbilityDefinition& Definition)
{
	if (FMeridianAbilityRuntime* Existing = Runtimes.Find(Definition.AbilityId))
	{
		return *Existing;
	}
	return Runtimes.Add(Definition.AbilityId, MeridianAbility::MakeInitial(Definition));
}

double UMeridianAbilityComponent::GetNow() const
{
	const UWorld* World = GetWorld();
	return World ? World->GetTimeSeconds() : 0.0;
}

FMeridianResult UMeridianAbilityComponent::Fail(FGameplayTag AbilityId, const FMeridianResult& Result)
{
	// Rejections are normal gameplay (e.g. pressing during cooldown): Verbose log, event for UI/audio feedback.
	UE_LOG(LogMeridian, Verbose, TEXT("Ability %s rejected: %s"), *AbilityId.ToString(), *Result.ToString());
	OnAbilityFailed.Broadcast(AbilityId, Result);
	return Result;
}
