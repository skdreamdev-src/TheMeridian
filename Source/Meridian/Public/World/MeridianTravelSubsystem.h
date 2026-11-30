#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Engine/EngineBaseTypes.h"
#include "GameplayTagContainer.h"
#include "Core/MeridianResult.h"
#include "World/MeridianTravelTypes.h"
#include "MeridianTravelSubsystem.generated.h"

class UMeridianWorldDefinition;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FMeridianTravelEvent, const FMeridianTravelContext&, Context);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FMeridianTravelFailedEvent, const FMeridianTravelContext&, Context, const FMeridianResult&, Result);

/**
 * Portal travel between the hub and worlds, by stable world ID.
 *
 * Sequence (ProjectBrief/TECHNICAL/00_Architecture.md):
 *   RequestTravel -> validate -> OnTravelStarted (fade + audio transition listeners) -> map load
 *   -> OnTravelReady (game mode places the player at Context.ToArrivalPointId and restores state)
 *   -> game mode calls NotifyArrivalComplete -> profile location updated -> OnTravelCompleted.
 *   A load failure raises OnTravelFailed and keeps the pre-travel location (safe restore).
 *
 * The profile's location changes only on completion, so a save can never record a half-finished travel.
 */
UCLASS()
class MERIDIAN_API UMeridianTravelSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/** Starts travel. An invalid ArrivalPointId uses the destination's default arrival point. */
	UFUNCTION(BlueprintCallable, Category = "Meridian|Travel")
	FMeridianResult RequestTravel(FGameplayTag WorldId, FGameplayTag ArrivalPointId);

	/** Validation only (e.g. to show a gate as locked and explain why). */
	UFUNCTION(BlueprintCallable, Category = "Meridian|Travel")
	FMeridianResult CanTravel(FGameplayTag WorldId) const;

	/** Must be called by the game mode after the player is placed at the arrival point. */
	UFUNCTION(BlueprintCallable, Category = "Meridian|Travel")
	FMeridianResult NotifyArrivalComplete();

	UFUNCTION(BlueprintCallable, Category = "Meridian|Travel")
	FMeridianResult UnlockWorld(FGameplayTag WorldId);

	UFUNCTION(BlueprintPure, Category = "Meridian|Travel")
	bool IsWorldUnlocked(FGameplayTag WorldId) const;

	UFUNCTION(BlueprintPure, Category = "Meridian|Travel")
	bool IsTravelInProgress() const { return Machine.IsTransitioning(); }

	/** True once the destination map has loaded and the game mode may place the player and complete arrival. */
	UFUNCTION(BlueprintPure, Category = "Meridian|Travel")
	bool IsAwaitingArrival() const { return Machine.IsTransitioning() && bMapLoadedForPendingTravel; }

	/** The travel in progress; false when none. */
	bool GetPendingTravel(FMeridianTravelContext& OutContext) const;

	/** Every registered world definition. */
	TArray<UMeridianWorldDefinition*> GetWorldDefinitions() const;

	/** Registers a definition (Asset Manager scan does this automatically at startup). */
	UFUNCTION(BlueprintCallable, Category = "Meridian|Travel")
	FMeridianResult RegisterWorldDefinition(UMeridianWorldDefinition* Definition);

	UFUNCTION(BlueprintPure, Category = "Meridian|Travel")
	UMeridianWorldDefinition* FindWorldDefinition(FGameplayTag WorldId) const;

	UPROPERTY(BlueprintAssignable, Category = "Meridian|Travel")
	FMeridianTravelEvent OnTravelStarted;

	UPROPERTY(BlueprintAssignable, Category = "Meridian|Travel")
	FMeridianTravelEvent OnTravelReady;

	UPROPERTY(BlueprintAssignable, Category = "Meridian|Travel")
	FMeridianTravelEvent OnTravelCompleted;

	UPROPERTY(BlueprintAssignable, Category = "Meridian|Travel")
	FMeridianTravelFailedEvent OnTravelFailed;

private:
	void LoadWorldDefinitionsFromAssetManager();
	void SyncMachineFromProfile();
	void HandlePostLoadMap(UWorld* LoadedWorld);
	void HandleTravelFailure(UWorld* World, ETravelFailure::Type FailureType, const FString& ErrorString);
	void FailPendingTravel(const FMeridianResult& Reason);

	UPROPERTY()
	TMap<FGameplayTag, TObjectPtr<UMeridianWorldDefinition>> WorldDefinitions;

	FMeridianTravelStateMachine Machine;
	bool bMapLoadedForPendingTravel = false;
	FDelegateHandle PostLoadMapHandle;
	FDelegateHandle TravelFailureHandle;
};
