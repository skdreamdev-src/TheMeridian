using UnrealBuildTool;

/** Editor-only tooling: content generators (commandlets) that write assets from the code-side specs. */
public class MeridianEditor : ModuleRules
{
	public MeridianEditor(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		CppCompileWarningSettings.UndefinedIdentifierWarningLevel = WarningLevel.Error;

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"UnrealEd",
			"AssetRegistry",
			"AssetTools",
			"MaterialEditor",
			"Json",
			"GameplayTags",
			"Meridian"
		});
	}
}
