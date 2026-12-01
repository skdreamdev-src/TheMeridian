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

		// Autoplay smoke-test report (Game/MeridianAutoplaySubsystem); menus built in Slate (UI/MeridianMenuSubsystem).
		PrivateDependencyModuleNames.AddRange(new string[] { "Json", "Slate", "SlateCore" });

		// Silent, deterministic audio mixing for the packaged autoplay (-DeterministicAudio). A monolithic game
		// build only contains modules something depends on; never part of Shipping.
		if (Target.Type == TargetType.Game && Target.Configuration != UnrealTargetConfiguration.Shipping)
		{
			DynamicallyLoadedModuleNames.Add("NonRealtimeAudioRenderer");
		}

		// Treat warnings in project code seriously from day one.
		CppCompileWarningSettings.UndefinedIdentifierWarningLevel = WarningLevel.Error;
	}
}
