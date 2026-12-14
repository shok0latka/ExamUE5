// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class ControlWorkUE : ModuleRules
{
	public ControlWorkUE(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[] {
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",
			"EnhancedInput",
			"AIModule",
			"StateTreeModule",
			"GameplayStateTreeModule",
			"UMG",
			"Slate",
			"GameplayTasks",
			"UMG",
			"SlateCore",
    		"NavigationSystem",
    		"Niagara"
		});

		PrivateDependencyModuleNames.AddRange(new string[] { });

		PublicIncludePaths.AddRange(new string[] {
			"ControlWorkUE",
			"ControlWorkUE/Variant_Platforming",
			"ControlWorkUE/Variant_Platforming/Animation",
			"ControlWorkUE/Variant_Combat",
			"ControlWorkUE/Variant_Combat/AI",
			"ControlWorkUE/Variant_Combat/Animation",
			"ControlWorkUE/Variant_Combat/Gameplay",
			"ControlWorkUE/Variant_Combat/Interfaces",
			"ControlWorkUE/Variant_Combat/UI",
			"ControlWorkUE/Variant_SideScrolling",
			"ControlWorkUE/Variant_SideScrolling/AI",
			"ControlWorkUE/Variant_SideScrolling/Gameplay",
			"ControlWorkUE/Variant_SideScrolling/Interfaces",
			"ControlWorkUE/Variant_SideScrolling/UI"
		});

		// Uncomment if you are using Slate UI
		// PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore" });

		// Uncomment if you are using online features
		// PrivateDependencyModuleNames.Add("OnlineSubsystem");

		// To include OnlineSubsystemSteam, add it to the plugins section in your uproject file with the Enabled attribute set to true
	}
}
