#pragma once

#include "CoreMinimal.h"

/**
 * Imports the generated placeholder sounds (SourceArt/Audio/Generated/manifest.json, written by
 * Tools/Audio/generate_placeholder_audio.py) into their content paths as USoundWave assets.
 *  - A sound is (re)imported only when its asset is missing or its source file hash changed, so re-running
 *    the content build does not rewrite unchanged assets.
 *  - Loops get bLooping and PlayWhenSilent virtualization (a layer fading in from silence must keep its
 *    position, not restart).
 */
namespace MeridianAudioImport
{
	/** Returns the number of failures (0 = every sound is present and current). A missing manifest is not a failure. */
	int32 ImportGeneratedSounds();
}
