using UnrealBuildTool;
using System.Collections.Generic;

public class MeridianEditorTarget : TargetRules
{
	public MeridianEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.V7;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_8;
		ExtraModuleNames.AddRange(new string[] { "Meridian", "MeridianEditor" });
	}
}
