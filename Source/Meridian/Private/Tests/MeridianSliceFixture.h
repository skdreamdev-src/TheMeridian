#pragma once

#if WITH_DEV_AUTOMATION_TESTS

#include "Tests/MeridianTestHelpers.h"
#include "Ability/MeridianAbilityDefinition.h"
#include "Audio/MeridianAudioStateDefinition.h"
#include "Core/MeridianContentCatalog.h"
#include "Dialogue/MeridianDialogueDefinition.h"
#include "UObject/StrongObjectPtr.h"

/**
 * In-memory Echoes vertical slice. Mirrors Docs/Design/W01_Echoes_Slice_Data.md: when the spec changes,
 * change this fixture (and vice versa) so the playthrough test keeps proving the data design works.
 */
namespace MeridianSlice
{
	// ---- Dialogue -------------------------------------------------------------------------------

	inline FMeridianDialogueNode Line(const TCHAR* NodeId, const TCHAR* Text, const TCHAR* Next = nullptr, const TCHAR* Speaker = TEXT("Character.StationKeeper"))
	{
		FMeridianDialogueNode Node;
		Node.NodeId = NodeId;
		Node.SpeakerId = Speaker ? FName(Speaker) : NAME_None;
		Node.Text = FText::FromString(Text);
		Node.NextNodeId = Next ? FName(Next) : NAME_None;
		return Node;
	}

	inline FMeridianDialogueChoice Choice(const TCHAR* ChoiceId, const TCHAR* Next = nullptr)
	{
		FMeridianDialogueChoice Result;
		Result.ChoiceId = ChoiceId;
		Result.Text = FText::FromString(ChoiceId);
		Result.NextNodeId = Next ? FName(Next) : NAME_None;
		return Result;
	}

	/**
	 * Dialogue.W00.KeeperIntro:
	 *   Greeting -> Question -> { AskGates -> GatesAnswer -> end, AskArchive [Anchor_Echoes_Restored] -> end, Leave -> end }
	 */
	inline UMeridianDialogueDefinition* MakeKeeperIntro()
	{
		UMeridianDialogueDefinition* Dialogue = NewObject<UMeridianDialogueDefinition>(GetTransientPackage());
		Dialogue->DialogueId = TEXT("Dialogue.W00.KeeperIntro");
		Dialogue->WorldId = MeridianTags::World_W00_Meridian;
		Dialogue->StartNodeId = TEXT("Greeting");

		FMeridianDialogueChoice AskGates = Choice(TEXT("AskGates"), TEXT("GatesAnswer"));
		FMeridianDialogueConsequence Flag;
		Flag.Type = EMeridianDialogueConsequenceType::SetChoiceFlag;
		Flag.Key = TEXT("Choice.W00.KeeperFirstTopic");
		Flag.FlagValue = TEXT("Gates");
		FMeridianDialogueConsequence Trust;
		Trust.Type = EMeridianDialogueConsequenceType::AdjustRelationship;
		Trust.Key = TEXT("Character.StationKeeper");
		Trust.RelationshipDelta = 1;
		AskGates.Consequences = { Flag, Trust };

		FMeridianDialogueChoice AskArchive = Choice(TEXT("AskArchive"));
		FMeridianDialogueCondition Restored;
		Restored.Type = EMeridianDialogueConditionType::WorldStateBoolIs;
		Restored.Key = TEXT("Anchor_Echoes_Restored");
		Restored.bBoolValue = true;
		AskArchive.Conditions = { Restored };
		FMeridianDialogueConsequence Evidence;
		Evidence.Type = EMeridianDialogueConsequenceType::RecordEvidence;
		Evidence.Key = TEXT("Evidence.W00.KeeperArchiveAccount");
		AskArchive.Consequences = { Evidence };

		FMeridianDialogueNode Question = Line(TEXT("Question"), TEXT("What do you want to know first?"));
		Question.Choices = { AskGates, AskArchive, Choice(TEXT("Leave")) };

		Dialogue->Nodes = {
			Line(TEXT("Greeting"), TEXT("You made it through. Few do."), TEXT("Question")),
			Question,
			Line(TEXT("GatesAnswer"), TEXT("Only one gate answers right now."))
		};
		return Dialogue;
	}

	// ---- Ability --------------------------------------------------------------------------------

	/** Ability.MemoryVision: Timed 8 s, anchor target required, 2 charges restored at checkpoints, 2 s cooldown, Echoes only. */
	inline UMeridianAbilityDefinition* MakeMemoryVision()
	{
		UMeridianAbilityDefinition* Def = NewObject<UMeridianAbilityDefinition>(GetTransientPackage());
		Def->AbilityId = MeridianTags::Ability_MemoryVision;
		Def->HomeWorldId = MeridianTags::World_W01_Echoes;
		Def->DisplayName = FText::FromString(TEXT("Memory Vision"));
		Def->Activation = EMeridianAbilityActivation::Timed;
		Def->ActiveDurationSeconds = 8.0f;
		Def->CooldownSeconds = 2.0f;
		Def->MaxCharges = 2;
		Def->ChargeRechargeSeconds = 0.0f;
		Def->bRequiresTarget = true;
		Def->RequiredTargetTags.AddTag(MeridianTags::AbilityTarget_MemoryAnchor);
		Def->UsableInWorlds.AddTag(MeridianTags::World_W01_Echoes);
		return Def;
	}

	// ---- Audio ----------------------------------------------------------------------------------

	inline FMeridianAudioLayerDef Layer(const TCHAR* LayerId, EMeridianAudioBus Bus, const TCHAR* SoundName, float Volume)
	{
		FMeridianAudioLayerDef Def;
		Def.LayerId = LayerId;
		Def.Bus = Bus;
		Def.Sound = TSoftObjectPtr<USoundBase>(FSoftObjectPath(FString::Printf(TEXT("/Game/AutomationTest/%s.%s"), SoundName, SoundName)));
		Def.Volume = Volume;
		return Def;
	}

	inline UMeridianAudioStateDefinition* MakeAudioState(const TCHAR* StateId, FGameplayTag WorldId, TArray<FMeridianAudioLayerDef> Layers, float FadeIn, float FadeOut)
	{
		UMeridianAudioStateDefinition* State = NewObject<UMeridianAudioStateDefinition>(GetTransientPackage());
		State->AudioStateId = StateId;
		State->WorldId = WorldId;
		State->Layers = MoveTemp(Layers);
		State->FadeInSeconds = FadeIn;
		State->FadeOutSeconds = FadeOut;
		return State;
	}

	/** Audio.W00.Concourse: bed 0.8 + Meridian theme 0.6; fade in 2 s, out 3 s. */
	inline UMeridianAudioStateDefinition* MakeHubAudio()
	{
		return MakeAudioState(TEXT("Audio.W00.Concourse"), MeridianTags::World_W00_Meridian,
			{ Layer(TEXT("Bed"), EMeridianAudioBus::Ambience, TEXT("SW_HubBed"), 0.8f),
			  Layer(TEXT("Theme"), EMeridianAudioBus::Music, TEXT("SW_MeridianTheme"), 0.6f) }, 2.0f, 3.0f);
	}

	/** Audio.W01.CanopyApproach: canopy bed 1.0 + the same Meridian theme at 0.4 (shared layer); fade in 4 s, out 2 s. */
	inline UMeridianAudioStateDefinition* MakeEchoesAudio()
	{
		return MakeAudioState(TEXT("Audio.W01.CanopyApproach"), MeridianTags::World_W01_Echoes,
			{ Layer(TEXT("Canopy"), EMeridianAudioBus::Ambience, TEXT("SW_CanopyBed"), 1.0f),
			  Layer(TEXT("Theme"), EMeridianAudioBus::Music, TEXT("SW_MeridianTheme"), 0.4f) }, 4.0f, 2.0f);
	}

	// ---- Worlds, items, quests ------------------------------------------------------------------

	inline UMeridianWorldDefinition* MakeWorldDef(FGameplayTag WorldId, int32 Chapter, const TCHAR* DisplayName, const TCHAR* MapPath,
		FGameplayTag ArrivalId, const TCHAR* LockedExplanation)
	{
		UMeridianWorldDefinition* World = NewObject<UMeridianWorldDefinition>(GetTransientPackage());
		World->WorldId = WorldId;
		World->ChapterNumber = Chapter;
		World->DisplayName = FText::FromString(DisplayName);
		World->Map = TSoftObjectPtr<UWorld>(FSoftObjectPath(MapPath));
		World->DefaultArrivalPointId = ArrivalId;
		World->LockedExplanation = FText::FromString(LockedExplanation);
		return World;
	}

	inline UMeridianItemDefinition* MakeItemDef(const TCHAR* ItemId, EMeridianItemCategory Category, int32 MaxStack)
	{
		UMeridianItemDefinition* Item = MeridianTest::MakeItem(ItemId, MaxStack);
		Item->Category = Category;
		return Item;
	}

	inline FMeridianQuestStageDef Stage(const TCHAR* StageId, TArray<FMeridianObjectiveDef> Objectives)
	{
		FMeridianQuestStageDef Def;
		Def.StageId = StageId;
		Def.Objectives = MoveTemp(Objectives);
		return Def;
	}

	inline UMeridianQuestDefinition* MakeQuestDef(const TCHAR* QuestId, FGameplayTag WorldId, EMeridianQuestCategory Category,
		TArray<FName> Prerequisites, TArray<FMeridianQuestStageDef> Stages)
	{
		UMeridianQuestDefinition* Quest = NewObject<UMeridianQuestDefinition>(GetTransientPackage());
		Quest->QuestId = QuestId;
		Quest->WorldId = WorldId;
		Quest->Category = Category;
		Quest->Title = FText::FromString(QuestId);
		Quest->PrerequisiteQuestIds = MoveTemp(Prerequisites);
		Quest->Stages = MoveTemp(Stages);
		return Quest;
	}
}

/** The whole slice, kept alive for the duration of a test. */
struct FMeridianSliceFixture
{
	UMeridianWorldDefinition* Hub = nullptr;
	UMeridianWorldDefinition* Echoes = nullptr;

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
	UMeridianAudioStateDefinition* HubAudio = nullptr;
	UMeridianAudioStateDefinition* EchoesAudio = nullptr;

	FMeridianSliceFixture()
	{
		using namespace MeridianSlice;
		using MeridianTest::Objective;
		const FGameplayTag W00 = MeridianTags::World_W00_Meridian;
		const FGameplayTag W01 = MeridianTags::World_W01_Echoes;

		Hub = Keep(MakeWorldDef(W00, 0, TEXT("The Meridian"), TEXT("/Game/Hub_Meridian/L_Meridian_Hub.L_Meridian_Hub"),
			MeridianTags::Arrival_Hub_Main, TEXT("")));
		Echoes = Keep(MakeWorldDef(W01, 1, TEXT("Echoes of the Forgotten"), TEXT("/Game/Worlds/W01_Echoes/L_W01_Echoes.L_W01_Echoes"),
			MeridianTags::Arrival_W01_CanopyApproach, TEXT("Restore power to the gate rotunda to open this gate.")));

		AnchorFragment = Keep(MakeItemDef(TEXT("Item.AnchorFragment.W01"), EMeridianItemCategory::KeyCredential, 1));
		SurveyNotes = Keep(MakeItemDef(TEXT("Item.SurveyNotes.W01"), EMeridianItemCategory::QuestEvidence, 1));

		// Prologue (hub): movement, interaction, a simple power puzzle, journal; ends at the Echoes gate.
		StationBetween = Keep(MakeQuestDef(TEXT("Quest.W00.StationBetween"), W00, EMeridianQuestCategory::Tutorial, {}, {
			Stage(TEXT("Arrival"), { Objective(TEXT("ReachConcourse")), Objective(TEXT("MeetStationKeeper")) }),
			Stage(TEXT("PowerPath"), { Objective(TEXT("InspectBrokenGate")), Objective(TEXT("RestorePowerPath")), Objective(TEXT("ReviewJournal"), true) }),
			Stage(TEXT("FirstGate"), { Objective(TEXT("ActivateEchoesGate")) }) }));

		// 1.1 Roots Through Stone: safe route, inspect/climb/fall recovery; teaches Memory Vision at the end.
		RootsThroughStone = Keep(MakeQuestDef(TEXT("Quest.W01.RootsThroughStone"), W01, EMeridianQuestCategory::Main, { StationBetween->QuestId }, {
			Stage(TEXT("Approach"), { Objective(TEXT("ReachOuterTerrace")), Objective(TEXT("InspectExpeditionMarker"), true) }),
			Stage(TEXT("Entrance"), { Objective(TEXT("FindOuterEntrance")) }) }));
		RootsThroughStone->RewardAbilities.AddTag(MeridianTags::Ability_MemoryVision);

		// 1.2 The Flooded Archive: the Memory Vision puzzle with two observations.
		FloodedArchive = Keep(MakeQuestDef(TEXT("Quest.W01.FloodedArchive"), W01, EMeridianQuestCategory::Main, { RootsThroughStone->QuestId }, {
			Stage(TEXT("Observe"), { Objective(TEXT("ObserveSealingMemory")), Objective(TEXT("ObserveWaterLevelMemory")) }),
			Stage(TEXT("Open"), { Objective(TEXT("OpenArchiveSeal")) }) }));
		FloodedArchive->RewardEvidenceIds = { TEXT("Evidence.W01.ArchiveSequence") };

		// 1.3 The Observatory Below: hazard route, instrument, first Anchor fragment.
		ObservatoryBelow = Keep(MakeQuestDef(TEXT("Quest.W01.ObservatoryBelow"), W01, EMeridianQuestCategory::Main, { FloodedArchive->QuestId }, {
			Stage(TEXT("Descend"), { Objective(TEXT("CrossRootGalleries")) }),
			Stage(TEXT("Align"), { Objective(TEXT("AlignInstrument")) }),
			Stage(TEXT("Recover"), { Objective(TEXT("RecoverAnchorFragment")) }) }));
		ObservatoryBelow->RewardItems = { { AnchorFragment, 1 } };

		// 1.4 Return to the Meridian: archive wing restored, Last Signal symbol, W02 gate opens.
		ReturnToMeridian = Keep(MakeQuestDef(TEXT("Quest.W01.ReturnToMeridian"), W01, EMeridianQuestCategory::Main, { ObservatoryBelow->QuestId }, {
			Stage(TEXT("Return"), { Objective(TEXT("ReturnThroughGate")), Objective(TEXT("InstallAnchorFragment")) }) }));
		FMeridianStateEffect Restore;
		Restore.Key = TEXT("Anchor_Echoes_Restored");
		Restore.Type = EMeridianStateType::Bool;
		Restore.BoolValue = true;
		ReturnToMeridian->CompletionStateEffects = { Restore };
		ReturnToMeridian->UnlockHubRoomIds = { TEXT("Hub.ArchiveWing") };
		ReturnToMeridian->RewardEvidenceIds = { TEXT("Evidence.W01.LastSignalSymbol") };
		ReturnToMeridian->UnlockWorldIds.AddTag(MeridianTags::World_W02_LastSignal);

		// Side: Missing Survey Notes (optional content; never required by the main chain).
		MissingSurveyNotes = Keep(MakeQuestDef(TEXT("Quest.W01.MissingSurveyNotes"), W01, EMeridianQuestCategory::Side, { RootsThroughStone->QuestId }, {
			Stage(TEXT("Search"), { Objective(TEXT("FindSurveyCamp")), Objective(TEXT("RecoverSurveyNotes")) }) }));
		MissingSurveyNotes->RewardItems = { { SurveyNotes, 1 } };

		MemoryVision = Keep(MakeMemoryVision());
		KeeperIntro = Keep(MakeKeeperIntro());
		HubAudio = Keep(MakeHubAudio());
		EchoesAudio = Keep(MakeEchoesAudio());
	}

	TArray<UMeridianQuestDefinition*> MainChain() const
	{
		return { StationBetween, RootsThroughStone, FloodedArchive, ObservatoryBelow, ReturnToMeridian };
	}

	FMeridianContentCatalog MakeCatalog() const
	{
		FMeridianContentCatalog Catalog;
		Catalog.Worlds = { Hub, Echoes };
		Catalog.Items = { AnchorFragment, SurveyNotes };
		Catalog.Quests = { StationBetween, RootsThroughStone, FloodedArchive, ObservatoryBelow, ReturnToMeridian, MissingSurveyNotes };
		Catalog.Abilities = { MemoryVision };
		Catalog.Dialogues = { KeeperIntro };
		Catalog.AudioStates = { HubAudio, EchoesAudio };
		return Catalog;
	}

	/** Keeps a test-created object alive across anything that might collect garbage. */
	template <typename T>
	T* Keep(T* Object)
	{
		KeepAlive.Emplace(Object);
		return Object;
	}

private:
	TArray<TStrongObjectPtr<UObject>> KeepAlive;
};

#endif // WITH_DEV_AUTOMATION_TESTS
