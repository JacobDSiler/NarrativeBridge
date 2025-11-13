using UnrealBuildTool;
using System.Collections.Generic;

public class NarrativeBridgeEditorTarget : TargetRules
{
    public NarrativeBridgeEditorTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Editor;

        // UE 5.2: use V2 + Unreal5_0 include order
        DefaultBuildSettings = BuildSettingsVersion.V2;
        IncludeOrderVersion  = EngineIncludeOrderVersion.Unreal5_0;

        ExtraModuleNames.AddRange(new[]
        {
            "NarrativeBridge",
            "NarrativeBridgeEditor"
        });
    }
}