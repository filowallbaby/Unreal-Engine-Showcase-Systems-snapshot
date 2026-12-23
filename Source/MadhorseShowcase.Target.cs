using UnrealBuildTool;
using System.Collections.Generic;

public class MadhorseShowcaseTarget : TargetRules
{
    public MadhorseShowcaseTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.V6;
        IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
        ExtraModuleNames.Add("MadhorseShowcase");
    }
}
