#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Engine/World.h"
#include "Game/MeridianGameplayActions.h"
#include "Game/MeridianInteractableActor.h"
#include "Stealth/MeridianStealthTypes.h"
#include "Ecology/MeridianEcologyTypes.h"
#include "Dream/MeridianDreamTypes.h"

class AMeridianArrivalPoint;
class AMeridianDreamField;
class AMeridianDreamMatter;
class AMeridianHazardVolume;
class AMeridianRoomStateActor;
class AMeridianWildlife;
class AMeridianWaterVolume;
class AMeridianSonarTarget;
class AMeridianSecurityDetector;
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

	/** An imported static mesh (ContentPath, e.g. /Game/Props/Meridian/SM_MeridianGateRing) placed by its pivot. */
	AStaticMeshActor* Mesh(const FString& Label, const FString& ContentPath, const FVector& Location, const FRotator& Rotation = FRotator::ZeroRotator,
		const FVector& Scale = FVector::OneVector);

	/** Stairs from Start (bottom of first step) rising by RiseTotal over RunTotal along Direction (unit X or Y). */
	void Stairs(const FString& Label, const FVector& Start, const FVector& Direction, float RunTotal, float RiseTotal, float Width);

	AMeridianInteractableActor* Interactable(const FString& Label, const FVector& Center, const FVector& Size, const FString& ActionText,
		const FString& TargetName, TArray<FMeridianGameplayAction> Actions);

	/** An interactable of a subclass (signal node, door, power switch). */
	template <typename T>
	T* InteractableOf(const FString& Label, const FVector& Center, const FVector& Size, const FString& ActionText, const FString& TargetName,
		TArray<FMeridianGameplayAction> Actions = {})
	{
		T* Actor = World->SpawnActor<T>(T::StaticClass(), FTransform(FRotator::ZeroRotator, Center, Size / 100.0f));
		ConfigureInteractable(Actor, Label, ActionText, TargetName, MoveTemp(Actions));
		return Actor;
	}

	/** Security camera or drone at Location facing Yaw; a detected player is returned to Recovery. */
	AMeridianSecurityDetector* Detector(const FString& Label, const FVector& Location, float Yaw, const FMeridianDetectorParams& Params,
		const FVector& Recovery, float RecoveryYaw, TSubclassOf<AMeridianSecurityDetector> Class = nullptr);

	/** A wild animal (graybox cylinder of Size) at Location. */
	AMeridianWildlife* Wildlife(const FString& Label, const FVector& Location, const FVector& Size, FName SpeciesId, const FString& SpeciesName,
		const FMeridianWildlifeParams& Params);

	/** Open water: Center/Extent of the volume, SurfaceZ, recovery point and the underwater audio state. */
	AMeridianWaterVolume* Water(const FString& Label, const FVector& Center, const FVector& Extent, float SurfaceZ, const FVector& Recovery,
		FName UnderwaterAudioStateId);

	/** A sonar return (Echo Pulse) of Kind with a description. */
	AMeridianSonarTarget* Sonar(const FString& Label, const FVector& Center, const FVector& Size, uint8 Kind, const FString& Description,
		TArray<FMeridianGameplayAction> RevealActions);

	/** Geometry present in one room state only (removed or added when ChangedWhen passes). */
	AMeridianRoomStateActor* RoomState(const FString& Label, const FVector& Center, const FVector& Size, TArray<FMeridianDialogueCondition> ChangedWhen,
		bool bRemovedByChange);

	/** Powered hazard area; entering it while powered warns and returns the player to Recovery. */
	AMeridianHazardVolume* Hazard(const FString& Label, const FVector& Center, const FVector& Extent, const FString& Warning,
		const FVector& Recovery, float RecoveryYaw);

	AMeridianObjectiveVolume* Volume(const FString& Label, const FVector& Center, const FVector& Extent, TArray<FMeridianGameplayAction> Actions);

	/** A Dream Rules field (no collision) holding gravity and/or time. */
	AMeridianDreamField* DreamField(const FString& Label, FName FieldId, const FVector& Center, const FVector& Extent, bool bGravity, bool bTime);

	/** Loose dream matter of field FieldId, placed by Rule (its resting state is applied at begin play). */
	AMeridianDreamMatter* DreamMatter(const FString& Label, FName FieldId, const FString& DisplayName, const FMeridianDreamMatterRule& Rule);

	AMeridianArrivalPoint* Arrival(const FVector& Location, float Yaw, FGameplayTag ArrivalId);

	/** Any actor class at Location with Scale; labelled and tagged with Label (gravity plates, room bounds). */
	template <typename T>
	T* ActorOf(const FString& Label, const FVector& Location, const FVector& Scale = FVector::OneVector)
	{
		T* Actor = World->SpawnActor<T>(T::StaticClass(), FTransform(FRotator::ZeroRotator, Location, Scale));
		Actor->SetActorLabel(Label);
		Actor->Tags.Add(FName(*Label));
		return Actor;
	}

	/** Saves the map package; returns false on failure. The world is destroyed afterwards. */
	bool Save();

	UWorld* GetWorld() const { return World; }

private:
	void ConfigureInteractable(AMeridianInteractableActor* Actor, const FString& Label, const FString& ActionText, const FString& TargetName,
		TArray<FMeridianGameplayAction> Actions);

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
	FMeridianDialogueCondition QuestDone(UMeridianQuestDefinition* Quest);
	FMeridianDialogueCondition HasEvidence(FName EvidenceId);
	FMeridianGameplayAction GrantEvidence(const TCHAR* EvidenceId);
	FMeridianGameplayAction MovePlayer(const FVector& Location, float Yaw);
	FMeridianGameplayAction InstallCarriage(const TCHAR* CarriageId);
	FMeridianGameplayAction SetPassenger(const TCHAR* PassengerId, const TCHAR* State);
	FMeridianGameplayAction UnlockAbility(FGameplayTag AbilityId);
	FMeridianDialogueCondition ChoiceIs(const TCHAR* Key, const TCHAR* Value);
	FMeridianDialogueCondition QuestActive(UMeridianQuestDefinition* Quest);
	FMeridianDialogueCondition WorldStateIs(const TCHAR* Key, const TCHAR* Value, bool bNegate = false);
	/** Int world-state Key >= Value (bNegate: below Value). */
	FMeridianDialogueCondition WorldStateAtLeast(const TCHAR* Key, int32 Value, bool bNegate = false);
	FMeridianGameplayAction ShowEpilogue();
	/** A lure: the detector tagged Tag turns toward (or swims to) Point for Seconds. */
	FMeridianGameplayAction DistractDetector(const TCHAR* Tag, const FVector& Point, float Seconds, const TCHAR* SoundPath = nullptr);
	/** Puts the player in the driving seat of the vehicle tagged Tag. */
	FMeridianGameplayAction BoardVehicle(const TCHAR* Tag);
	/** Opens the Field Book on Page (Journal, Inventory, Map, Train, Console). */
	FMeridianGameplayAction OpenFieldBook(const TCHAR* Page);
}
