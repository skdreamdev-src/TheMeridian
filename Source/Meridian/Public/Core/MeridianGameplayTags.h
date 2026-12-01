#pragma once

#include "NativeGameplayTags.h"

/**
 * Stable native IDs (ProjectBrief/TECHNICAL/02_System_Contracts.md, "Stable IDs").
 * These strings are written into save files. Renaming one requires a save migration (Docs/SAVE_SCHEMA.md).
 */
namespace MeridianTags
{
	// Worlds (chapter order; W00 is the hub)
	MERIDIAN_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(World_W00_Meridian);
	MERIDIAN_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(World_W01_Echoes);
	MERIDIAN_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(World_W02_LastSignal);
	MERIDIAN_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(World_W03_House);
	MERIDIAN_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(World_W04_WildEarth);
	MERIDIAN_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(World_W05_DeepBlue);
	MERIDIAN_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(World_W06_LastTrain);
	MERIDIAN_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(World_W07_Dreamwalker);
	MERIDIAN_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(World_W08_Primeval);

	// Arrival points (only those needed by the active milestone)
	MERIDIAN_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Arrival_Hub_Main);
	MERIDIAN_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Arrival_W01_CanopyApproach);
	MERIDIAN_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Arrival_W02_Entry);
	MERIDIAN_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Arrival_W03_Entry);
	MERIDIAN_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Arrival_W04_Entry);
	MERIDIAN_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Arrival_W05_Entry);
	MERIDIAN_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Arrival_W06_Entry);
	MERIDIAN_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Arrival_W07_Entry);
	MERIDIAN_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Arrival_W08_Entry);

	// Signature abilities (one per world)
	MERIDIAN_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Ability_MemoryVision);
	MERIDIAN_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Ability_SignalHijack);
	MERIDIAN_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Ability_SpatialEcho);
	MERIDIAN_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Ability_FieldEcology);
	MERIDIAN_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Ability_EchoPulse);
	MERIDIAN_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Ability_TrainCommand);
	MERIDIAN_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Ability_DreamRules);
	MERIDIAN_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Ability_FieldStudy);

	// Ability target kinds (tags an actor carries to be a valid ability target)
	MERIDIAN_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(AbilityTarget_MemoryAnchor);
	MERIDIAN_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(AbilityTarget_SignalNode);

	/** All nine world IDs in chapter order (index 0 = The Meridian hub). */
	MERIDIAN_API TArray<FGameplayTag> GetAllWorldIds();

	/** All eight signature ability IDs in chapter order. */
	MERIDIAN_API TArray<FGameplayTag> GetAllAbilityIds();
}
