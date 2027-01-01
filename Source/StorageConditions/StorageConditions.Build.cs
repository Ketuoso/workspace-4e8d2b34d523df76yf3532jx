using UnrealBuildTool;

public class StorageConditions : ModuleRules
{
	public StorageConditions(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new string[] {
			"Core", "CoreUObject", "Engine", "InputCore", "EnhancedInput",
			"UMG", "Slate", "SlateCore", "Niagara", "AIModule", "GameplayTags"
		});
		PrivateDependencyModuleNames.AddRange(new string[] { });
	}
}
