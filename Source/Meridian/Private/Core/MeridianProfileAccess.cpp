#include "Core/MeridianProfileAccess.h"
#include "Meridian.h"
#include "Save/MeridianSaveSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Subsystems/GameInstanceSubsystem.h"

namespace MeridianProfile
{
	FMeridianSaveData* GetActive(const UObject* Context)
	{
		const UGameInstance* GameInstance = nullptr;
		if (const UGameInstanceSubsystem* Subsystem = Cast<UGameInstanceSubsystem>(Context))
		{
			GameInstance = Subsystem->GetGameInstance();
		}
		else if (Context)
		{
			if (const UWorld* World = Context->GetWorld())
			{
				GameInstance = World->GetGameInstance();
			}
		}

		UMeridianSaveSubsystem* Save = GameInstance ? GameInstance->GetSubsystem<UMeridianSaveSubsystem>() : nullptr;
		return Save ? Save->GetActiveProfile() : nullptr;
	}

	FMeridianResult LogIfFailed(const TCHAR* System, const TCHAR* Operation, const FMeridianResult& Result)
	{
		if (!Result.IsOk())
		{
			UE_LOG(LogMeridian, Warning, TEXT("%s %s: %s"), System, Operation, *Result.ToString());
		}
		return Result;
	}
}
