// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class BlackStatic : ModuleRules
{
	public BlackStatic(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[] {
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",
			"EnhancedInput",
			"AIModule",
			"NavigationSystem",
			"StateTreeModule",
			"GameplayStateTreeModule",
			"Niagara",
			"UMG",
			"Slate",
			"MetasoundEngine",
			"PhysicsCore"
		});

		PrivateDependencyModuleNames.AddRange(new string[] { });

		if (Target.Type == TargetType.Editor)
		{
			// One-off tooling (FootstepNotifySetupCommandlet) needs editor-only asset/animation editing APIs.
			PrivateDependencyModuleNames.AddRange(new string[] {
				"UnrealEd",
				"AnimationBlueprintLibrary",
				"EditorScriptingUtilities"
			});
		}

		PublicIncludePaths.AddRange(new string[] {
			"BlackStatic",
			"BlackStatic/Variant_Strategy",
			"BlackStatic/Variant_Strategy/UI",
			"BlackStatic/Variant_TwinStick",
			"BlackStatic/Variant_TwinStick/AI",
			"BlackStatic/Variant_TwinStick/Gameplay",
			"BlackStatic/Variant_TwinStick/UI",
			"BlackStatic/AudioSystem/Data",
			"BlackStatic/AudioSystem/Components",
			"BlackStatic/AudioSystem/Subsystems",
			"BlackStatic/AudioSystem/Notifies",
			"BlackStatic/AudioSystem/Commandlets"
		});

		// Uncomment if you are using Slate UI
		// PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore" });

		// Uncomment if you are using online features
		// PrivateDependencyModuleNames.Add("OnlineSubsystem");

		// To include OnlineSubsystemSteam, add it to the plugins section in your uproject file with the Enabled attribute set to true
	}
}
