using UnrealBuildTool;
public class VTuberLab : ModuleRules
{
    public VTuberLab(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "VTuber_API" });
    }
}
