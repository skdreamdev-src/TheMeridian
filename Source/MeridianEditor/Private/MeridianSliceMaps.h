#pragma once

#include "CoreMinimal.h"

struct FMeridianSliceContent;

namespace MeridianSliceMaps
{
	/**
	 * Writes the main-menu backdrop (/Game/UI/L_MainMenu), the graybox hub (/Game/Hub_Meridian/L_Meridian_Hub) and
	 * Echoes (/Game/Worlds/W01_Echoes/L_W01_Echoes) maps wired to the slice data assets
	 * (Docs/Design/W01_Echoes_Slice_Data.md). Returns false if a save failed.
	 */
	bool Build(const FMeridianSliceContent& Slice);
}
