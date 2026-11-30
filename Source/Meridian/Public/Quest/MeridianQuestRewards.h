#pragma once

#include "CoreMinimal.h"
#include "Core/MeridianResult.h"

class UMeridianQuestDefinition;
class FMeridianWorldStateRegistry;
struct FMeridianSaveData;

namespace MeridianQuest
{
	/**
	 * Applies everything a completed quest grants, all-or-nothing (on failure the profile is unchanged):
	 *  - items go to carried inventory; anything over the carry limit goes to Meridian storage instead
	 *    (never silently dropped; Detail lists the overflow);
	 *  - ability rewards are unlocked;
	 *  - evidence IDs are recorded in the journal (no duplicates);
	 *  - world-state effects are applied against Registry (unregistered/mistyped keys fail the whole call);
	 *  - worlds and hub rooms are unlocked.
	 */
	MERIDIAN_API FMeridianResult ApplyCompletion(FMeridianSaveData& Profile, const UMeridianQuestDefinition& Quest,
		const FMeridianWorldStateRegistry& Registry);

	/** ApplyCompletion against the project's world-state registry. */
	MERIDIAN_API FMeridianResult ApplyCompletion(FMeridianSaveData& Profile, const UMeridianQuestDefinition& Quest);
}
