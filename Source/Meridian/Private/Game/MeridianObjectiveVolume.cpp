#include "Game/MeridianObjectiveVolume.h"
#include "GameFramework/Pawn.h"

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

void AMeridianObjectiveVolume::NotifyActorBeginOverlap(AActor* OtherActor)
{
	Super::NotifyActorBeginOverlap(OtherActor);
	const APawn* Pawn = Cast<APawn>(OtherActor);
	if (Pawn && Pawn->IsPlayerControlled())
	{
		Trigger();
	}
}
