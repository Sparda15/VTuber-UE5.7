// Copyright . All Rights Reserved.

#include "VTuber_API.h"
#include "HAL/PlatformProcess.h"
#include "Interfaces/IPluginManager.h"
#include "Misc/Paths.h"

#define LOCTEXT_NAMESPACE "FVTuber_APIModule"

void FVTuber_APIModule::StartupModule()
{
	const TSharedPtr<IPlugin> Plugin = IPluginManager::Get().FindPlugin(TEXT("VTuber_API"));
	if (Plugin.IsValid())
	{
		const FString DllPath = FPaths::Combine(Plugin->GetBaseDir(), TEXT("ThirdParty/OpenCV/bin/opencv_world4120.dll"));
		OpenCVHandle = FPlatformProcess::GetDllHandle(*DllPath);
	}
	if (!OpenCVHandle)
	{
		UE_LOG(LogTemp, Fatal, TEXT("VTuber_API: could not load ThirdParty/OpenCV/bin/opencv_world4120.dll"));
	}
}

void FVTuber_APIModule::ShutdownModule()
{
	if (OpenCVHandle)
	{
		FPlatformProcess::FreeDllHandle(OpenCVHandle);
		OpenCVHandle = nullptr;
	}
}

#undef LOCTEXT_NAMESPACE

IMPLEMENT_MODULE(FVTuber_APIModule, VTuber_API)
