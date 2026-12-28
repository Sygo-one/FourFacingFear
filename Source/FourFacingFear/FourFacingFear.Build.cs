// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class FourFacingFear : ModuleRules
{
	public FourFacingFear(ReadOnlyTargetRules Target) : base(Target)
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
			"CoreOnline",
			"OnlineSubsystem",
			"OnlineSubsystemUtils"
		});

		// Microphone selection
		PrivateDependencyModuleNames.AddRange(new string[] { "OnlineBase", "SignalProcessing", "Voice" });
		if (Target.Platform.IsInGroup(UnrealPlatformGroup.Windows))
		{
			AddEngineThirdPartyPrivateStaticDependencies(Target, "DirectSound");
		}

		PrivateDependencyModuleNames.AddRange(new string[] { });

		// Loaded at runtime, so the project does not depend on Steam directly
		DynamicallyLoadedModuleNames.Add("OnlineSubsystemSteam");

		PublicIncludePaths.AddRange(new string[] {
			"FourFacingFear",
			"FourFacingFear/Variant_Horror",
			"FourFacingFear/Variant_Horror/UI",
			"FourFacingFear/Variant_Shooter",
			"FourFacingFear/Variant_Shooter/AI",
			"FourFacingFear/Variant_Shooter/UI",
			"FourFacingFear/Variant_Shooter/Weapons"
		});

		// Uncomment if you are using Slate UI
		// PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore" });

		// Uncomment if you are using online features
		// PrivateDependencyModuleNames.Add("OnlineSubsystem");

		// To include OnlineSubsystemSteam, add it to the plugins section in your uproject file with the Enabled attribute set to true
	}
}
