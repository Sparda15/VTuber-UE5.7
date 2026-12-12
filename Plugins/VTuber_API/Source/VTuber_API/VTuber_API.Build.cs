using UnrealBuildTool;
using System.IO;

public class VTuber_API : ModuleRules
{
    public VTuber_API(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        RuntimeDependencies.Add("$(PluginDir)/Data/...", StagedFileType.NonUFS);

        PublicDependencyModuleNames.AddRange(new string[]
        {
            "Core", "CoreUObject", "Engine", "InputCore", "RenderCore", "RHI", "Networking", "Sockets",
            "Json","JsonUtilities"
        });

        PrivateDependencyModuleNames.AddRange(new string[]
        {
            "Projects", "Slate", "SlateCore"
        });

        if (Target.Platform == UnrealTargetPlatform.Win64)
        {
            string OpenCVRoot = Path.Combine(ModuleDirectory, "..", "..", "ThirdParty", "OpenCV");
            string IncludePath = Path.Combine(OpenCVRoot, "include");
            string LibPath = Path.Combine(OpenCVRoot, "lib");
            string BinPath = Path.Combine(OpenCVRoot, "bin");

            PublicIncludePaths.Add(IncludePath);

            PublicAdditionalLibraries.Add(Path.Combine(LibPath, "opencv_world4120.lib"));

            PublicDelayLoadDLLs.Add("opencv_world4120.dll");
            RuntimeDependencies.Add(Path.Combine(BinPath, "opencv_world4120.dll"));

            
            PublicDelayLoadDLLs.Add("opencv_videoio_ffmpeg4120_64.dll");
            RuntimeDependencies.Add(Path.Combine(BinPath, "opencv_videoio_ffmpeg4120_64.dll"));

            PublicSystemLibraries.AddRange(new string[]
            {
                "strmiids.lib",
                "Ole32.lib",
                "OleAut32.lib"
            });
        }
    }
}
