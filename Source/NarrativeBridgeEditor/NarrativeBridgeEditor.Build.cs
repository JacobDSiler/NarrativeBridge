using UnrealBuildTool;

public class NarrativeBridgeEditor : ModuleRules
{
    public NarrativeBridgeEditor(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

        PrivateDependencyModuleNames.AddRange(new string[]
        {
            "Core",
            "CoreUObject",
            "Engine",
            "Slate",
            "SlateCore",
            "UnrealEd",
            "PropertyEditor",
            "AssetTools",
            "EditorSubsystem",
            "ToolMenus",
            "DesktopPlatform",
            "Json",           // for JSON parsing
            "JsonUtilities",  // for JSON serializer
            "XmlParser",      // if you still import XML-based formats
            "NarrativeBridge"
        });
    }
}