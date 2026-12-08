using UnrealBuildTool;
public class VTuberLabTarget : TargetRules
{
    public VTuberLabTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.V6;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_7;
        ExtraModuleNames.Add("VTuberLab");
    }
}
