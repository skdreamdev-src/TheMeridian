#pragma once

#include "CoreMinimal.h"

#if WITH_EDITOR || WITH_DEV_AUTOMATION_TESTS

#include "Ability/MeridianAbilityDefinition.h"
#include "Audio/MeridianAudioStateDefinition.h"
#include "Core/MeridianContentCatalog.h"
#include "Dialogue/MeridianDialogueDefinition.h"
#include "Inventory/MeridianItemDefinition.h"
#include "Quest/MeridianQuestDefinition.h"
#include "World/MeridianWorldDefinition.h"

/**
 * Creates one definition object. The editor content generator (MeridianEditor) puts each definition
 * in its own package at AssetPath; tests use the transient package (factory = nullptr).
 */
using FMeridianDefFactory = TFunction<UObject*(UClass* Class, const FString& AssetPath)>;

/**
 * The Echoes vertical-slice content (Docs/Design/W01_Echoes_Slice_Data.md) as code: the single source
 * used by the automation tests and by the generator that writes the real data assets.
 */
struct MERIDIAN_API FMeridianSliceContent
{
	UMeridianWorldDefinition* Hub = nullptr;
	UMeridianWorldDefinition* Echoes = nullptr;
	UMeridianWorldDefinition* LastSignal = nullptr;

	UMeridianItemDefinition* AnchorFragment = nullptr;
	UMeridianItemDefinition* SurveyNotes = nullptr;

	UMeridianQuestDefinition* StationBetween = nullptr;
	UMeridianQuestDefinition* RootsThroughStone = nullptr;
	UMeridianQuestDefinition* FloodedArchive = nullptr;
	UMeridianQuestDefinition* ObservatoryBelow = nullptr;
	UMeridianQuestDefinition* ReturnToMeridian = nullptr;
	UMeridianQuestDefinition* MissingSurveyNotes = nullptr;

	UMeridianAbilityDefinition* MemoryVision = nullptr;
	UMeridianDialogueDefinition* KeeperIntro = nullptr;

	/** Audio states are only built when their sounds exist (see BuildSlice). */
	UMeridianAudioStateDefinition* HubAudio = nullptr;
	UMeridianAudioStateDefinition* EchoesAudio = nullptr;

	TArray<UMeridianQuestDefinition*> MainChain() const;
	FMeridianContentCatalog MakeCatalog() const;
	TArray<UObject*> AllObjects() const;
};

namespace MeridianSlice
{
	/** Builds the whole slice. With bIncludeAudio false the audio states are left null. */
	MERIDIAN_API FMeridianSliceContent BuildSlice(const FMeridianDefFactory* Factory, bool bIncludeAudio = true);

	// Individual builders (Factory = nullptr creates transient objects).
	MERIDIAN_API FMeridianObjectiveDef Objective(const TCHAR* Id, bool bOptional = false);
	MERIDIAN_API FMeridianQuestStageDef Stage(const TCHAR* StageId, TArray<FMeridianObjectiveDef> Objectives);
	MERIDIAN_API UMeridianQuestDefinition* MakeQuestDef(const TCHAR* QuestId, FGameplayTag WorldId, EMeridianQuestCategory Category,
		TArray<FName> Prerequisites, TArray<FMeridianQuestStageDef> Stages, const FMeridianDefFactory* Factory = nullptr);
	MERIDIAN_API UMeridianItemDefinition* MakeItemDef(const TCHAR* ItemId, EMeridianItemCategory Category, int32 MaxStack,
		const FMeridianDefFactory* Factory = nullptr);
	MERIDIAN_API UMeridianWorldDefinition* MakeWorldDef(FGameplayTag WorldId, int32 Chapter, const TCHAR* DisplayName, const TCHAR* MapPath,
		FGameplayTag ArrivalId, const TCHAR* LockedExplanation, const FMeridianDefFactory* Factory = nullptr);

	MERIDIAN_API FMeridianDialogueNode Line(const TCHAR* NodeId, const TCHAR* Text, const TCHAR* Next = nullptr,
		const TCHAR* Speaker = TEXT("Character.StationKeeper"));
	MERIDIAN_API FMeridianDialogueChoice Choice(const TCHAR* ChoiceId, const TCHAR* Next = nullptr);
	MERIDIAN_API UMeridianDialogueDefinition* MakeKeeperIntro(const FMeridianDefFactory* Factory = nullptr);
	MERIDIAN_API UMeridianAbilityDefinition* MakeMemoryVision(const FMeridianDefFactory* Factory = nullptr);

	MERIDIAN_API FMeridianAudioLayerDef Layer(const TCHAR* LayerId, EMeridianAudioBus Bus, const TCHAR* SoundName, float Volume);
	MERIDIAN_API UMeridianAudioStateDefinition* MakeAudioState(const TCHAR* StateId, FGameplayTag WorldId, TArray<FMeridianAudioLayerDef> Layers,
		float FadeIn, float FadeOut, const FMeridianDefFactory* Factory = nullptr);
	MERIDIAN_API UMeridianAudioStateDefinition* MakeHubAudio(const FMeridianDefFactory* Factory = nullptr);
	MERIDIAN_API UMeridianAudioStateDefinition* MakeEchoesAudio(const FMeridianDefFactory* Factory = nullptr);

	/** Where generated sounds live: /Game/Core/Audio/Slice/<Name>.<Name>. */
	MERIDIAN_API FString SoundPath(const TCHAR* SoundName);
}

#endif // WITH_EDITOR || WITH_DEV_AUTOMATION_TESTS
