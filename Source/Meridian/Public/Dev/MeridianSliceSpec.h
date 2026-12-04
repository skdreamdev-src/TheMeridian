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
 * The campaign content built so far, as code: the single source used by the automation tests and by the
 * generator that writes the real data assets.
 *  - Prologue + chapter 1, Echoes vertical slice: Docs/Design/W01_Echoes_Slice_Data.md
 *  - Chapter 2, Last Signal: Docs/Design/W02_LastSignal_Data.md
 *  - Chapter 3, The House That Remembers: Docs/Design/W03_House_Data.md
 *  - Chapter 4, Wild Earth: Docs/Design/W04_WildEarth_Data.md
 *  - Chapter 5, Project Deep Blue: Docs/Design/W05_DeepBlue_Data.md
 *  - Chapter 6, The Last Train Home: Docs/Design/W06_LastTrain_Data.md
 *  - Chapter 7, Dreamwalker: Docs/Design/W07_Dreamwalker_Data.md
 *  - Chapter 8, Primeval: Docs/Design/W08_Primeval_Data.md
 *  - The finale, The Convergence: Docs/Design/Finale_Convergence_Data.md
 */
struct MERIDIAN_API FMeridianSliceContent
{
	UMeridianWorldDefinition* Hub = nullptr;
	UMeridianWorldDefinition* Echoes = nullptr;
	UMeridianWorldDefinition* LastSignal = nullptr;
	/** Chapter 3's gate: defined so the hub can show it locked and 2.4 can unlock it; its map comes with chapter 3. */
	UMeridianWorldDefinition* House = nullptr;
	/** Chapter 4's gate (locked until 3.4; its map comes with chapter 4). */
	UMeridianWorldDefinition* WildEarth = nullptr;
	/** Chapter 5's gate (locked until 4.4; its map comes with chapter 5). */
	UMeridianWorldDefinition* DeepBlue = nullptr;
	/** Chapter 6's gate (locked until 5.4; its map comes with chapter 6). */
	UMeridianWorldDefinition* LastTrain = nullptr;
	/** Chapter 7's gate (locked until 6.4; its map comes with chapter 7). */
	UMeridianWorldDefinition* Dreamwalker = nullptr;
	/** Chapter 8's gate (locked until 7.4; its map comes with chapter 8). */
	UMeridianWorldDefinition* Primeval = nullptr;

	UMeridianItemDefinition* AnchorFragment = nullptr;
	UMeridianItemDefinition* SurveyNotes = nullptr;
	UMeridianItemDefinition* PowerCell = nullptr;

	UMeridianQuestDefinition* StationBetween = nullptr;
	UMeridianQuestDefinition* RootsThroughStone = nullptr;
	UMeridianQuestDefinition* FloodedArchive = nullptr;
	UMeridianQuestDefinition* ObservatoryBelow = nullptr;
	UMeridianQuestDefinition* ReturnToMeridian = nullptr;
	UMeridianQuestDefinition* MissingSurveyNotes = nullptr;

	// Chapter 2 — Last Signal
	UMeridianQuestDefinition* DistrictWithoutName = nullptr;     // 2.1
	UMeridianQuestDefinition* BlindTheWatchers = nullptr;        // 2.2
	UMeridianQuestDefinition* RelayTower = nullptr;              // 2.3
	UMeridianQuestDefinition* RouteThatShouldNotExist = nullptr; // 2.4
	UMeridianQuestDefinition* SurvivorSignal = nullptr;          // side

	// Chapter 3 — The House That Remembers
	UMeridianQuestDefinition* TheInheritance = nullptr;          // 3.1
	UMeridianQuestDefinition* ThreeRoomsOneDoor = nullptr;       // 3.2
	UMeridianQuestDefinition* MissingOccupant = nullptr;         // 3.3
	UMeridianQuestDefinition* PlanBeneathThePlan = nullptr;      // 3.4
	UMeridianQuestDefinition* RecordedMessages = nullptr;        // side

	// Chapter 4 — Wild Earth
	UMeridianQuestDefinition* BrokenCorridor = nullptr;          // 4.1
	UMeridianQuestDefinition* QuietWater = nullptr;              // 4.2
	UMeridianQuestDefinition* FieldStation = nullptr;            // 4.3
	UMeridianQuestDefinition* PatternInTracks = nullptr;         // 4.4
	UMeridianQuestDefinition* InjuredCurlew = nullptr;           // side

	// Chapter 5 — Project Deep Blue
	UMeridianQuestDefinition* DescentWindow = nullptr;           // 5.1
	UMeridianQuestDefinition* SilentCity = nullptr;              // 5.2
	UMeridianQuestDefinition* HullOfTheAncients = nullptr;       // 5.3
	UMeridianQuestDefinition* SignalBelow = nullptr;             // 5.4
	UMeridianQuestDefinition* LostProbe = nullptr;               // side
	UMeridianQuestDefinition* RuinChamber = nullptr;             // side (reached only by swimming)

	// Chapter 6 — The Last Train Home
	UMeridianQuestDefinition* TheYard = nullptr;                 // 6.1
	UMeridianQuestDefinition* Passengers = nullptr;              // 6.2
	UMeridianQuestDefinition* BrokenInterchange = nullptr;       // 6.3
	UMeridianQuestDefinition* MovingSanctuary = nullptr;         // 6.4
	UMeridianQuestDefinition* StationCache = nullptr;            // side
	// Chapter 7 — Dreamwalker
	UMeridianQuestDefinition* FloatingSea = nullptr;             // 7.1
	UMeridianQuestDefinition* InvertedGarden = nullptr;          // 7.2
	UMeridianQuestDefinition* MirrorCity = nullptr;              // 7.3
	UMeridianQuestDefinition* ConvergenceInterface = nullptr;    // 7.4
	UMeridianQuestDefinition* SymbolicMemories = nullptr;
	UMeridianQuestDefinition* TurningRoom = nullptr;             // side: real gravity and the time trial (decision 0018)        // side
	// Chapter 8 — Primeval: The Lost Kingdom
	UMeridianQuestDefinition* BeforeTheMap = nullptr;            // 8.1
	UMeridianQuestDefinition* HerdsAtTheRiver = nullptr;         // 8.2
	UMeridianQuestDefinition* BasinStation = nullptr;            // 8.3
	UMeridianQuestDefinition* OldestAnchor = nullptr;            // 8.4
	UMeridianQuestDefinition* GuardianOfTheBasin = nullptr;      // 8.5
	UMeridianQuestDefinition* ResearchDrone = nullptr;           // side
	UMeridianQuestDefinition* BasinRoster = nullptr;             // side: the three named species not in the first slice (decision 0019)
	// One more side mission per world, from each world's optional-content list (decision 0022)
	UMeridianQuestDefinition* ArtifactProvenance = nullptr;
	UMeridianQuestDefinition* HiddenBroadcast = nullptr;
	UMeridianQuestDefinition* ObjectHistories = nullptr;
	UMeridianQuestDefinition* NestSurvey = nullptr;
	UMeridianQuestDefinition* SpecimenLog = nullptr;
	UMeridianQuestDefinition* DriversLog = nullptr;
	UMeridianQuestDefinition* CartographerSketches = nullptr;
	UMeridianQuestDefinition* FossilMap = nullptr;
	// The rest of the optional-content lists (decision 0024)
	UMeridianQuestDefinition* ExpeditionCaches = nullptr;
	UMeridianQuestDefinition* DroneSalvage = nullptr;
	UMeridianQuestDefinition* ClockMechanism = nullptr;
	UMeridianQuestDefinition* HabitatRestoration = nullptr;
	UMeridianQuestDefinition* SubmersibleRepair = nullptr;
	UMeridianQuestDefinition* MaintenanceLog = nullptr;
	UMeridianQuestDefinition* EnvironmentTracks = nullptr;
	// Finale — The Convergence (in The Meridian)
	UMeridianQuestDefinition* Convergence = nullptr;

	UMeridianAbilityDefinition* MemoryVision = nullptr;
	UMeridianAbilityDefinition* SignalHijack = nullptr;
	UMeridianAbilityDefinition* SpatialEcho = nullptr;
	UMeridianAbilityDefinition* FieldEcology = nullptr;
	UMeridianAbilityDefinition* EchoPulse = nullptr;
	UMeridianAbilityDefinition* TrainCommand = nullptr;
	UMeridianAbilityDefinition* DreamRules = nullptr;
	UMeridianAbilityDefinition* FieldStudy = nullptr;
	UMeridianDialogueDefinition* KeeperIntro = nullptr;
	UMeridianDialogueDefinition* MaraIntro = nullptr;
	UMeridianDialogueDefinition* RouteChoice = nullptr;
	UMeridianDialogueDefinition* Reflection = nullptr;
	UMeridianDialogueDefinition* StationChoice = nullptr;
	UMeridianDialogueDefinition* ConvergenceDecision = nullptr;
	/** Chapter outcomes (decision 0016): what the Wayfinder protects in Echoes, where Last Signal's power goes, the House's last memory. */
	UMeridianDialogueDefinition* ArchiveChoice = nullptr;
	UMeridianDialogueDefinition* DistrictPower = nullptr;
	UMeridianDialogueDefinition* MemoryThread = nullptr;

	/** Audio states are only built when their sounds exist (see BuildSlice). */
	UMeridianAudioStateDefinition* HubAudio = nullptr;
	UMeridianAudioStateDefinition* EchoesAudio = nullptr;
	UMeridianAudioStateDefinition* LastSignalAudio = nullptr;
	UMeridianAudioStateDefinition* LastSignalAlertAudio = nullptr;
	UMeridianAudioStateDefinition* HouseAudio = nullptr;
	UMeridianAudioStateDefinition* HousePressureAudio = nullptr;
	UMeridianAudioStateDefinition* WildEarthAudio = nullptr;
	UMeridianAudioStateDefinition* DeepBlueAudio = nullptr;
	UMeridianAudioStateDefinition* UnderwaterAudio = nullptr;
	UMeridianAudioStateDefinition* LastTrainAudio = nullptr;
	UMeridianAudioStateDefinition* DreamwalkerAudio = nullptr;
	UMeridianAudioStateDefinition* PrimevalAudio = nullptr;

	TArray<UMeridianQuestDefinition*> MainChain() const;
	FMeridianContentCatalog MakeCatalog() const;
	TArray<UObject*> AllObjects() const;
};

namespace MeridianSlice
{
	/** Builds the whole slice. With bIncludeAudio false the audio states are left null. */
	MERIDIAN_API FMeridianSliceContent BuildSlice(const FMeridianDefFactory* Factory, bool bIncludeAudio = true);

	/** A readable title from a stable ID: "Quest.W03.PlanBeneathThePlan" -> "Plan Beneath the Plan", "TalkToMara" -> "Talk to Mara". */
	MERIDIAN_API FString ReadableTitle(const FString& Id);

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
	MERIDIAN_API UMeridianAbilityDefinition* MakeSignalHijack(const FMeridianDefFactory* Factory = nullptr);
	MERIDIAN_API UMeridianAbilityDefinition* MakeSpatialEcho(const FMeridianDefFactory* Factory = nullptr);
	MERIDIAN_API UMeridianAbilityDefinition* MakeFieldEcology(const FMeridianDefFactory* Factory = nullptr);
	MERIDIAN_API UMeridianAbilityDefinition* MakeEchoPulse(const FMeridianDefFactory* Factory = nullptr);

	MERIDIAN_API FMeridianAudioLayerDef Layer(const TCHAR* LayerId, EMeridianAudioBus Bus, const TCHAR* SoundName, float Volume);
	MERIDIAN_API UMeridianAudioStateDefinition* MakeAudioState(const TCHAR* StateId, FGameplayTag WorldId, TArray<FMeridianAudioLayerDef> Layers,
		float FadeIn, float FadeOut, const FMeridianDefFactory* Factory = nullptr);
	MERIDIAN_API UMeridianAudioStateDefinition* MakeHubAudio(const FMeridianDefFactory* Factory = nullptr);
	MERIDIAN_API UMeridianAudioStateDefinition* MakeEchoesAudio(const FMeridianDefFactory* Factory = nullptr);

	/** Where generated sounds live: /Game/Core/Audio/<Folder>/<Name>.<Name> (default folder: Slice). */
	MERIDIAN_API FString SoundPath(const TCHAR* SoundName, const TCHAR* Folder = TEXT("Slice"));
}

#endif // WITH_EDITOR || WITH_DEV_AUTOMATION_TESTS
