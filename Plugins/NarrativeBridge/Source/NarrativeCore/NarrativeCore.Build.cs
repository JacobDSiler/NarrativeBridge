using UnrealBuildTool;

public class NarrativeCore : ModuleRules
{
    public NarrativeCore(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

        PublicDependencyModuleNames.AddRange(new string[]
        {
            "Engine",
            "UMG",
            "InputCore",
            "SlateCore",
            "CoreUObject",
            "Slate",
            "Core",
            "GameplayTags",
            "DeveloperSettings"
        });

        // NarrativeRegistrySeeder.cpp includes AssetRegistry/AssetRegistryModule.h.
        // It currently resolves transitively through Engine, which is fragile and breaks
        // under stricter IWYU enforcement in newer engine versions. Declare it.
        PrivateDependencyModuleNames.AddRange(new string[]
        {
            "AssetRegistry"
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