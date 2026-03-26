using UnrealBuildTool;

public class NarrativeCore : ModuleRules
{
    public NarrativeCore(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

        PublicDependencyModuleNames.AddRange(new string[] 
        { 
            "Core", 
            "CoreUObject", 
            "Engine", 
            "Slate", 
            "SlateCore",
            "GameplayTags",
            "UMG"
        });
        
        if (Target.bBuildEditor)
        {
            PrivateDependencyModuleNames.AddRange(new string[] 
            { 
                "UnrealEd", 
                "EditorFramework",
                "EditorSubsystem" 
            });
        }
    }
}