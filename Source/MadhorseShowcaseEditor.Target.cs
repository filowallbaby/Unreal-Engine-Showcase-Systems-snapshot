using UnrealBuildTool;
using System.Collections.Generic;

public class MadhorseShowcaseEditorTarget : TargetRules
{
    public MadhorseShowcaseEditorTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.V6;
        IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
        ExtraModuleNames.Add("MadhorseShowcase");
    }
}
