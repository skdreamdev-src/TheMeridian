#include "Game/MeridianObjectiveVolume.h"
#include "GameFramework/Pawn.h"
#include "TimerManager.h"

AMeridianObjectiveVolume::AMeridianObjectiveVolume()
{
	SetActorHiddenInGame(true);
}

FMeridianResult AMeridianObjectiveVolume::Trigger()
{
	if (bOnce && bDone)
	{
		return FMeridianResult::Ok();
	}
	if (!MeridianActions::ConditionsPass(Conditions, this))
	{
		return FMeridianResult::Fail(EMeridianReason::InteractionRejected, TEXT("conditions not met"));
	}
	const FMeridianResult Result = MeridianActions::ExecuteAll(Actions, {}, FText::GetEmpty(), this);
	bDone = Result.IsOk();
	return Result;
}

void AMeridianObjectiveVolume::BeginPlay()
{
	Super::BeginPlay();
	// A player spawned inside the volume (arrival areas) may not get a begin-overlap event; check once.
	TWeakObjectPtr<AMeridianObjectiveVolume> WeakThis(this);
	GetWorldTimerManager().SetTimerForNextTick([WeakThis]()
	{
		if (!WeakThis.IsValid())
		{
			return;
		}
		TArray<AActor*> Overlapping;
		WeakThis->GetOverlappingActors(Overlapping, APawn::StaticClass());
		for (AActor* Actor : Overlapping)
		{
			if (CastChecked<APawn>(Actor)->IsPlayerControlled())
			{
				WeakThis->Trigger();
				break;
			}
		}
	});
}

void AMeridianObjectiveVolume::NotifyActorBeginOverlap(AActor* OtherActor)
{
	Super::NotifyActorBeginOverlap(OtherActor);
	const APawn* Pawn = Cast<APawn>(OtherActor);
	if (Pawn && Pawn->IsPlayerControlled())
	{
		Trigger();
	}
}
