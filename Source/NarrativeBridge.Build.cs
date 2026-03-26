using UnrealBuildTool;

public class NarrativeBridge : ModuleRules
{
	public NarrativeBridge(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[] 
		{
            "InputCore",
            "Engine",
            "CoreUObject",
            "Core",
        });

		// If your GameMode uses Dialogue directly, add "NarrativeDialogue" here too.
		// If your GameMode uses Quests directly, add "NarrativeSpatial" here too.
	}
}