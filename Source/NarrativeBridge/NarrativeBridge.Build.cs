using System.IO;
using UnrealBuildTool;

public class NarrativeBridge : ModuleRules
{
    public NarrativeBridge(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

        PublicDependencyModuleNames.AddRange(new string[]
        {
            "Core", "CoreUObject", "Engine", "GameplayTags", "UMG"
        });

        PrivateDependencyModuleNames.AddRange(new string[]
        {
            "Slate", "SlateCore", "TraceLog"
        });

        if (Target.bBuildEditor)
        {
            PrivateDependencyModuleNames.AddRange(
                new[]
                {
                    "UnrealEd",
                    "Projects",
                    "InputCore"
                });
        }
        
        // Add LZ4 include path
        string EnginePath = Path.GetFullPath(Target.RelativeEnginePath);
        PublicIncludePaths.Add(Path.Combine(EnginePath, "Source/ThirdParty/lz4/"));
    }
}