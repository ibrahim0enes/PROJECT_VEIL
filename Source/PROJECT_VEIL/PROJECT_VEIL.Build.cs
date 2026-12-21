// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class PROJECT_VEIL : ModuleRules
{
	public PROJECT_VEIL(ReadOnlyTargetRules Target) : base(Target)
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
			"SlateCore",
			"GameplayAbilities",
			"GameplayTags",
			"GameplayTasks"
		});

		PrivateDependencyModuleNames.Add("PhysicsCore");
		PrivateDependencyModuleNames.Add("Niagara");

		PublicIncludePaths.AddRange(new string[] {
			"PROJECT_VEIL",
			"PROJECT_VEIL/Variant_Platforming",
			"PROJECT_VEIL/Variant_Platforming/Animation",
			"PROJECT_VEIL/Variant_Combat",
			"PROJECT_VEIL/Variant_Combat/AI",
			"PROJECT_VEIL/Variant_Combat/Animation",
			"PROJECT_VEIL/Variant_Combat/Gameplay",
			"PROJECT_VEIL/Variant_Combat/Interfaces",
			"PROJECT_VEIL/Variant_Combat/UI",
			"PROJECT_VEIL/Variant_SideScrolling",
			"PROJECT_VEIL/Variant_SideScrolling/AI",
			"PROJECT_VEIL/Variant_SideScrolling/Gameplay",
			"PROJECT_VEIL/Variant_SideScrolling/Interfaces",
			"PROJECT_VEIL/Variant_SideScrolling/UI"
		});

		// Uncomment if you are using Slate UI
		// PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore" });

		// Uncomment if you are using online features
		// PrivateDependencyModuleNames.Add("OnlineSubsystem");

		// To include OnlineSubsystemSteam, add it to the plugins section in your uproject file with the Enabled attribute set to true
	}
}
