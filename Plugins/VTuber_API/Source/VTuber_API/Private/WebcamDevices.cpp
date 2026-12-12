#include "WebcamCaptureComponent.h"
#include "Misc/SecureHash.h"
// Para enumerar cámaras disponibles
#if PLATFORM_WINDOWS
#include "Windows/AllowWindowsPlatformTypes.h"
#include "Windows/PreWindowsApi.h"

THIRD_PARTY_INCLUDES_START
#include <dshow.h>
THIRD_PARTY_INCLUDES_END

#include "Windows/PostWindowsApi.h"
#include "Windows/HideWindowsPlatformTypes.h"
#endif

// enum list of cameras
TArray<FString> UWebcamCaptureComponent::GetAvailableCameraOptions() const
{
	TArray<FString> Options;

	for (const FVTuberCameraDeviceInfo& Device : CachedCameraDevices)
	{
		Options.Add(Device.DisplayName);
	}

	return Options;
}

void UWebcamCaptureComponent::RefreshCameraList()
{
	CachedCameraDevices.Empty();

#if PLATFORM_WINDOWS
	HRESULT HrCoInit = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
	const bool bShouldUninitializeCOM = SUCCEEDED(HrCoInit);

	ICreateDevEnum* DeviceEnum = nullptr;
	HRESULT Hr = CoCreateInstance(
		CLSID_SystemDeviceEnum,
		nullptr,
		CLSCTX_INPROC_SERVER,
		IID_PPV_ARGS(&DeviceEnum)
	);

	if (FAILED(Hr) || !DeviceEnum)
	{
		UE_LOG(LogTemp, Warning, TEXT("RefreshCameraList: can NOT ICreateDevEnum."));
		if (bShouldUninitializeCOM)
		{
			CoUninitialize();
		}
		return;
	}

	IEnumMoniker* EnumMoniker = nullptr;
	Hr = DeviceEnum->CreateClassEnumerator(CLSID_VideoInputDeviceCategory, &EnumMoniker, 0);

	if (Hr != S_OK || !EnumMoniker)
	{
		UE_LOG(LogTemp, Warning, TEXT("RefreshCameraList: NO Cameras in DirectShow."));
		DeviceEnum->Release();

		if (bShouldUninitializeCOM)
		{
			CoUninitialize();
		}
		return;
	}

	IMoniker* Moniker = nullptr;
	ULONG Fetched = 0;
	int32 EnumeratedCameraIndex = 0;

	while (EnumMoniker->Next(1, &Moniker, &Fetched) == S_OK)
	{
		IPropertyBag* PropertyBag = nullptr;
		Hr = Moniker->BindToStorage(nullptr, nullptr, IID_PPV_ARGS(&PropertyBag));

		if (SUCCEEDED(Hr) && PropertyBag)
		{
			VARIANT FriendlyNameVariant;
			VariantInit(&FriendlyNameVariant);

			FString CameraName = FString::Printf(TEXT("Camera %d"), EnumeratedCameraIndex);

			Hr = PropertyBag->Read(L"FriendlyName", &FriendlyNameVariant, nullptr);
			if (SUCCEEDED(Hr) && FriendlyNameVariant.vt == VT_BSTR)
			{
				CameraName = FString(FriendlyNameVariant.bstrVal);
			}

			VariantClear(&FriendlyNameVariant);

			FVTuberCameraDeviceInfo Info;
			Info.Index = EnumeratedCameraIndex;
			Info.Name = CameraName;
			Info.DisplayName = CameraName;

			VARIANT Path;
			VariantInit(&Path);
			if (SUCCEEDED(PropertyBag->Read(L"DevicePath", &Path, nullptr)) && Path.vt == VT_BSTR && Path.bstrVal && *Path.bstrVal)
			{
				Info.DisplayName += TEXT(" [") + FMD5::HashAnsiString(Path.bstrVal) + TEXT("]");
			}
			VariantClear(&Path);
			CachedCameraDevices.Add(Info);

			PropertyBag->Release();
		}

		Moniker->Release();
		Moniker = nullptr;

		EnumeratedCameraIndex++;
	}

	EnumMoniker->Release();
	DeviceEnum->Release();

	if (bShouldUninitializeCOM)
	{
		CoUninitialize();
	}
#endif
	CachedCameraDevices.Sort([](const auto& A, const auto& B)
	{
		return A.DisplayName < B.DisplayName;
	});
}

bool UWebcamCaptureComponent::ResolveCamera()
{
#if PLATFORM_WINDOWS
	RefreshCameraList();
	CameraIndex = INDEX_NONE;
	const bool bDefault = CameraSelection.IsEmpty() || CameraSelection == TEXT("0 - Camera 0");
	FString Prefix, LegacyName;
	const bool bLegacy = CameraSelection.Split(TEXT(" - "), &Prefix, &LegacyName) && Prefix.IsNumeric();
	for (const auto& Device : CachedCameraDevices)
	{
		if (bDefault || Device.DisplayName == CameraSelection || (bLegacy && Device.Name == LegacyName))
		{
			if (CameraIndex != INDEX_NONE)
			{
				CameraIndex = INDEX_NONE;
				break;
			}
			CameraIndex = Device.Index;
		}
	}
	if (CameraIndex == INDEX_NONE)
	{
		UE_LOG(LogTemp, Warning, TEXT("Camera missing or ambiguous. Refresh and select a device."));
		return false;
	}
#else
	if (CameraIndex < 0) CameraIndex = 0;
#endif
	return true;
}
