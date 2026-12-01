using UnrealBuildTool;

public class Meridian : ModuleRules
{
	public Meridian(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",
			"EnhancedInput",
			"GameplayTags",
			"DeveloperSettings"
		});

		// Autoplay smoke-test report (Game/MeridianAutoplaySubsystem).
		PrivateDependencyModuleNames.AddRange(new string[] { "Json" });

		// Treat warnings in project code seriously from day one.
		CppCompileWarningSettings.UndefinedIdentifierWarningLevel = WarningLevel.Error;
	}
}
