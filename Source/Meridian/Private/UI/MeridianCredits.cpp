#include "UI/MeridianCredits.h"

namespace MeridianCredits
{
	TArray<FText> Lines()
	{
		return {
			NSLOCTEXT("Meridian", "Credits_Title", "THE MERIDIAN: EIGHT WORLDS"),
			NSLOCTEXT("Meridian", "Credits_Owner", "Directed and produced by the project owner."),
			NSLOCTEXT("Meridian", "Credits_Build", "Design, code, levels, the generated placeholder sound and the original props were built with Claude Code (Anthropic)."),
			NSLOCTEXT("Meridian", "Credits_ThirdPartyHeading", "Third-party content"),
			NSLOCTEXT("Meridian", "Credits_Vase", "\"Ceramic Vase 04\" by James Ray Cock, from Poly Haven (polyhaven.com). CC0 1.0: public domain."),
			NSLOCTEXT("Meridian", "Credits_Font", "Roboto typeface by Google, Apache License 2.0, as distributed with Unreal Engine."),
			NSLOCTEXT("Meridian", "Credits_OriginalHeading", "Made for this project"),
			NSLOCTEXT("Meridian", "Credits_Sound", "All sound effects, ambiences and music are synthesised by the project's own generator (Tools/Audio): no samples, no recordings."),
			NSLOCTEXT("Meridian", "Credits_Props", "The Meridian gate and the calibration props were modelled in Blender by the project's own script (Tools/Blender)."),
			NSLOCTEXT("Meridian", "Credits_EngineHeading", "Engine"),
			NSLOCTEXT("Meridian", "Credits_Engine", "Unreal\u00AE Engine, Copyright 1998\u20132026, Epic Games, Inc. All rights reserved."),
			NSLOCTEXT("Meridian", "Credits_Trademark", "Unreal\u00AE is a trademark or registered trademark of Epic Games, Inc. in the United States of America and elsewhere."),
			NSLOCTEXT("Meridian", "Credits_Thanks", "Thank you for travelling the Meridian."),
		};
	}
}
