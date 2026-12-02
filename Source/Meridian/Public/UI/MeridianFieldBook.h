#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Core/MeridianContentCatalog.h"
#include "Core/MeridianResult.h"
#include "Inventory/MeridianItemDefinition.h"
#include "Quest/MeridianQuestDefinition.h"
#include "Quest/MeridianQuestTypes.h"
#include "Train/MeridianTrainTypes.h"
#include "MeridianFieldBook.generated.h"

struct FMeridianSaveData;
struct FMeridianGameplayAction;
class AActor;
class UWorld;

/**
 * The Field Book (decision 0021): the player screens of ProjectBrief/DESIGN/04_UI_UX.md that the game did not have yet —
 * Journal, Inventory, Map, Train panel and Hub console — as one paused book with tabs. Everything shown is built here
 * from the save and the authored definitions, as plain data the menu draws and the tests and autoplay read.
 */
UENUM(BlueprintType)
enum class EMeridianFieldBookTab : uint8
{
	Journal,
	Inventory,
	Map,
	Train,
	Console UMETA(DisplayName = "Hub console")
};

struct FMeridianJournalObjective
{
	FText Text;
	EMeridianObjectiveState State = EMeridianObjectiveState::Locked;
	bool bOptional = false;
};

struct FMeridianJournalQuest
{
	FName QuestId;
	FText Title;
	FText Summary;
	FText WorldName;
	int32 Chapter = 0;
	EMeridianQuestCategory Category = EMeridianQuestCategory::Main;
	EMeridianQuestState State = EMeridianQuestState::NotStarted;
	bool bTracked = false;
	/** The current stage's objectives (active quests); empty for finished ones. */
	TArray<FMeridianJournalObjective> Objectives;
};

/** One titled line: a piece of evidence, a decision, a species, a carriage, a passenger. */
struct FMeridianJournalLine
{
	FText Title;
	FText Detail;
};

struct FMeridianJournalView
{
	/** The tracked quest first, then main before side, in chapter order. */
	TArray<FMeridianJournalQuest> Active;
	TArray<FMeridianJournalQuest> Completed;
	TArray<FMeridianJournalQuest> Failed;
	/** Clues, newest first, with the world they came from. */
	TArray<FMeridianJournalLine> Evidence;
	/** The choices the player made, in their own words (the dialogue line they chose). */
	TArray<FMeridianJournalLine> Decisions;
	/** Species observed with Field Ecology / Field Study and how sure the record is. */
	TArray<FMeridianJournalLine> Dossiers;
	/** The people the Wayfinder has come to know. */
	TArray<FMeridianJournalLine> People;
};

struct FMeridianInventoryFilter
{
	/** Unset: every category. */
	TOptional<EMeridianItemCategory> Category;
	/** Case-insensitive; matches the name or the description. */
	FString Search;
};

struct FMeridianInventoryRow
{
	FName ItemId;
	FText Name;
	FText Description;
	FText CategoryName;
	EMeridianItemCategory Category = EMeridianItemCategory::QuestEvidence;
	int32 Quantity = 0;
	int32 MaxStack = 1;
	bool bStored = false;
};

struct FMeridianInventoryView
{
	TArray<FMeridianInventoryRow> Carried;
	TArray<FMeridianInventoryRow> Stored;
	/** Items move between the pack and the Meridian's storage only in the Meridian. */
	bool bAtStorage = false;
	/** Rows before the filter (so the screen can say "2 of 3 shown"). */
	int32 UnfilteredCount = 0;
};

UENUM(BlueprintType)
enum class EMeridianMapMarkerKind : uint8
{
	Arrival,
	Landmark,
	Gate,
	/** Completes an objective of the tracked quest. */
	Objective
};

struct FMeridianMapMarker
{
	FVector Location = FVector::ZeroVector;
	FText Label;
	EMeridianMapMarkerKind Kind = EMeridianMapMarkerKind::Landmark;
};

struct FMeridianMapView
{
	FText WorldName;
	FVector PlayerLocation = FVector::ZeroVector;
	float PlayerYaw = 0.0f;
	/** Covers the player and every marker, with a margin. */
	FBox Bounds = FBox(ForceInit);
	TArray<FMeridianMapMarker> Markers;
	/** "Talk to Mara: 42 m north-east" for each objective marker, nearest first (also the map's text alternative). */
	TArray<FText> Directions;
	int32 Discovered = 0;
	int32 Landmarks = 0;
};

struct FMeridianTrainView
{
	bool bUnlocked = false;
	/** Every carriage the train can carry; Detail says whether it is coupled. */
	TArray<FMeridianJournalLine> Carriages;
	int32 CoupledCount = 0;
	EMeridianPowerPreset Preset = EMeridianPowerPreset::Balanced;
	FText PresetText;
	TArray<FMeridianJournalLine> Passengers;
	int32 CrewTrust = 0;
	FText Route;
	/** The power plan can be set from the book while aboard (in The Last Train Home). */
	bool bCanCommand = false;
};

struct FMeridianConsoleRoute
{
	FGameplayTag WorldId;
	FText Name;
	int32 Chapter = 0;
	FText Status;
	bool bOpen = false;
	bool bHere = false;
	int32 MainDone = 0;
	int32 MainTotal = 0;
};

struct FMeridianConsoleView
{
	/** Every world in chapter order, the Meridian included. */
	TArray<FMeridianConsoleRoute> Routes;
	/** Quests whose prerequisites are complete but that have not started: where to go next. */
	TArray<FMeridianJournalLine> Leads;
	/** Restored hub rooms. */
	TArray<FText> Rooms;
	/** The outcomes the station keeps track of (anchors, chapter outcomes, crew trust, the trial time). */
	TArray<FMeridianJournalLine> Status;
};

namespace MeridianFieldBook
{
	/** A readable title from a stable ID: "Quest.W03.PlanBeneathThePlan" -> "Plan Beneath the Plan", "TalkToMara" -> "Talk to Mara". */
	MERIDIAN_API FString ReadableId(const FString& Id);

	/** "Archive Sequence" and one sentence on what the clue says; unknown IDs fall back to ReadableId. */
	MERIDIAN_API FText EvidenceTitle(FName EvidenceId);
	MERIDIAN_API FText EvidenceDetail(FName EvidenceId);
	/** True when the evidence table has an entry for EvidenceId (tests: every authored clue has words). */
	MERIDIAN_API bool HasEvidenceText(FName EvidenceId);

	/** The world an ID belongs to by its chapter segment ("Evidence.W03.FloorPlan" -> The House That Remembers). */
	MERIDIAN_API FText WorldNameForId(const FMeridianContentCatalog& Catalog, FName Id);

	/** The dialogue line the player chose that set a choice flag (or Convergence_Choice), quoted; empty if none matches. */
	MERIDIAN_API FText ChosenLine(const FMeridianContentCatalog& Catalog, FName Key, FName Value);

	MERIDIAN_API FMeridianJournalView BuildJournal(const FMeridianSaveData& Save, const FMeridianContentCatalog& Catalog);
	MERIDIAN_API FMeridianInventoryView BuildInventory(const FMeridianSaveData& Save, const FMeridianContentCatalog& Catalog, const FMeridianInventoryFilter& Filter);
	MERIDIAN_API FMeridianTrainView BuildTrain(const FMeridianSaveData& Save);
	MERIDIAN_API FMeridianConsoleView BuildConsole(const FMeridianSaveData& Save, const FMeridianContentCatalog& Catalog);

	/** "42 m north-east" (+X is north, +Y is east), with "above" or "below" past three metres of height. */
	MERIDIAN_API FText DirectionText(const FVector& From, const FVector& To);

	/** The objective of Tracked that Actions would complete and that is still open, or NAME_None. */
	MERIDIAN_API FName OpenObjectiveIn(const TArray<FMeridianGameplayAction>& Actions, const FMeridianSaveData& Save, const UMeridianQuestDefinition* Tracked);

	/** The save ID of a landmark: "<world segment>.<actor name>" ("W01.ArchiveSeal"). */
	MERIDIAN_API FName DiscoveryId(const FMeridianSaveData& Save, const AActor& Actor);

	/** Landmarks within this distance of the player are discovered (and stay discovered in the save). */
	constexpr float DiscoveryRadius = 1500.0f;

	/** Marks the landmarks near Location discovered; returns how many were new. */
	MERIDIAN_API int32 UpdateDiscovery(const UWorld& World, const FVector& Location, FMeridianSaveData& Save);

	/** The map of World around Player: arrival points, discovered landmarks, gates and the tracked quest's open objectives. */
	MERIDIAN_API FMeridianMapView BuildMap(const UWorld& World, const AActor* Player, const FMeridianSaveData& Save, const FMeridianContentCatalog& Catalog);

	/** Objectives with this ID are completed by opening the journal (the prologue's "learn the journal" step). */
	MERIDIAN_API FName ReviewJournalObjective();

	/**
	 * Player-facing names. UMETA(DisplayName) exists only in the editor, so a packaged game would show raw enum names;
	 * these are the names everywhere.
	 */
	MERIDIAN_API FText TabName(EMeridianFieldBookTab Tab);
	MERIDIAN_API FText CategoryName(EMeridianItemCategory Category);
	MERIDIAN_API FText QuestCategoryName(EMeridianQuestCategory Category);
	MERIDIAN_API FText PresetName(EMeridianPowerPreset Preset);
}

/** Builds the Field Book's views for the active profile and carries out what the book can do (track, store, take, set power). */
UCLASS()
class MERIDIAN_API UMeridianFieldBookSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	/** Every authored definition, loaded on first use and kept alive. */
	const FMeridianContentCatalog& GetCatalog();

	FMeridianJournalView GetJournal();
	FMeridianInventoryView GetInventory(const FMeridianInventoryFilter& Filter);
	FMeridianMapView GetMap();
	FMeridianTrainView GetTrain();
	FMeridianConsoleView GetConsole();

	/** Makes an active quest the tracked one (the HUD follows it). */
	FMeridianResult TrackQuest(FName QuestId);

	/** Moves one stack between the pack and the Meridian's storage (only in the Meridian). */
	FMeridianResult StoreItem(FName ItemId);
	FMeridianResult TakeItem(FName ItemId);

	/** Sets the train's power plan (only aboard, as the engine panel and Train Command do). */
	FMeridianResult ChoosePowerPreset(EMeridianPowerPreset Preset);

	/** The journal was opened: completes an open "Review Journal" objective. */
	void NoteJournalOpened();

private:
	FMeridianSaveData* Profile() const;
	const UMeridianItemDefinition* FindItem(FName ItemId);

	bool bCatalogLoaded = false;
	FMeridianContentCatalog Catalog;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UObject>> LoadedDefinitions;
};
