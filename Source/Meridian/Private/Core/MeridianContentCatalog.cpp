#include "Core/MeridianContentCatalog.h"
#include "Ability/MeridianAbilityDefinition.h"
#include "Audio/MeridianAudioStateDefinition.h"
#include "Dialogue/MeridianDialogueDefinition.h"
#include "Inventory/MeridianItemDefinition.h"
#include "Quest/MeridianQuestDefinition.h"
#include "Save/MeridianSaveCodec.h"
#include "World/MeridianWorldDefinition.h"
#include "Engine/AssetManager.h"

int32 FMeridianContentCatalog::Num() const
{
	return Worlds.Num() + Quests.Num() + Items.Num() + Abilities.Num() + Dialogues.Num() + AudioStates.Num();
}

namespace
{
	/** Each definition's own Validate(), plus duplicate-ID detection across assets of one type. */
	template <typename T, typename FGetId>
	void ContentCheckDefinitions(const TArray<const T*>& Definitions, const TCHAR* Kind, FGetId GetId, FMeridianContentReport& Report)
	{
		TMap<FString, FString> OwnerById;
		for (const T* Definition : Definitions)
		{
			if (!Definition)
			{
				Report.Errors.Add(FString::Printf(TEXT("%s: null definition in catalog"), Kind));
				continue;
			}
			const FMeridianResult Valid = Definition->Validate();
			if (!Valid.IsOk())
			{
				Report.Errors.Add(FString::Printf(TEXT("%s %s"), Kind, *Valid.Detail));
			}
			const FString Id = GetId(*Definition);
			if (const FString* Owner = OwnerById.Find(Id))
			{
				Report.Errors.Add(FString::Printf(TEXT("%s ID '%s' is used by both %s and %s"), Kind, *Id, **Owner, *Definition->GetName()));
			}
			else
			{
				OwnerById.Add(Id, Definition->GetName());
			}
		}
	}

	template <typename T>
	void ContentLoadAllOfType(TArray<const T*>& Out, TArray<UObject*>& OutLoaded, TArray<FString>& OutErrors)
	{
		UAssetManager* AssetManager = UAssetManager::GetIfInitialized();
		if (!AssetManager)
		{
			OutErrors.AddUnique(TEXT("Asset Manager is not initialized"));
			return;
		}
		FPrimaryAssetTypeInfo TypeInfo;
		if (!AssetManager->GetPrimaryAssetTypeInfo(T::PrimaryAssetType, TypeInfo))
		{
			OutErrors.Add(FString::Printf(TEXT("primary asset type '%s' is not registered (Config/DefaultGame.ini, PrimaryAssetTypesToScan)"),
				*T::PrimaryAssetType.ToString()));
			return;
		}

		TArray<FPrimaryAssetId> Ids;
		AssetManager->GetPrimaryAssetIdList(T::PrimaryAssetType, Ids);
		for (const FPrimaryAssetId& Id : Ids)
		{
			const FSoftObjectPath Path = AssetManager->GetPrimaryAssetPath(Id);
			T* Loaded = Cast<T>(Path.TryLoad());
			if (!Loaded)
			{
				OutErrors.Add(FString::Printf(TEXT("failed to load %s (%s)"), *Id.ToString(), *Path.ToString()));
				continue;
			}
			Out.Add(Loaded);
			OutLoaded.Add(Loaded);
		}
	}
}

namespace MeridianContent
{
	FMeridianContentReport ValidateCatalog(const FMeridianContentCatalog& Catalog)
	{
		FMeridianContentReport Report;
		auto Error = [&Report](const FString& Message) { Report.Errors.Add(Message); };
		auto Warn = [&Report](const FString& Message) { Report.Warnings.Add(Message); };

		ContentCheckDefinitions(Catalog.Worlds, TEXT("World"), [](const UMeridianWorldDefinition& D) { return D.WorldId.ToString(); }, Report);
		ContentCheckDefinitions(Catalog.Quests, TEXT("Quest"), [](const UMeridianQuestDefinition& D) { return D.QuestId.ToString(); }, Report);
		ContentCheckDefinitions(Catalog.Items, TEXT("Item"), [](const UMeridianItemDefinition& D) { return D.ItemId.ToString(); }, Report);
		ContentCheckDefinitions(Catalog.Abilities, TEXT("Ability"), [](const UMeridianAbilityDefinition& D) { return D.AbilityId.ToString(); }, Report);
		ContentCheckDefinitions(Catalog.Dialogues, TEXT("Dialogue"), [](const UMeridianDialogueDefinition& D) { return D.DialogueId.ToString(); }, Report);
		ContentCheckDefinitions(Catalog.AudioStates, TEXT("AudioState"), [](const UMeridianAudioStateDefinition& D) { return D.AudioStateId.ToString(); }, Report);

		// Lookups.
		TMap<FGameplayTag, const UMeridianWorldDefinition*> WorldsById;
		for (const UMeridianWorldDefinition* World : Catalog.Worlds)
		{
			if (World) { WorldsById.Add(World->WorldId, World); }
		}
		TMap<FName, const UMeridianQuestDefinition*> QuestsById;
		for (const UMeridianQuestDefinition* Quest : Catalog.Quests)
		{
			if (Quest) { QuestsById.Add(Quest->QuestId, Quest); }
		}
		TSet<FName> ItemIds;
		for (const UMeridianItemDefinition* Item : Catalog.Items)
		{
			if (Item) { ItemIds.Add(Item->ItemId); }
		}
		TSet<FGameplayTag> AbilityIds;
		for (const UMeridianAbilityDefinition* Ability : Catalog.Abilities)
		{
			if (Ability) { AbilityIds.Add(Ability->AbilityId); }
		}
		auto ChapterOf = [&WorldsById](FGameplayTag WorldId)
		{
			const UMeridianWorldDefinition* World = WorldsById.FindRef(WorldId);
			return World ? World->ChapterNumber : INDEX_NONE;
		};

		// What the campaign can ever grant (for "can this condition ever pass / is this world reachable").
		TSet<FName> ObtainableEvidence;
		TSet<FGameplayTag> ObtainableAbilities;
		TSet<FGameplayTag> ReachableWorlds;
		for (const FGameplayTag& StartWorld : MeridianSave::MakeNewProfile(TEXT("ContentCheck")).WorldProgress.UnlockedWorldIds)
		{
			ReachableWorlds.Add(StartWorld);
		}
		for (const UMeridianQuestDefinition* Quest : Catalog.Quests)
		{
			if (!Quest) { continue; }
			ObtainableEvidence.Append(Quest->RewardEvidenceIds);
			for (const FGameplayTag& Ability : Quest->RewardAbilities) { ObtainableAbilities.Add(Ability); }
			for (const FGameplayTag& World : Quest->UnlockWorldIds) { ReachableWorlds.Add(World); }
		}
		for (const UMeridianDialogueDefinition* Dialogue : Catalog.Dialogues)
		{
			if (!Dialogue) { continue; }
			for (const FMeridianDialogueNode& Node : Dialogue->Nodes)
			{
				for (const FMeridianDialogueChoice& Choice : Node.Choices)
				{
					for (const FMeridianDialogueConsequence& Consequence : Choice.Consequences)
					{
						if (Consequence.Type == EMeridianDialogueConsequenceType::RecordEvidence)
						{
							ObtainableEvidence.Add(Consequence.Key);
						}
					}
				}
			}
		}

		// Quests: references and chapter order.
		for (const UMeridianQuestDefinition* Quest : Catalog.Quests)
		{
			if (!Quest) { continue; }
			const FString Id = Quest->QuestId.ToString();
			if (!WorldsById.Contains(Quest->WorldId))
			{
				Warn(FString::Printf(TEXT("[%s] world %s has no world definition yet"), *Id, *Quest->WorldId.ToString()));
			}
			for (const FName Prerequisite : Quest->PrerequisiteQuestIds)
			{
				const UMeridianQuestDefinition* Required = QuestsById.FindRef(Prerequisite);
				if (!Required)
				{
					Error(FString::Printf(TEXT("[%s] prerequisite '%s' does not exist, so the quest can never start"), *Id, *Prerequisite.ToString()));
					continue;
				}
				const int32 MyChapter = ChapterOf(Quest->WorldId);
				const int32 RequiredChapter = ChapterOf(Required->WorldId);
				// Chapter-world main quests must not depend on a later chapter. Hub (chapter 0) quests may
				// follow any chapter, so they are exempt.
				if (Quest->Category == EMeridianQuestCategory::Main && MyChapter >= 1 && RequiredChapter != INDEX_NONE && RequiredChapter > MyChapter)
				{
					Error(FString::Printf(TEXT("[%s] main quest in chapter %d requires '%s' from later chapter %d"),
						*Id, MyChapter, *Prerequisite.ToString(), RequiredChapter));
				}
			}
			for (const FMeridianItemGrant& Grant : Quest->RewardItems)
			{
				if (Grant.Item && !ItemIds.Contains(Grant.Item->ItemId))
				{
					Error(FString::Printf(TEXT("[%s] reward item '%s' (%s) is not registered with the Asset Manager; inventory/UI lookups by ID would fail"),
						*Id, *Grant.Item->ItemId.ToString(), *Grant.Item->GetPathName()));
				}
			}
			for (const FGameplayTag& Ability : Quest->RewardAbilities)
			{
				if (!AbilityIds.Contains(Ability))
				{
					Warn(FString::Printf(TEXT("[%s] rewards %s, which has no ability definition yet"), *Id, *Ability.ToString()));
				}
			}
			for (const FGameplayTag& World : Quest->UnlockWorldIds)
			{
				if (!WorldsById.Contains(World))
				{
					Warn(FString::Printf(TEXT("[%s] unlocks %s, which has no world definition yet"), *Id, *World.ToString()));
				}
			}
		}

		// Quests: prerequisite cycles (depth-first; 1 = on the current path, 2 = finished).
		TMap<FName, int32> Mark;
		TArray<FName> Path;
		TFunction<void(FName)> Visit = [&](FName QuestId)
		{
			Mark.Add(QuestId, 1);
			Path.Add(QuestId);
			const UMeridianQuestDefinition* Quest = QuestsById.FindRef(QuestId);
			for (const FName Prerequisite : Quest ? Quest->PrerequisiteQuestIds : TArray<FName>())
			{
				const int32 State = Mark.FindRef(Prerequisite);
				if (State == 1)
				{
					TArray<FString> Cycle;
					for (int32 Index = Path.IndexOfByKey(Prerequisite); Index < Path.Num(); ++Index)
					{
						Cycle.Add(Path[Index].ToString());
					}
					Cycle.Add(Prerequisite.ToString());
					Error(FString::Printf(TEXT("quest prerequisite cycle: %s (none of these can ever start)"), *FString::Join(Cycle, TEXT(" -> "))));
				}
				else if (State == 0 && QuestsById.Contains(Prerequisite))
				{
					Visit(Prerequisite);
				}
			}
			Path.Pop();
			Mark.Add(QuestId, 2);
		};
		for (const TPair<FName, const UMeridianQuestDefinition*>& Pair : QuestsById)
		{
			if (Mark.FindRef(Pair.Key) == 0)
			{
				Visit(Pair.Key);
			}
		}

		// Abilities.
		for (const UMeridianAbilityDefinition* Ability : Catalog.Abilities)
		{
			if (!Ability) { continue; }
			if (!ObtainableAbilities.Contains(Ability->AbilityId))
			{
				Warn(FString::Printf(TEXT("[%s] no quest rewards this ability yet"), *Ability->AbilityId.ToString()));
			}
			if (!WorldsById.Contains(Ability->HomeWorldId))
			{
				Warn(FString::Printf(TEXT("[%s] home world %s has no world definition yet"), *Ability->AbilityId.ToString(), *Ability->HomeWorldId.ToString()));
			}
		}

		// Dialogues: referenced quests must exist; evidence/ability conditions must be obtainable.
		for (const UMeridianDialogueDefinition* Dialogue : Catalog.Dialogues)
		{
			if (!Dialogue) { continue; }
			const FString Id = Dialogue->DialogueId.ToString();
			if (!WorldsById.Contains(Dialogue->WorldId))
			{
				Warn(FString::Printf(TEXT("[%s] world %s has no world definition yet"), *Id, *Dialogue->WorldId.ToString()));
			}
			for (const FMeridianDialogueNode& Node : Dialogue->Nodes)
			{
				for (const FMeridianDialogueChoice& Choice : Node.Choices)
				{
					for (const FMeridianDialogueCondition& Condition : Choice.Conditions)
					{
						const FString Where = FString::Printf(TEXT("[%s] node '%s' choice '%s'"), *Id, *Node.NodeId.ToString(), *Choice.ChoiceId.ToString());
						if (Condition.Type == EMeridianDialogueConditionType::QuestStateIs && !QuestsById.Contains(Condition.Key))
						{
							Error(FString::Printf(TEXT("%s: condition references missing quest '%s'"), *Where, *Condition.Key.ToString()));
						}
						if (Condition.Type == EMeridianDialogueConditionType::HasEvidence && !Condition.bNegate && !ObtainableEvidence.Contains(Condition.Key))
						{
							Warn(FString::Printf(TEXT("%s: nothing grants evidence '%s', so the choice is never offered"), *Where, *Condition.Key.ToString()));
						}
						if (Condition.Type == EMeridianDialogueConditionType::AbilityUnlocked && !Condition.bNegate && !ObtainableAbilities.Contains(Condition.Ability))
						{
							Warn(FString::Printf(TEXT("%s: nothing grants %s, so the choice is never offered"), *Where, *Condition.Ability.ToString()));
						}
					}
				}
			}
		}

		// Audio states and world coverage.
		TSet<FGameplayTag> WorldsWithAudio;
		TSet<FName> AudioStateIds;
		for (const UMeridianAudioStateDefinition* Audio : Catalog.AudioStates)
		{
			if (Audio) { AudioStateIds.Add(Audio->AudioStateId); }
		}
		for (const UMeridianAudioStateDefinition* Audio : Catalog.AudioStates)
		{
			if (!Audio) { continue; }
			if (Audio->bWorldDefault)
			{
				WorldsWithAudio.Add(Audio->WorldId);
			}
			if (!Audio->AlertStateId.IsNone() && !AudioStateIds.Contains(Audio->AlertStateId))
			{
				Error(FString::Printf(TEXT("[%s] alert variant %s does not exist"), *Audio->AudioStateId.ToString(), *Audio->AlertStateId.ToString()));
			}
			if (!WorldsById.Contains(Audio->WorldId))
			{
				Warn(FString::Printf(TEXT("[%s] world %s has no world definition yet"), *Audio->AudioStateId.ToString(), *Audio->WorldId.ToString()));
			}
		}
		for (const UMeridianWorldDefinition* World : Catalog.Worlds)
		{
			if (!World) { continue; }
			if (!ReachableWorlds.Contains(World->WorldId))
			{
				Warn(FString::Printf(TEXT("[%s] no quest unlocks this world, so players can never travel there"), *World->WorldId.ToString()));
			}
			if (!WorldsWithAudio.Contains(World->WorldId))
			{
				Warn(FString::Printf(TEXT("[%s] has no audio state (worlds must never be silent)"), *World->WorldId.ToString()));
				// (only world-default states count: an alert variant alone would leave the world silent on entry)
			}
		}

		return Report;
	}

	FMeridianContentCatalog LoadProjectCatalog(TArray<UObject*>& OutLoaded, TArray<FString>& OutErrors)
	{
		FMeridianContentCatalog Catalog;
		ContentLoadAllOfType(Catalog.Worlds, OutLoaded, OutErrors);
		ContentLoadAllOfType(Catalog.Quests, OutLoaded, OutErrors);
		ContentLoadAllOfType(Catalog.Items, OutLoaded, OutErrors);
		ContentLoadAllOfType(Catalog.Abilities, OutLoaded, OutErrors);
		ContentLoadAllOfType(Catalog.Dialogues, OutLoaded, OutErrors);
		ContentLoadAllOfType(Catalog.AudioStates, OutLoaded, OutErrors);
		return Catalog;
	}
}
