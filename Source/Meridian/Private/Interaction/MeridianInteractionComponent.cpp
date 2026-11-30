#include "Interaction/MeridianInteractionComponent.h"
#include "Interaction/MeridianInteractable.h"
#include "Core/MeridianProfileAccess.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"
#include "CollisionQueryParams.h"

UMeridianInteractionComponent::UMeridianInteractionComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickInterval = 0.1f; // 10 Hz is plenty for prompt focus.
}

void UMeridianInteractionComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	UpdateFocus();
}

bool UMeridianInteractionComponent::GetViewPoint(FVector& OutLocation, FVector& OutForward) const
{
	const AActor* Owner = GetOwner();
	if (!Owner)
	{
		return false;
	}

	FRotator ViewRotation;
	const APawn* Pawn = Cast<APawn>(Owner);
	if (Pawn && Pawn->GetController())
	{
		Pawn->GetController()->GetPlayerViewPoint(OutLocation, ViewRotation);
	}
	else
	{
		Owner->GetActorEyesViewPoint(OutLocation, ViewRotation);
	}
	OutForward = ViewRotation.Vector();
	return true;
}

void UMeridianInteractionComponent::UpdateFocus()
{
	UWorld* World = GetWorld();
	AActor* Owner = GetOwner();
	FVector ViewLocation;
	FVector ViewForward;
	if (!World || !Owner || !GetViewPoint(ViewLocation, ViewForward))
	{
		return;
	}

	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(MeridianInteractionOverlap), /*bTraceComplex*/ false, Owner);
	TArray<FOverlapResult> Overlaps;
	World->OverlapMultiByObjectType(Overlaps, Owner->GetActorLocation(), FQuat::Identity,
		FCollisionObjectQueryParams::AllObjects, FCollisionShape::MakeSphere(Rules.MaxDistance), QueryParams);

	TArray<AActor*> Actors;
	TArray<FMeridianInteractionCandidate> Candidates;
	int32 CurrentIndex = INDEX_NONE;
	for (const FOverlapResult& Overlap : Overlaps)
	{
		AActor* Actor = Overlap.GetActor();
		if (!Actor || Actors.Contains(Actor) || !Actor->GetClass()->ImplementsInterface(UMeridianInteractable::StaticClass()))
		{
			continue;
		}

		const FVector TargetLocation = Actor->GetActorLocation();
		const FVector ToTarget = TargetLocation - ViewLocation;

		FMeridianInteractionCandidate Candidate;
		Candidate.Distance = FVector::Dist(Owner->GetActorLocation(), TargetLocation);
		Candidate.ViewDot = FVector::DotProduct(ViewForward, ToTarget.GetSafeNormal());
		Candidate.bCanInteract = IMeridianInteractable::Execute_CanInteract(Actor, Owner);
		Candidate.Priority = IMeridianInteractable::Execute_GetInteractionPriority(Actor);

		FHitResult Hit;
		const bool bBlocked = World->LineTraceSingleByChannel(Hit, ViewLocation, TargetLocation, LineOfSightChannel, QueryParams);
		Candidate.bHasLineOfSight = !bBlocked || Hit.GetActor() == Actor;

		if (Actor == FocusedActor.Get())
		{
			CurrentIndex = Actors.Num();
		}
		Actors.Add(Actor);
		Candidates.Add(Candidate);
	}

	const int32 Selected = MeridianInteraction::SelectTarget(Candidates, Rules, CurrentIndex);
	AActor* NewFocus = Actors.IsValidIndex(Selected) ? Actors[Selected] : nullptr;
	if (NewFocus != FocusedActor.Get())
	{
		FocusedActor = NewFocus;
		const FMeridianInteractionPrompt Prompt = NewFocus
			? IMeridianInteractable::Execute_GetInteractionPrompt(NewFocus, Owner)
			: FMeridianInteractionPrompt();
		OnFocusChanged.Broadcast(NewFocus, Prompt);
	}
}

FMeridianResult UMeridianInteractionComponent::TryInteract()
{
	AActor* Target = FocusedActor.Get();
	AActor* Owner = GetOwner();
	if (!Target || !Owner)
	{
		return MeridianProfile::LogIfFailed(TEXT("Interaction"), TEXT("TryInteract"),
			FMeridianResult::Fail(EMeridianReason::NoInteractionTarget));
	}
	if (!IMeridianInteractable::Execute_CanInteract(Target, Owner))
	{
		return MeridianProfile::LogIfFailed(TEXT("Interaction"), TEXT("TryInteract"),
			FMeridianResult::Fail(EMeridianReason::InteractionRejected, Target->GetName()));
	}
	return MeridianProfile::LogIfFailed(TEXT("Interaction"), TEXT("TryInteract"),
		IMeridianInteractable::Execute_Interact(Target, Owner));
}
