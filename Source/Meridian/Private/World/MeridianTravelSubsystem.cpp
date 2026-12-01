#include "World/MeridianTravelSubsystem.h"
#include "Meridian.h"
#include "Save/MeridianSaveSubsystem.h"
#include "World/MeridianWorldDefinition.h"
#include "Engine/AssetManager.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/PackageName.h"
#include "UObject/UObjectGlobals.h"
#include "Core/MeridianProfileAccess.h"

namespace
{
	FMeridianResult ReportTravel(const TCHAR* Operation, const FMeridianResult& Result)
	{
		return MeridianProfile::LogIfFailed(TEXT("Travel"), Operation, Result);
	}
}

void UMeridianTravelSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	Collection.InitializeDependency<UMeridianSaveSubsystem>();

	PostLoadMapHandle = FCoreUObjectDelegates::PostLoadMapWithWorld.AddUObject(this, &UMeridianTravelSubsystem::HandlePostLoadMap);
	if (GEngine)
	{
		TravelFailureHandle = GEngine->OnTravelFailure().AddUObject(this, &UMeridianTravelSubsystem::HandleTravelFailure);
	}

	LoadWorldDefinitionsFromAssetManager();
}

void UMeridianTravelSubsystem::Deinitialize()
{
	FCoreUObjectDelegates::PostLoadMapWithWorld.Remove(PostLoadMapHandle);
	if (GEngine)
	{
		GEngine->OnTravelFailure().Remove(TravelFailureHandle);
	}
	Super::Deinitialize();
}

void UMeridianTravelSubsystem::LoadWorldDefinitionsFromAssetManager()
{
	UAssetManager* AssetManager = UAssetManager::GetIfInitialized();
	if (!AssetManager)
	{
		UE_LOG(LogMeridian, Warning, TEXT("Travel: Asset Manager not initialized; no world definitions loaded."));
		return;
	}

	TArray<FPrimaryAssetId> Ids;
	AssetManager->GetPrimaryAssetIdList(UMeridianWorldDefinition::PrimaryAssetType, Ids);
	for (const FPrimaryAssetId& Id : Ids)
	{
		// World definitions are tiny data assets; loading them synchronously at startup is acceptable.
		const TSoftObjectPtr<UMeridianWorldDefinition> SoftDefinition(AssetManager->GetPrimaryAssetPath(Id));
		if (UMeridianWorldDefinition* Definition = SoftDefinition.LoadSynchronous())
		{
			ReportTravel(TEXT("Register"), RegisterWorldDefinition(Definition));
		}
		else
		{
			UE_LOG(LogMeridian, Error, TEXT("Travel: failed to load world definition %s"), *Id.ToString());
		}
	}
	UE_LOG(LogMeridian, Log, TEXT("Travel: %d world definition(s) registered."), WorldDefinitions.Num());
}

FMeridianResult UMeridianTravelSubsystem::RegisterWorldDefinition(UMeridianWorldDefinition* Definition)
{
	if (!Definition)
	{
		return FMeridianResult::Fail(EMeridianReason::InvalidArgument, TEXT("null definition"));
	}
	const FMeridianResult Valid = Definition->Validate();
	if (!Valid.IsOk())
	{
		return Valid;
	}
	if (const TObjectPtr<UMeridianWorldDefinition>* Existing = WorldDefinitions.Find(Definition->WorldId))
	{
		if (*Existing != Definition)
		{
			return FMeridianResult::Fail(EMeridianReason::InvalidArgument,
				FString::Printf(TEXT("%s is already registered by %s"), *Definition->WorldId.ToString(), *(*Existing)->GetName()));
		}
	}
	WorldDefinitions.Add(Definition->WorldId, Definition);
	return FMeridianResult::Ok();
}

UMeridianWorldDefinition* UMeridianTravelSubsystem::FindWorldDefinition(FGameplayTag WorldId) const
{
	const TObjectPtr<UMeridianWorldDefinition>* Found = WorldDefinitions.Find(WorldId);
	return Found ? Found->Get() : nullptr;
}

bool UMeridianTravelSubsystem::GetPendingTravel(FMeridianTravelContext& OutContext) const
{
	if (!Machine.IsTransitioning())
	{
		return false;
	}
	OutContext = Machine.Pending;
	return true;
}

TArray<UMeridianWorldDefinition*> UMeridianTravelSubsystem::GetWorldDefinitions() const
{
	TArray<UMeridianWorldDefinition*> Definitions;
	for (const TPair<FGameplayTag, TObjectPtr<UMeridianWorldDefinition>>& Pair : WorldDefinitions)
	{
		Definitions.Add(Pair.Value.Get());
	}
	return Definitions;
}

void UMeridianTravelSubsystem::SyncMachineFromProfile()
{
	if (Machine.IsTransitioning())
	{
		return;
	}
	if (const FMeridianSaveData* Profile = MeridianProfile::GetActive(this))
	{
		Machine.CurrentWorldId = Profile->Player.CurrentWorldId;
		Machine.CurrentArrivalPointId = Profile->Player.ArrivalPointId;
	}
}

FMeridianResult UMeridianTravelSubsystem::CanTravel(FGameplayTag WorldId) const
{
	const FMeridianSaveData* Profile = MeridianProfile::GetActive(this);
	if (!Profile)
	{
		return FMeridianResult::Fail(EMeridianReason::NoActiveProfile);
	}

	FMeridianTravelStateMachine Probe = Machine;
	if (!Probe.IsTransitioning())
	{
		Probe.CurrentWorldId = Profile->Player.CurrentWorldId;
	}
	return Probe.CanTravel(FindWorldDefinition(WorldId), Profile->WorldProgress.UnlockedWorldIds);
}

FMeridianResult UMeridianTravelSubsystem::RequestTravel(FGameplayTag WorldId, FGameplayTag ArrivalPointId)
{
	const FMeridianSaveData* Profile = MeridianProfile::GetActive(this);
	if (!Profile)
	{
		return ReportTravel(TEXT("RequestTravel"), FMeridianResult::Fail(EMeridianReason::NoActiveProfile));
	}

	SyncMachineFromProfile();
	UMeridianWorldDefinition* Destination = FindWorldDefinition(WorldId);
	const FMeridianResult Result = Machine.Begin(Destination, ArrivalPointId, Profile->WorldProgress.UnlockedWorldIds);
	if (!Result.IsOk())
	{
		return ReportTravel(TEXT("RequestTravel"), Result);
	}
	// A world whose map is not built (or not cooked) is refused here, before anything changes: an engine-side load
	// failure would fall back to the default map (the main menu) instead of keeping the player where they are.
	const FString MapPackage = Destination->Map.ToSoftObjectPath().GetLongPackageName();
	if (MapPackage.IsEmpty() || !FPackageName::DoesPackageExist(MapPackage))
	{
		Machine.Fail();
		return ReportTravel(TEXT("RequestTravel"), FMeridianResult::Fail(EMeridianReason::MapUnavailable,
			FString::Printf(TEXT("%s: map %s does not exist"), *WorldId.ToString(), *MapPackage)));
	}

	bMapLoadedForPendingTravel = false;
	UE_LOG(LogMeridian, Log, TEXT("Travel started: %s -> %s @ %s"), *Machine.Pending.FromWorldId.ToString(),
		*Machine.Pending.ToWorldId.ToString(), *Machine.Pending.ToArrivalPointId.ToString());
	OnTravelStarted.Broadcast(Machine.Pending);

	// Map load is asynchronous from our point of view: completion arrives via PostLoadMapWithWorld,
	// failure via UEngine::OnTravelFailure.
	UGameplayStatics::OpenLevelBySoftObjectPtr(this, Destination->Map);
	return Result;
}

void UMeridianTravelSubsystem::HandlePostLoadMap(UWorld* LoadedWorld)
{
	if (!Machine.IsTransitioning() || bMapLoadedForPendingTravel)
	{
		return;
	}

	const UMeridianWorldDefinition* Destination = FindWorldDefinition(Machine.Pending.ToWorldId);
	// Play-In-Editor loads maps as /Path/UEDPIE_<n>_Map; compare without that prefix.
	const FString LoadedPackage = LoadedWorld ? UWorld::RemovePIEPrefix(LoadedWorld->GetOutermost()->GetName()) : FString();
	const FString ExpectedPackage = Destination ? Destination->Map.ToSoftObjectPath().GetLongPackageName() : FString();
	if (LoadedPackage != ExpectedPackage)
	{
		FailPendingTravel(FMeridianResult::Fail(EMeridianReason::TravelLoadFailed,
			FString::Printf(TEXT("loaded '%s' but expected '%s'"), *LoadedPackage, *ExpectedPackage)));
		return;
	}

	bMapLoadedForPendingTravel = true;
	OnTravelReady.Broadcast(Machine.Pending);
}

FMeridianResult UMeridianTravelSubsystem::NotifyArrivalComplete()
{
	if (!Machine.IsTransitioning() || !bMapLoadedForPendingTravel)
	{
		return ReportTravel(TEXT("NotifyArrivalComplete"), FMeridianResult::Fail(EMeridianReason::NoTravelInProgress,
			TEXT("no travel is waiting for arrival")));
	}

	const FMeridianTravelContext Completed = Machine.Pending;
	const FMeridianResult Result = Machine.Complete();
	bMapLoadedForPendingTravel = false;

	if (FMeridianSaveData* Profile = MeridianProfile::GetActive(this))
	{
		Profile->Player.CurrentWorldId = Completed.ToWorldId;
		Profile->Player.ArrivalPointId = Completed.ToArrivalPointId;
	}
	UE_LOG(LogMeridian, Log, TEXT("Travel completed: now in %s"), *Completed.ToWorldId.ToString());
	OnTravelCompleted.Broadcast(Completed);
	return Result;
}

void UMeridianTravelSubsystem::HandleTravelFailure(UWorld* World, ETravelFailure::Type FailureType, const FString& ErrorString)
{
	if (Machine.IsTransitioning())
	{
		FailPendingTravel(FMeridianResult::Fail(EMeridianReason::TravelLoadFailed,
			FString::Printf(TEXT("%s: %s"), ETravelFailure::ToString(FailureType), *ErrorString)));
	}
}

void UMeridianTravelSubsystem::FailPendingTravel(const FMeridianResult& Reason)
{
	const FMeridianTravelContext Failed = Machine.Pending;
	Machine.Fail();
	bMapLoadedForPendingTravel = false;
	ReportTravel(TEXT("Failed"), Reason);
	OnTravelFailed.Broadcast(Failed, Reason);
}

FMeridianResult UMeridianTravelSubsystem::UnlockWorld(FGameplayTag WorldId)
{
	FMeridianSaveData* Profile = MeridianProfile::GetActive(this);
	if (!Profile)
	{
		return ReportTravel(TEXT("UnlockWorld"), FMeridianResult::Fail(EMeridianReason::NoActiveProfile));
	}
	if (!WorldId.IsValid() || !WorldId.ToString().StartsWith(TEXT("World.")))
	{
		return ReportTravel(TEXT("UnlockWorld"), FMeridianResult::Fail(EMeridianReason::UnknownWorld, WorldId.ToString()));
	}
	Profile->WorldProgress.UnlockedWorldIds.AddTag(WorldId);
	return FMeridianResult::Ok();
}

bool UMeridianTravelSubsystem::IsWorldUnlocked(FGameplayTag WorldId) const
{
	const FMeridianSaveData* Profile = MeridianProfile::GetActive(this);
	return Profile && Profile->WorldProgress.UnlockedWorldIds.HasTagExact(WorldId);
}
