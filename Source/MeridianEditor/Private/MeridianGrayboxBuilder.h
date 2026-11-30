#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Game/MeridianGameplayActions.h"

class AMeridianArrivalPoint;
class AMeridianInteractableActor;
class AMeridianObjectiveVolume;
class AStaticMeshActor;
class UMeridianDialogueDefinition;
class UMeridianQuestDefinition;
class UWorld;

/**
 * Writes a graybox map from code: engine basic-shape geometry, Meridian gameplay actors and movable
 * lighting (no lightmap build needed). Every gameplay actor gets its label as an actor tag so the
 * autoplay smoke test can find it.
 */
class FMeridianGrayboxBuilder
{
public:
	/** MapPackage e.g. /Game/Hub_Meridian/L_Meridian_Hub. KillZ is where falling players are recovered. */
	FMeridianGrayboxBuilder(const FString& MapPackage, float KillZ);
	~FMeridianGrayboxBuilder();

	void Lighting();

	/** Solid block; Center/Size in cm (Size is the full extent). */
	AStaticMeshActor* Box(const FString& Label, const FVector& Center, const FVector& Size, const FRotator& Rotation = FRotator::ZeroRotator);

	/** Stairs from Start (bottom of first step) rising by RiseTotal over RunTotal along Direction (unit X or Y). */
	void Stairs(const FString& Label, const FVector& Start, const FVector& Direction, float RunTotal, float RiseTotal, float Width);

	AMeridianInteractableActor* Interactable(const FString& Label, const FVector& Center, const FVector& Size, const FString& ActionText,
		const FString& TargetName, TArray<FMeridianGameplayAction> Actions);

	AMeridianObjectiveVolume* Volume(const FString& Label, const FVector& Center, const FVector& Extent, TArray<FMeridianGameplayAction> Actions);

	AMeridianArrivalPoint* Arrival(const FVector& Location, float Yaw, FGameplayTag ArrivalId);

	/** Saves the map package; returns false on failure. The world is destroyed afterwards. */
	bool Save();

	UWorld* GetWorld() const { return World; }

private:
	FString PackageName;
	UWorld* World = nullptr;
};

/** Action shorthands for map layouts. */
namespace MeridianGraybox
{
	FMeridianGameplayAction StartQuest(UMeridianQuestDefinition* Quest, bool bRequired = false);
	FMeridianGameplayAction Objective(UMeridianQuestDefinition* Quest, const TCHAR* ObjectiveId, bool bRequired = true);
	FMeridianGameplayAction Dialogue(UMeridianDialogueDefinition* Dialogue);
	FMeridianGameplayAction Travel(FGameplayTag WorldId);
	FMeridianGameplayAction Message(const TCHAR* Text);
	FMeridianGameplayAction Save();
	FMeridianGameplayAction RestoreCharges();
	FMeridianDialogueCondition ObjectiveDone(UMeridianQuestDefinition* Quest, const TCHAR* ObjectiveId);
	FMeridianDialogueCondition WorldStateTrue(const TCHAR* Key);
}
