using UnrealBuildTool;

public class NarrativeQuestEditor : ModuleRules
{
	public NarrativeQuestEditor(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[] 
		{ 
			"Core", 
			"CoreUObject", 
			"Engine", 
			"NarrativeCore" // <--- The Link
		});

		PrivateDependencyModuleNames.AddRange(new string[] 
		{ 
			"UnrealEd", 
			"GraphEditor", 
			"PropertyEditor", 
			"EditorStyle", 
			"Slate", 
			"SlateCore",
			"InputCore"
		});
	}
}