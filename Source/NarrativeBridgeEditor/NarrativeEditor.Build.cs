using UnrealBuildTool;

public class NarrativeBridgeEditor : ModuleRules
{
	public NarrativeBridgeEditor(ReadOnlyTargetRules Target) : base(Target)
	{
		Type = ModuleType.Editor;
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"UnrealEd",       // asset editing
			"Slate",
			"SlateCore",
			"EditorSubsystem",
			"AssetTools",
			"PropertyEditor",
			"NarrativeBridge" // <‑ your runtime module
		});
	}
}