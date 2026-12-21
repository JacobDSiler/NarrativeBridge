using UnrealBuildTool;

public class NarrativeDialogueEditor : ModuleRules
{
	public NarrativeDialogueEditor(ReadOnlyTargetRules target) : base(target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		//
		// Public dependencies (Slate widgets MUST be here)
		//
		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"Slate",
			"SlateCore",
			"GraphEditor",
			"KismetWidgets",
			"Kismet"
		});

		//
		// Private dependencies (Editor-only stuff)
		//
		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"Slate",
			"SlateCore",
			"ApplicationCore",
			"TimeManagement",
			"InputCore",
			"EditorStyle",
			"ToolWidgets",
			"ApplicationCore",
			"UnrealEd",
			"ToolMenus",
			"PropertyEditor",
			"AssetTools",
			"EditorSubsystem",
			"DesktopPlatform",
			"KismetCompiler",
			
			"UMG",          // <-- REQUIRED for SAutoSizeBox
			"UMGEditor",    // <-- ensures editor slate widgets for UMG are present

			"Json",
			"JsonUtilities",
			"XmlParser",
			"Projects",

			"NarrativeCore",
			"HTTP",
			"AssetRegistry"
		});

		//
		// Your include paths (fine as-is)
		//
		PublicIncludePaths.AddRange(new string[]
		{
			"NarrativeCore/Public"
		});
	}
}