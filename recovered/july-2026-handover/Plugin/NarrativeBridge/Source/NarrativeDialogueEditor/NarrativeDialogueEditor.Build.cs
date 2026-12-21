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
            "Engine",
            "Kismet",
            "GraphEditor",
            "SlateCore",
            "KismetWidgets",
            "CoreUObject",
            "Slate",
            "Core"
            // NOTE: do not add "NarrativeBridge" here. There is no module by that name
            // inside this plugin -- only NarrativeCore and NarrativeDialogueEditor. It
            // resolved against the host project's game module, which customers installing
            // the plugin standalone will not have, so the plugin failed to build for them
            // (and for Epic's submission toolchain). NarrativeCore is already listed as a
            // private dependency below.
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
			"ContentBrowser",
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
			"GameplayTags",
			"HTTP",
			"AssetRegistry",
			"AudioEditor",
			"Settings"
		});
		
	}
}
