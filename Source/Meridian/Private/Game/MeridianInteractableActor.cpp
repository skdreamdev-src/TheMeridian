#include "Game/MeridianInteractableActor.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"

AMeridianInteractableActor::AMeridianInteractableActor()
{
	PrimaryActorTick.bCanEverTick = false;

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	SetRootComponent(Mesh);
	Mesh->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (Cube.Succeeded())
	{
		Mesh->SetStaticMesh(Cube.Object);
	}

	Prompt.ActionText = NSLOCTEXT("Meridian", "Inspect", "Inspect");
}

bool AMeridianInteractableActor::CanInteract_Implementation(AActor* Interactor) const
{
	return bEnabled && !(bSingleUse && bUsed);
}

FMeridianResult AMeridianInteractableActor::Interact_Implementation(AActor* Interactor)
{
	if (!CanInteract_Implementation(Interactor))
	{
		return FMeridianResult::Fail(EMeridianReason::InteractionRejected, GetName());
	}
	const FMeridianResult Result = MeridianActions::ExecuteAll(Actions, Conditions, ConditionFailedMessage, this);
	if (Result.IsOk() && bSingleUse)
	{
		bUsed = true;
		Mesh->SetVisibility(false);
		Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}
	return Result;
}

FMeridianResult AMeridianInteractableActor::HandleAbility(FGameplayTag AbilityId)
{
	if (!RespondsToAbility.IsValid() || AbilityId != RespondsToAbility)
	{
		return FMeridianResult::Fail(EMeridianReason::InteractionRejected, TEXT("no reaction to this ability"));
	}
	return MeridianActions::ExecuteAll(AbilityActions, {}, FText::GetEmpty(), this);
}
