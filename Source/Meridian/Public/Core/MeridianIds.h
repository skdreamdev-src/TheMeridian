#pragma once

#include "CoreMinimal.h"

/**
 * Validation for content-scale namespaced IDs stored as FName (quests, objectives, items, stages),
 * e.g. "Quest.W01.ArchiveEntry", "Item.AnchorFragment.W01".
 * Format: Prefix segment, then one or more segments; segments are [A-Za-z0-9_] and non-empty, joined by '.'.
 */
namespace MeridianIds
{
	/** True if Id is well-formed. If RequiredPrefix is non-empty, the first segment must equal it exactly. */
	MERIDIAN_API bool IsValidNamespacedId(FName Id, const TCHAR* RequiredPrefix = TEXT(""));

	/** True if Id is a single non-empty segment of [A-Za-z0-9_] (used for local IDs like objective/stage IDs). */
	MERIDIAN_API bool IsValidLocalId(FName Id);
}
