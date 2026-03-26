using UnrealBuildTool;
using System.Collections.Generic;

public partial class NarrativeBridgeTarget : TargetRules
{
    public NarrativeBridgeTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Game;                         // Runtime/game target
        DefaultBuildSettings = BuildSettingsVersion.V2;
        ExtraModuleNames.Add("NarrativeBridge");         // Runtime module
    }
}
