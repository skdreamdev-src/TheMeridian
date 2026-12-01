#include "Dev/MeridianSliceSpec.h"

#if WITH_EDITOR || WITH_DEV_AUTOMATION_TESTS

#include "Core/MeridianGameplayTags.h"
#include "UObject/Package.h"

namespace
{
	template <typename T>
	T* SliceNewDef(const FMeridianDefFactory* Factory, const FString& AssetPath)
	{
		if (Factory && *Factory)
		{
			return CastChecked<T>((*Factory)(T::StaticClass(), AssetPath));
		}
		return NewObject<T>(GetTransientPackage());
	}
}

TArray<UMeridianQuestDefinition*> FMeridianSliceContent::MainChain() const
{
	return { StationBetween, RootsThroughStone, FloodedArchive, ObservatoryBelow, ReturnToMeridian };
}

FMeridianContentCatalog FMeridianSliceContent::MakeCatalog() const
{
	FMeridianContentCatalog Catalog;
	Catalog.Worlds = { Hub, Echoes, LastSignal };
	Catalog.Items = { AnchorFragment, SurveyNotes };
	Catalog.Quests = { StationBetween, RootsThroughStone, FloodedArchive, ObservatoryBelow, ReturnToMeridian, MissingSurveyNotes };
	Catalog.Abilities = { MemoryVision };
	Catalog.Dialogues = { KeeperIntro };
	if (HubAudio) { Catalog.AudioStates.Add(HubAudio); }
	if (EchoesAudio) { Catalog.AudioStates.Add(EchoesAudio); }
	return Catalog;
}

TArray<UObject*> FMeridianSliceContent::AllObjects() const
{
	TArray<UObject*> Objects = { Hub, Echoes, LastSignal, AnchorFragment, SurveyNotes, StationBetween, RootsThroughStone,
		FloodedArchive, ObservatoryBelow, ReturnToMeridian, MissingSurveyNotes, MemoryVision, KeeperIntro, HubAudio, EchoesAudio };
	Objects.Remove(nullptr);
	return Objects;
}

namespace MeridianSlice
{
	FMeridianObjectiveDef Objective(const TCHAR* Id, bool bOptional)
	{
		FMeridianObjectiveDef Def;
		Def.ObjectiveId = FName(Id);
		Def.ObjectiveText = FText::FromString(Id);
		Def.bOptional = bOptional;
		return Def;
	}

	FMeridianQuestStageDef Stage(const TCHAR* StageId, TArray<FMeridianObjectiveDef> Objectives)
	{
		FMeridianQuestStageDef Def;
		Def.StageId = StageId;
		Def.Objectives = MoveTemp(Objectives);
		return Def;
	}

	UMeridianQuestDefinition* MakeQuestDef(const TCHAR* QuestId, FGameplayTag WorldId, EMeridianQuestCategory Category,
		TArray<FName> Prerequisites, TArray<FMeridianQuestStageDef> Stages, const FMeridianDefFactory* Factory)
	{
		const FString AssetName = FString(QuestId).Replace(TEXT("Quest."), TEXT("DA_Quest_")).Replace(TEXT("."), TEXT("_"));
		UMeridianQuestDefinition* Quest = SliceNewDef<UMeridianQuestDefinition>(Factory, TEXT("/Game/Core/Data/Quests/") + AssetName);
		Quest->QuestId = QuestId;
		Quest->WorldId = WorldId;
		Quest->Category = Category;
		Quest->Title = FText::FromString(QuestId);
		Quest->PrerequisiteQuestIds = MoveTemp(Prerequisites);
		Quest->Stages = MoveTemp(Stages);
		Quest->SaveMigrationKey = QuestId;
		return Quest;
	}

	UMeridianItemDefinition* MakeItemDef(const TCHAR* ItemId, EMeridianItemCategory Category, int32 MaxStack, const FMeridianDefFactory* Factory)
	{
		const FString AssetName = FString(ItemId).Replace(TEXT("Item."), TEXT("DA_Item_")).Replace(TEXT("."), TEXT("_"));
		UMeridianItemDefinition* Item = SliceNewDef<UMeridianItemDefinition>(Factory, TEXT("/Game/Core/Data/Items/") + AssetName);
		Item->ItemId = FName(ItemId);
		Item->DisplayName = FText::FromString(ItemId);
		Item->Category = Category;
		Item->MaxStack = MaxStack;
		return Item;
	}

	UMeridianWorldDefinition* MakeWorldDef(FGameplayTag WorldId, int32 Chapter, const TCHAR* DisplayName, const TCHAR* MapPath,
		FGameplayTag ArrivalId, const TCHAR* LockedExplanation, const FMeridianDefFactory* Factory)
	{
		const FString AssetName = WorldId.ToString().Replace(TEXT("World."), TEXT("DA_World_")).Replace(TEXT("."), TEXT("_"));
		UMeridianWorldDefinition* World = SliceNewDef<UMeridianWorldDefinition>(Factory, TEXT("/Game/Core/Data/Worlds/") + AssetName);
		World->WorldId = WorldId;
		World->ChapterNumber = Chapter;
		World->DisplayName = FText::FromString(DisplayName);
		World->Map = TSoftObjectPtr<UWorld>(FSoftObjectPath(MapPath));
		World->DefaultArrivalPointId = ArrivalId;
		World->LockedExplanation = FText::FromString(LockedExplanation);
		return World;
	}

	FMeridianDialogueNode Line(const TCHAR* NodeId, const TCHAR* Text, const TCHAR* Next, const TCHAR* Speaker)
	{
		FMeridianDialogueNode Node;
		Node.NodeId = NodeId;
		Node.SpeakerId = Speaker ? FName(Speaker) : NAME_None;
		Node.Text = FText::FromString(Text);
		Node.NextNodeId = Next ? FName(Next) : NAME_None;
		return Node;
	}

	FMeridianDialogueChoice Choice(const TCHAR* ChoiceId, const TCHAR* Next)
	{
		FMeridianDialogueChoice Result;
		Result.ChoiceId = ChoiceId;
		Result.Text = FText::FromString(ChoiceId);
		Result.NextNodeId = Next ? FName(Next) : NAME_None;
		return Result;
	}

	UMeridianDialogueDefinition* MakeKeeperIntro(const FMeridianDefFactory* Factory)
	{
		UMeridianDialogueDefinition* Dialogue = SliceNewDef<UMeridianDialogueDefinition>(Factory, TEXT("/Game/Core/Data/Dialogue/DA_Dialogue_W00_KeeperIntro"));
		Dialogue->DialogueId = TEXT("Dialogue.W00.KeeperIntro");
		Dialogue->WorldId = MeridianTags::World_W00_Meridian;
		Dialogue->StartNodeId = TEXT("Greeting");

		FMeridianDialogueChoice AskGates = Choice(TEXT("AskGates"), TEXT("GatesAnswer"));
		AskGates.Text = FText::FromString(TEXT("What are these gates?"));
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
		AskArchive.Text = FText::FromString(TEXT("The archive wing is open again."));
		FMeridianDialogueCondition Restored;
		Restored.Type = EMeridianDialogueConditionType::WorldStateBoolIs;
		Restored.Key = TEXT("Anchor_Echoes_Restored");
		Restored.bBoolValue = true;
		AskArchive.Conditions = { Restored };
		FMeridianDialogueConsequence Evidence;
		Evidence.Type = EMeridianDialogueConsequenceType::RecordEvidence;
		Evidence.Key = TEXT("Evidence.W00.KeeperArchiveAccount");
		AskArchive.Consequences = { Evidence };

		FMeridianDialogueChoice Leave = Choice(TEXT("Leave"));
		Leave.Text = FText::FromString(TEXT("Later."));

		FMeridianDialogueNode Question = Line(TEXT("Question"), TEXT("What do you want to know first?"));
		Question.Choices = { AskGates, AskArchive, Leave };

		Dialogue->Nodes = {
			Line(TEXT("Greeting"), TEXT("You made it through. Few do."), TEXT("Question")),
			Question,
			Line(TEXT("GatesAnswer"), TEXT("Only one gate answers right now."))
		};
		return Dialogue;
	}

	UMeridianAbilityDefinition* MakeMemoryVision(const FMeridianDefFactory* Factory)
	{
		UMeridianAbilityDefinition* Def = SliceNewDef<UMeridianAbilityDefinition>(Factory, TEXT("/Game/Core/Data/Abilities/DA_Ability_MemoryVision"));
		Def->AbilityId = MeridianTags::Ability_MemoryVision;
		Def->HomeWorldId = MeridianTags::World_W01_Echoes;
		Def->DisplayName = FText::FromString(TEXT("Memory Vision"));
		Def->Description = FText::FromString(TEXT("At a memory anchor, briefly see how this place looked in the past."));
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

	FString SoundPath(const TCHAR* SoundName)
	{
		return FString::Printf(TEXT("/Game/Core/Audio/Slice/%s.%s"), SoundName, SoundName);
	}

	FMeridianAudioLayerDef Layer(const TCHAR* LayerId, EMeridianAudioBus Bus, const TCHAR* SoundName, float Volume)
	{
		FMeridianAudioLayerDef Def;
		Def.LayerId = LayerId;
		Def.Bus = Bus;
		Def.Sound = TSoftObjectPtr<USoundBase>(FSoftObjectPath(SoundPath(SoundName)));
		Def.Volume = Volume;
		return Def;
	}

	UMeridianAudioStateDefinition* MakeAudioState(const TCHAR* StateId, FGameplayTag WorldId, TArray<FMeridianAudioLayerDef> Layers,
		float FadeIn, float FadeOut, const FMeridianDefFactory* Factory)
	{
		const FString AssetName = FString(StateId).Replace(TEXT("Audio."), TEXT("DA_Audio_")).Replace(TEXT("."), TEXT("_"));
		UMeridianAudioStateDefinition* State = SliceNewDef<UMeridianAudioStateDefinition>(Factory, TEXT("/Game/Core/Audio/") + AssetName);
		State->AudioStateId = StateId;
		State->WorldId = WorldId;
		State->Layers = MoveTemp(Layers);
		State->FadeInSeconds = FadeIn;
		State->FadeOutSeconds = FadeOut;
		return State;
	}

	UMeridianAudioStateDefinition* MakeHubAudio(const FMeridianDefFactory* Factory)
	{
		return MakeAudioState(TEXT("Audio.W00.Concourse"), MeridianTags::World_W00_Meridian,
			{ Layer(TEXT("Bed"), EMeridianAudioBus::Ambience, TEXT("SW_HubBed"), 0.8f),
			  Layer(TEXT("Theme"), EMeridianAudioBus::Music, TEXT("SW_MeridianTheme"), 0.6f) }, 2.0f, 3.0f, Factory);
	}

	UMeridianAudioStateDefinition* MakeEchoesAudio(const FMeridianDefFactory* Factory)
	{
		return MakeAudioState(TEXT("Audio.W01.CanopyApproach"), MeridianTags::World_W01_Echoes,
			{ Layer(TEXT("Canopy"), EMeridianAudioBus::Ambience, TEXT("SW_CanopyBed"), 1.0f),
			  Layer(TEXT("Theme"), EMeridianAudioBus::Music, TEXT("SW_MeridianTheme"), 0.4f) }, 4.0f, 2.0f, Factory);
	}

	FMeridianSliceContent BuildSlice(const FMeridianDefFactory* Factory, bool bIncludeAudio)
	{
		const FGameplayTag W00 = MeridianTags::World_W00_Meridian;
		const FGameplayTag W01 = MeridianTags::World_W01_Echoes;
		FMeridianSliceContent S;

		S.Hub = MakeWorldDef(W00, 0, TEXT("The Meridian"), TEXT("/Game/Hub_Meridian/L_Meridian_Hub.L_Meridian_Hub"),
			MeridianTags::Arrival_Hub_Main, TEXT(""), Factory);
		S.Echoes = MakeWorldDef(W01, 1, TEXT("Echoes of the Forgotten"), TEXT("/Game/Worlds/W01_Echoes/L_W01_Echoes.L_W01_Echoes"),
			MeridianTags::Arrival_W01_CanopyApproach, TEXT("Restore power to the gate rotunda to open this gate."), Factory);
		S.LastSignal = MakeWorldDef(MeridianTags::World_W02_LastSignal, 2, TEXT("Last Signal"), TEXT("/Game/Worlds/W02_LastSignal/L_W02_LastSignal.L_W02_LastSignal"),
			MeridianTags::Arrival_W02_Entry, TEXT("The signal is too weak. Restore the first Anchor to stabilise this gate."), Factory);

		S.AnchorFragment = MakeItemDef(TEXT("Item.AnchorFragment.W01"), EMeridianItemCategory::KeyCredential, 1, Factory);
		S.SurveyNotes = MakeItemDef(TEXT("Item.SurveyNotes.W01"), EMeridianItemCategory::QuestEvidence, 1, Factory);

		S.StationBetween = MakeQuestDef(TEXT("Quest.W00.StationBetween"), W00, EMeridianQuestCategory::Tutorial, {}, {
			Stage(TEXT("Arrival"), { Objective(TEXT("ReachConcourse")), Objective(TEXT("MeetStationKeeper")) }),
			Stage(TEXT("PowerPath"), { Objective(TEXT("InspectBrokenGate")), Objective(TEXT("RestorePowerPath")), Objective(TEXT("ReviewJournal"), true) }),
			Stage(TEXT("FirstGate"), { Objective(TEXT("ActivateEchoesGate")) }) }, Factory);

		S.RootsThroughStone = MakeQuestDef(TEXT("Quest.W01.RootsThroughStone"), W01, EMeridianQuestCategory::Main, { S.StationBetween->QuestId }, {
			Stage(TEXT("Approach"), { Objective(TEXT("ReachOuterTerrace")), Objective(TEXT("InspectExpeditionMarker"), true) }),
			Stage(TEXT("Entrance"), { Objective(TEXT("FindOuterEntrance")) }) }, Factory);
		S.RootsThroughStone->RewardAbilities.AddTag(MeridianTags::Ability_MemoryVision);

		S.FloodedArchive = MakeQuestDef(TEXT("Quest.W01.FloodedArchive"), W01, EMeridianQuestCategory::Main, { S.RootsThroughStone->QuestId }, {
			Stage(TEXT("Observe"), { Objective(TEXT("ObserveSealingMemory")), Objective(TEXT("ObserveWaterLevelMemory")) }),
			Stage(TEXT("Open"), { Objective(TEXT("OpenArchiveSeal")) }) }, Factory);
		S.FloodedArchive->RewardEvidenceIds = { TEXT("Evidence.W01.ArchiveSequence") };

		S.ObservatoryBelow = MakeQuestDef(TEXT("Quest.W01.ObservatoryBelow"), W01, EMeridianQuestCategory::Main, { S.FloodedArchive->QuestId }, {
			Stage(TEXT("Descend"), { Objective(TEXT("CrossRootGalleries")) }),
			Stage(TEXT("Align"), { Objective(TEXT("AlignInstrument")) }),
			Stage(TEXT("Recover"), { Objective(TEXT("RecoverAnchorFragment")) }) }, Factory);
		S.ObservatoryBelow->RewardItems = { { S.AnchorFragment, 1 } };

		S.ReturnToMeridian = MakeQuestDef(TEXT("Quest.W01.ReturnToMeridian"), W01, EMeridianQuestCategory::Main, { S.ObservatoryBelow->QuestId }, {
			Stage(TEXT("Return"), { Objective(TEXT("ReturnThroughGate")), Objective(TEXT("InstallAnchorFragment")) }) }, Factory);
		FMeridianStateEffect Restore;
		Restore.Key = TEXT("Anchor_Echoes_Restored");
		Restore.Type = EMeridianStateType::Bool;
		Restore.BoolValue = true;
		S.ReturnToMeridian->CompletionStateEffects = { Restore };
		S.ReturnToMeridian->UnlockHubRoomIds = { TEXT("Hub.ArchiveWing") };
		S.ReturnToMeridian->RewardEvidenceIds = { TEXT("Evidence.W01.LastSignalSymbol") };
		S.ReturnToMeridian->UnlockWorldIds.AddTag(MeridianTags::World_W02_LastSignal);

		S.MissingSurveyNotes = MakeQuestDef(TEXT("Quest.W01.MissingSurveyNotes"), W01, EMeridianQuestCategory::Side, { S.RootsThroughStone->QuestId }, {
			Stage(TEXT("Search"), { Objective(TEXT("FindSurveyCamp")), Objective(TEXT("RecoverSurveyNotes")) }) }, Factory);
		S.MissingSurveyNotes->RewardItems = { { S.SurveyNotes, 1 } };

		S.MemoryVision = MakeMemoryVision(Factory);
		S.KeeperIntro = MakeKeeperIntro(Factory);
		S.MemoryVision->ActivateSound.Reset();
		S.MemoryVision->FailSound.Reset();
		if (bIncludeAudio)
		{
			S.HubAudio = MakeHubAudio(Factory);
			S.EchoesAudio = MakeEchoesAudio(Factory);
			// Generated placeholder cues (Tools/Audio/generate_placeholder_audio.py, decision 0004).
			S.MemoryVision->ActivateSound = TSoftObjectPtr<USoundBase>(FSoftObjectPath(TEXT("/Game/Core/Audio/Abilities/SW_MemoryVision_Activate.SW_MemoryVision_Activate")));
			S.MemoryVision->FailSound = TSoftObjectPtr<USoundBase>(FSoftObjectPath(TEXT("/Game/Core/Audio/Abilities/SW_Ability_Fail.SW_Ability_Fail")));
		}
		return S;
	}
}

#endif // WITH_EDITOR || WITH_DEV_AUTOMATION_TESTS
