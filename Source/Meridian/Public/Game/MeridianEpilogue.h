#pragma once

#include "CoreMinimal.h"

struct FMeridianSaveData;

/**
 * The finale's epilogue (ProjectBrief/DESIGN/Campaign/Chapter_Sequence_and_Mission_Board.md, "Finale — The
 * Convergence"): an ending that reflects meaningful world-state variables. One paragraph for the chosen ending
 * family, then a line for each thing the player actually changed, then the Meridian's own closing line.
 * Nothing depends on collectibles: every line comes from main-path outcomes or choices the player made.
 */
namespace MeridianEpilogue
{
	/** Convergence_Choice values (the ending families; working labels from the design). */
	MERIDIAN_API const TArray<FName>& EndingFamilies();

	/** The epilogue for Profile; empty while Convergence_Choice is still Undecided. */
	MERIDIAN_API TArray<FText> Compose(const FMeridianSaveData& Profile);
}
