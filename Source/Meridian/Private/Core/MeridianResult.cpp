#include "Core/MeridianResult.h"

FMeridianResult FMeridianResult::Fail(EMeridianReason InReason, const FString& InDetail)
{
	FMeridianResult Result;
	Result.bSuccess = false;
	Result.Reason = InReason;
	Result.Detail = InDetail;
	return Result;
}

FString FMeridianResult::ToString() const
{
	if (bSuccess)
	{
		return Detail.IsEmpty() ? FString(TEXT("Ok")) : FString::Printf(TEXT("Ok: %s"), *Detail);
	}

	const FString ReasonName = StaticEnum<EMeridianReason>()->GetNameStringByValue(static_cast<int64>(Reason));
	return Detail.IsEmpty()
		? FString::Printf(TEXT("Fail(%s)"), *ReasonName)
		: FString::Printf(TEXT("Fail(%s): %s"), *ReasonName, *Detail);
}
