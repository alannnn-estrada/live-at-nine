// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class LiveAtNine : ModuleRules
{
	public LiveAtNine(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
	
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "InputCore", "EnhancedInput", "UMG", "Slate", "SlateCore", "DeveloperSettings", "GameplayTags" });

		PrivateDependencyModuleNames.AddRange(new string[] { "AudioMixer" });

		// Module sub-folders (Core/Economy/UI/World/Tests) are found via the module root.
		PublicIncludePaths.Add(ModuleDirectory);

		// Uncomment if you are using Slate UI
		// PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore" });
		
		// Uncomment if you are using online features
		// PrivateDependencyModuleNames.Add("OnlineSubsystem");

		// To include OnlineSubsystemSteam, add it to the plugins section in your uproject file with the Enabled attribute set to true
	}
}
