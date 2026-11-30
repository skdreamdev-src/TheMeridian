#include "World/MeridianTravelTypes.h"
#include "World/MeridianWorldDefinition.h"

FMeridianResult FMeridianTravelStateMachine::CanTravel(const UMeridianWorldDefinition* Destination,
	const FGameplayTagContainer& UnlockedWorldIds) const
{
	// Order matters: a duplicate request is reported as such even if the destination is also invalid.
	if (IsTransitioning())
	{
		return FMeridianResult::Fail(EMeridianReason::TravelAlreadyInProgress,
			FString::Printf(TEXT("Already travelling to %s"), *Pending.ToWorldId.ToString()));
	}
	if (!Destination || !Destination->WorldId.IsValid())
	{
		return FMeridianResult::Fail(EMeridianReason::UnknownWorld, TEXT("Destination world is not registered"));
	}
	if (!UnlockedWorldIds.HasTagExact(Destination->WorldId))
	{
		return FMeridianResult::Fail(EMeridianReason::WorldLocked,
			FString::Printf(TEXT("%s is locked"), *Destination->WorldId.ToString()));
	}
	if (Destination->WorldId == CurrentWorldId)
	{
		return FMeridianResult::Fail(EMeridianReason::AlreadyInWorld,
			FString::Printf(TEXT("Already in %s"), *CurrentWorldId.ToString()));
	}
	if (Destination->Map.IsNull())
	{
		return FMeridianResult::Fail(EMeridianReason::MissingMapReference,
			FString::Printf(TEXT("%s has no map reference"), *Destination->WorldId.ToString()));
	}
	return FMeridianResult::Ok();
}

FMeridianResult FMeridianTravelStateMachine::Begin(const UMeridianWorldDefinition* Destination, FGameplayTag ArrivalPointId,
	const FGameplayTagContainer& UnlockedWorldIds)
{
	FMeridianResult Result = CanTravel(Destination, UnlockedWorldIds);
	if (!Result.IsOk())
	{
		return Result;
	}

	Pending.FromWorldId = CurrentWorldId;
	Pending.FromArrivalPointId = CurrentArrivalPointId;
	Pending.ToWorldId = Destination->WorldId;
	Pending.ToArrivalPointId = ArrivalPointId.IsValid() ? ArrivalPointId : Destination->DefaultArrivalPointId;
	Phase = EMeridianTravelPhase::Transitioning;
	return FMeridianResult::Ok();
}

FMeridianResult FMeridianTravelStateMachine::Complete()
{
	if (!IsTransitioning())
	{
		return FMeridianResult::Fail(EMeridianReason::NoTravelInProgress, TEXT("Complete() called while idle"));
	}
	CurrentWorldId = Pending.ToWorldId;
	CurrentArrivalPointId = Pending.ToArrivalPointId;
	Pending = FMeridianTravelContext();
	Phase = EMeridianTravelPhase::Idle;
	return FMeridianResult::Ok();
}

FMeridianResult FMeridianTravelStateMachine::Fail()
{
	if (!IsTransitioning())
	{
		return FMeridianResult::Fail(EMeridianReason::NoTravelInProgress, TEXT("Fail() called while idle"));
	}
	// Current location was never changed during the transition, so it is the safe restore point.
	Pending = FMeridianTravelContext();
	Phase = EMeridianTravelPhase::Idle;
	return FMeridianResult::Ok();
}
