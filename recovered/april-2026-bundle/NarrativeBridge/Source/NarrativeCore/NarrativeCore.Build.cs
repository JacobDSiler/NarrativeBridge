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
			"UMG",
			"AssetRegistry"
		});
		
		if (Target.bBuildEditor)
		{
			PrivateDependencyModuleNames.AddRange(new string[] 
			{ 
				"UnrealEd", 
				"EditorFramework", // Holds UAssetEditorSubsystem
				"EditorSubsystem" 
			});
		}
	}
}