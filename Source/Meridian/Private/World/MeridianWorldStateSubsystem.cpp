#include "World/MeridianWorldStateSubsystem.h"
#include "Meridian.h"
#include "Save/MeridianSaveSubsystem.h"
#include "World/MeridianWorldStateTypes.h"
#include "Core/MeridianProfileAccess.h"

namespace
{
	FMeridianResult ReportWorldState(const TCHAR* Operation, FName Key, const FMeridianResult& Result)
	{
		if (!Result.IsOk())
		{
			UE_LOG(LogMeridian, Warning, TEXT("WorldState %s(%s): %s"), Operation, *Key.ToString(), *Result.ToString());
		}
		return Result;
	}
}

FMeridianResult UMeridianWorldStateSubsystem::SetBool(FName Key, bool Value)
{
	FMeridianSaveData* Profile = MeridianProfile::GetActive(this);
	if (!Profile)
	{
		return ReportWorldState(TEXT("SetBool"), Key, FMeridianResult::Fail(EMeridianReason::NoActiveProfile));
	}
	const FMeridianResult Result = Profile->WorldProgress.WorldState.SetBool(FMeridianWorldStateRegistry::Project(), Key, Value);
	if (Result.IsOk())
	{
		OnWorldStateChanged.Broadcast(Key);
	}
	return ReportWorldState(TEXT("SetBool"), Key, Result);
}

FMeridianResult UMeridianWorldStateSubsystem::SetInt(FName Key, int32 Value)
{
	FMeridianSaveData* Profile = MeridianProfile::GetActive(this);
	if (!Profile)
	{
		return ReportWorldState(TEXT("SetInt"), Key, FMeridianResult::Fail(EMeridianReason::NoActiveProfile));
	}
	const FMeridianResult Result = Profile->WorldProgress.WorldState.SetInt(FMeridianWorldStateRegistry::Project(), Key, Value);
	if (Result.IsOk())
	{
		OnWorldStateChanged.Broadcast(Key);
	}
	return ReportWorldState(TEXT("SetInt"), Key, Result);
}

FMeridianResult UMeridianWorldStateSubsystem::SetEnum(FName Key, FName Value)
{
	FMeridianSaveData* Profile = MeridianProfile::GetActive(this);
	if (!Profile)
	{
		return ReportWorldState(TEXT("SetEnum"), Key, FMeridianResult::Fail(EMeridianReason::NoActiveProfile));
	}
	const FMeridianResult Result = Profile->WorldProgress.WorldState.SetEnum(FMeridianWorldStateRegistry::Project(), Key, Value);
	if (Result.IsOk())
	{
		OnWorldStateChanged.Broadcast(Key);
	}
	return ReportWorldState(TEXT("SetEnum"), Key, Result);
}

FMeridianResult UMeridianWorldStateSubsystem::GetBool(FName Key, bool& OutValue) const
{
	OutValue = false;
	const FMeridianSaveData* Profile = MeridianProfile::GetActive(this);
	if (!Profile)
	{
		return ReportWorldState(TEXT("GetBool"), Key, FMeridianResult::Fail(EMeridianReason::NoActiveProfile));
	}
	return ReportWorldState(TEXT("GetBool"), Key, Profile->WorldProgress.WorldState.GetBool(FMeridianWorldStateRegistry::Project(), Key, OutValue));
}

FMeridianResult UMeridianWorldStateSubsystem::GetInt(FName Key, int32& OutValue) const
{
	OutValue = 0;
	const FMeridianSaveData* Profile = MeridianProfile::GetActive(this);
	if (!Profile)
	{
		return ReportWorldState(TEXT("GetInt"), Key, FMeridianResult::Fail(EMeridianReason::NoActiveProfile));
	}
	return ReportWorldState(TEXT("GetInt"), Key, Profile->WorldProgress.WorldState.GetInt(FMeridianWorldStateRegistry::Project(), Key, OutValue));
}

FMeridianResult UMeridianWorldStateSubsystem::GetEnum(FName Key, FName& OutValue) const
{
	OutValue = NAME_None;
	const FMeridianSaveData* Profile = MeridianProfile::GetActive(this);
	if (!Profile)
	{
		return ReportWorldState(TEXT("GetEnum"), Key, FMeridianResult::Fail(EMeridianReason::NoActiveProfile));
	}
	return ReportWorldState(TEXT("GetEnum"), Key, Profile->WorldProgress.WorldState.GetEnum(FMeridianWorldStateRegistry::Project(), Key, OutValue));
}
