using UnrealBuildTool;
using System.Collections.Generic;

public class MeridianTarget : TargetRules
{
	public MeridianTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.V7;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_8;
		ExtraModuleNames.Add("Meridian");
	}
}
