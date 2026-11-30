#pragma once

#include "CoreMinimal.h"

class UMeridianWorldDefinition;
class UMeridianQuestDefinition;
class UMeridianItemDefinition;
class UMeridianAbilityDefinition;
class UMeridianDialogueDefinition;
class UMeridianAudioStateDefinition;

/** Every authored Meridian definition, gathered for cross-asset validation. */
struct MERIDIAN_API FMeridianContentCatalog
{
	TArray<const UMeridianWorldDefinition*> Worlds;
	TArray<const UMeridianQuestDefinition*> Quests;
	TArray<const UMeridianItemDefinition*> Items;
	TArray<const UMeridianAbilityDefinition*> Abilities;
	TArray<const UMeridianDialogueDefinition*> Dialogues;
	TArray<const UMeridianAudioStateDefinition*> AudioStates;

	int32 Num() const;
};

struct MERIDIAN_API FMeridianContentReport
{
	/** Content that is broken: a build with errors must not ship. */
	TArray<FString> Errors;
	/** Content that is incomplete (references something not authored yet). */
	TArray<FString> Warnings;

	bool HasErrors() const { return Errors.Num() > 0; }
};

namespace MeridianContent
{
	/**
	 * Runs every definition's own Validate() plus the cross-asset rules listed in
	 * Docs/CONTENT_VALIDATION.md (duplicate IDs, quest prerequisite links and cycles, chapter order,
	 * reward and unlock references, dialogue references, world coverage).
	 */
	MERIDIAN_API FMeridianContentReport ValidateCatalog(const FMeridianContentCatalog& Catalog);

	/**
	 * Loads every Meridian primary asset registered with the Asset Manager (Config/DefaultGame.ini).
	 * Loaded objects are appended to OutLoaded so the caller can keep them alive; load failures go to OutErrors.
	 */
	MERIDIAN_API FMeridianContentCatalog LoadProjectCatalog(TArray<UObject*>& OutLoaded, TArray<FString>& OutErrors);
}
