#include "Core/MeridianGameplayTags.h"

namespace MeridianTags
{
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(World_W00_Meridian, "World.W00.Meridian", "The Meridian: persistent hub between the eight worlds.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(World_W01_Echoes, "World.W01.Echoes", "World 1: Echoes of the Forgotten.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(World_W02_LastSignal, "World.W02.LastSignal", "World 2: Last Signal.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(World_W03_House, "World.W03.House", "World 3: The House That Remembers.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(World_W04_WildEarth, "World.W04.WildEarth", "World 4: Wild Earth.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(World_W05_DeepBlue, "World.W05.DeepBlue", "World 5: Project Deep Blue.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(World_W06_LastTrain, "World.W06.LastTrain", "World 6: The Last Train Home.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(World_W07_Dreamwalker, "World.W07.Dreamwalker", "World 7: Dreamwalker.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(World_W08_Primeval, "World.W08.Primeval", "World 8: Primeval: The Lost Kingdom.");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Arrival_Hub_Main, "Arrival.Hub.Main", "Meridian Arrival Concourse: new game spawn and default return point.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Arrival_W01_CanopyApproach, "Arrival.W01.CanopyApproach", "Echoes of the Forgotten: Canopy Approach entry.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Arrival_W02_Entry, "Arrival.W02.Entry", "Last Signal: Transit Underpass entry (chapter 2).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Arrival_W03_Entry, "Arrival.W03.Entry", "The House That Remembers: front hall (chapter 3).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Arrival_W04_Entry, "Arrival.W04.Entry", "Wild Earth: forest edge (chapter 4).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Arrival_W05_Entry, "Arrival.W05.Entry", "Project Deep Blue: research dock (chapter 5).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Arrival_W06_Entry, "Arrival.W06.Entry", "The Last Train Home: rail yard (chapter 6).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Arrival_W07_Entry, "Arrival.W07.Entry", "Dreamwalker: the floating archipelago (chapter 7).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Arrival_W08_Entry, "Arrival.W08.Entry", "Primeval: entry point (gate locked until chapter 7 is complete; map built with chapter 8).");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ability_MemoryVision, "Ability.MemoryVision", "World 1 signature ability.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ability_SignalHijack, "Ability.SignalHijack", "World 2 signature ability.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ability_SpatialEcho, "Ability.SpatialEcho", "World 3 signature ability.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ability_FieldEcology, "Ability.FieldEcology", "World 4 signature ability.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ability_EchoPulse, "Ability.EchoPulse", "World 5 signature ability.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ability_TrainCommand, "Ability.TrainCommand", "World 6 signature ability (decision 0001, C9).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ability_DreamRules, "Ability.DreamRules", "World 7 signature ability.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ability_FieldStudy, "Ability.FieldStudy", "World 8 signature ability.");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(AbilityTarget_MemoryAnchor, "AbilityTarget.MemoryAnchor", "Designed Memory Vision anchor object (Echoes: Memory Vision only triggers at these).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(AbilityTarget_SignalNode, "AbilityTarget.SignalNode", "Hackable network node (Last Signal: Signal Hijack targets these).");

	TArray<FGameplayTag> GetAllWorldIds()
	{
		return {
			World_W00_Meridian.GetTag(),
			World_W01_Echoes.GetTag(),
			World_W02_LastSignal.GetTag(),
			World_W03_House.GetTag(),
			World_W04_WildEarth.GetTag(),
			World_W05_DeepBlue.GetTag(),
			World_W06_LastTrain.GetTag(),
			World_W07_Dreamwalker.GetTag(),
			World_W08_Primeval.GetTag()
		};
	}

	TArray<FGameplayTag> GetAllAbilityIds()
	{
		return {
			Ability_MemoryVision.GetTag(),
			Ability_SignalHijack.GetTag(),
			Ability_SpatialEcho.GetTag(),
			Ability_FieldEcology.GetTag(),
			Ability_EchoPulse.GetTag(),
			Ability_TrainCommand.GetTag(),
			Ability_DreamRules.GetTag(),
			Ability_FieldStudy.GetTag()
		};
	}
}
