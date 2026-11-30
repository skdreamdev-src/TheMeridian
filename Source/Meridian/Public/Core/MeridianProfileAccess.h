#pragma once

#include "CoreMinimal.h"
#include "Core/MeridianResult.h"

struct FMeridianSaveData;

namespace MeridianProfile
{
	/**
	 * Active profile of the game instance that owns Context (a game-instance subsystem, or any
	 * object with a world such as a component or actor). Null when there is no active profile.
	 */
	MERIDIAN_API FMeridianSaveData* GetActive(const UObject* Context);

	/** Logs a failed result under LogMeridian ("<System> <Operation>: <result>") and returns it unchanged. */
	MERIDIAN_API FMeridianResult LogIfFailed(const TCHAR* System, const TCHAR* Operation, const FMeridianResult& Result);
}
