using UnrealBuildTool;
using System.Collections.Generic;

public class NarrativeBridgeTarget : TargetRules
{
    public NarrativeBridgeTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Game;

        // UE 5.2: use V2 + Unreal5_0 include order
        DefaultBuildSettings = BuildSettingsVersion.V2;
        IncludeOrderVersion  = EngineIncludeOrderVersion.Unreal5_0;

        ExtraModuleNames.AddRange(new string[] { "NarrativeBridge" });
    }
}