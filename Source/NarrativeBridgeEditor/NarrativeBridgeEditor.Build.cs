using UnrealBuildTool;

public class NarrativeBridgeEditor : ModuleRules
{
    public NarrativeBridgeEditor(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

        PublicIncludePaths.AddRange(new string[] {
            "NarrativeBridge/Public"
        });
        
        PrivateDependencyModuleNames.AddRange(new string[]
        {
            "Core",
            "CoreUObject",
            "Engine",
            "InputCore",

            "Slate",
            "SlateCore",
            "EditorStyle",
            "ToolWidgets",
            "ApplicationCore",

            "UnrealEd",
            "GraphEditor",
            "Kismet",
            "ToolMenus",
            "PropertyEditor",
            "AssetTools",
            "EditorSubsystem",
            "DesktopPlatform",
            
            "Kismet",       // <-- REQUIRED
            "KismetCompiler", // (optional, but often needed)

            "Json",
            "JsonUtilities",
            "XmlParser",
            "Projects",

            "NarrativeBridge"
        });
    }
}