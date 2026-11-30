#pragma once

#include "CoreMinimal.h"
#include "Core/MeridianResult.h"

class UMeridianQuestDefinition;
struct FMeridianSaveData;

namespace MeridianQuest
{
	/**
	 * Grants a completed quest's rewards into a profile. Items go to carried inventory; anything that
	 * would exceed the carry limit goes to Meridian storage instead (never silently dropped; Detail
	 * lists overflow). Ability rewards are added to the player's unlocked abilities.
	 */
	MERIDIAN_API FMeridianResult ApplyRewards(FMeridianSaveData& Profile, const UMeridianQuestDefinition& Quest);
}
