#pragma once

#include "CoreMinimal.h"

/**
 * The credits (decision 0020; backlog P4 "License audit and credits"): the engine notice, every third-party asset with
 * its author and licence (Docs/ASSET_REGISTER.csv, Docs/Licenses/LICENSE_AUDIT.md), and the project-original work.
 * Shown from the main menu; kept in one place so a test can check nothing required is missing.
 */
namespace MeridianCredits
{
	MERIDIAN_API TArray<FText> Lines();
}
