#include "WebcamCaptureComponent.h"

#include "Engine/Texture2D.h"
#include "Async/Async.h"
#include "HAL/PlatformProcess.h"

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

// OpenCV SOLO en cpp
#include "OpenCVHelper.h"

UWebcamCaptureComponent::UWebcamCaptureComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void UWebcamCaptureComponent::BeginPlay()
{
	Super::BeginPlay();

	//temporal
	if (bAutoStartCapture)
	{
		StartCapture();
	}
}

void UWebcamCaptureComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	StopCapture();

	FlushRenderingCommands();

	if (UpdateRegion)
	{
		delete UpdateRegion;
		UpdateRegion = nullptr;
	}

	WebcamTexture = nullptr;

	Super::EndPlay(EndPlayReason);
}

void UWebcamCaptureComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	// No hacemos nada aqui; la textura se actualiza desde GameThread vía AsyncTask.
}

void UWebcamCaptureComponent::StartCapture()
{
	if (bIsCapturing.load())
	{
		return;
	}

	if (!CameraSelection.IsEmpty())
	{
		CameraIndex = FCString::Atoi(*CameraSelection);
	}

	bIsCapturing.store(true);
	bShuttingDown.store(false);
	CaptureThread = std::thread(&UWebcamCaptureComponent::CaptureThreadFunction, this);

}

void UWebcamCaptureComponent::StopCapture()
{
	bShuttingDown.store(true); ///
	if (!bIsCapturing.load())
	{
		return;
	}

	bIsCapturing.store(false);
	if (CaptureThread.joinable())
	{
		CaptureThread.join();
	}
}

bool UWebcamCaptureComponent::TryGetLatestFrameBGR(TArray<uint8>& OutBGR, int32& OutW, int32& OutH)
{
	if (!bHasNewFrame.exchange(false))
	{
		return false;
	}

	std::lock_guard<std::mutex> Lock(FrameMutex);
	OutW = LatestW;
	OutH = LatestH;
	OutBGR = LatestBGR; // copia (segura)
	return (OutW > 0 && OutH > 0 && OutBGR.Num() == OutW * OutH * 3);
}

void UWebcamCaptureComponent::EnsureTexture(int32 W, int32 H) // GameThread 
{
	if (!bCreateTextureOutput)
	{
		return;
	}

	if (WebcamTexture && WebcamTexture->GetSizeX() == W && WebcamTexture->GetSizeY() == H)
	{
		return;
	}

	if (UpdateRegion)
	{
		delete UpdateRegion;
		UpdateRegion = nullptr;
	}

	WebcamTexture = UTexture2D::CreateTransient(W, H, PF_B8G8R8A8);
	if (!WebcamTexture)
	{
		return;
	}

	WebcamTexture->NeverStream = true;
	WebcamTexture->MipGenSettings = TMGS_NoMipmaps;
	WebcamTexture->SRGB = true;
	WebcamTexture->UpdateResource();

	UpdateRegion = new FUpdateTextureRegion2D(0, 0, 0, 0, W, H);
}

//void UWebcamCaptureComponent::UpdateTextureFromBGR_GameThread(const TArray<uint8>& BGR, int32 W, int32 H) 
//{
//	if (!bCreateTextureOutput)
//	{
//		return;
//	}
//
//	EnsureTexture(W, H);
//	if (!WebcamTexture)
//	{
//		return;
//	}
//
//	// Convertimos BGR -> BGRA
//	const int32 PixelCount = W * H;
//	const int32 TotalBytesBGRA = PixelCount * 4;
//
//	TArray<uint8> BGRA;
//	BGRA.SetNumUninitialized(TotalBytesBGRA);
//
//	const uint8* Src = BGR.GetData();
//	uint8* Dst = BGRA.GetData();
//
//	for (int32 i = 0; i < PixelCount; ++i)
//	{
//		Dst[i * 4 + 0] = Src[i * 3 + 0]; // B
//		Dst[i * 4 + 1] = Src[i * 3 + 1]; // G
//		Dst[i * 4 + 2] = Src[i * 3 + 2]; // R
//		Dst[i * 4 + 3] = 255;            // A
//	}
//
//	FTexturePlatformData* PlatformData = WebcamTexture->GetPlatformData();
//	if (!PlatformData || PlatformData->Mips.Num() == 0)
//	{
//		return;
//	}
//
//	FTexture2DMipMap& Mip = PlatformData->Mips[0];
//	void* TextureData = Mip.BulkData.Lock(LOCK_READ_WRITE);
//	if (TextureData)
//	{
//		FMemory::Memcpy(TextureData, BGRA.GetData(), TotalBytesBGRA);
//	}
//	Mip.BulkData.Unlock();
//	WebcamTexture->UpdateResource();
//}

void UWebcamCaptureComponent::UpdateTextureFromBGR_GameThread(const TArray<uint8>& BGR, int32 W, int32 H)
{
	if (!bCreateTextureOutput || bShuttingDown.load())
	{
		return;
	}

	EnsureTexture(W, H);

	if (!WebcamTexture || !UpdateRegion || !WebcamTexture->GetResource())
	{
		return;
	}

	const int32 PixelCount = W * H;
	const int32 TotalBytesBGRA = PixelCount * 4;

	uint8* BGRA = static_cast<uint8*>(FMemory::Malloc(TotalBytesBGRA));
	if (!BGRA)
	{
		return;
	}

	const uint8* Src = BGR.GetData();

	for (int32 i = 0; i < PixelCount; ++i)
	{
		BGRA[i * 4 + 0] = Src[i * 3 + 0];
		BGRA[i * 4 + 1] = Src[i * 3 + 1];
		BGRA[i * 4 + 2] = Src[i * 3 + 2];
		BGRA[i * 4 + 3] = 255;
	}

	WebcamTexture->UpdateTextureRegions(
		0,
		1,
		UpdateRegion,
		W * 4,
		4,
		BGRA,
		[](uint8* Data, const FUpdateTextureRegion2D* Regions)
		{
			FMemory::Free(Data);
		}
	);
}


void UWebcamCaptureComponent::CaptureThreadFunction()
{
	cv::VideoCapture Cap;

#if PLATFORM_WINDOWS

	bool bOpened = Cap.open(CameraIndex, cv::CAP_MSMF);

	if (!bOpened)
	{
		UE_LOG(LogTemp, Warning, TEXT("MSMF failed. Trying DSHOW..."));

		Cap.release();
		bOpened = Cap.open(CameraIndex, cv::CAP_DSHOW);
	}

#else

	const bool bOpened = Cap.open(CameraIndex);

#endif

	if (!bOpened)
	{
		UE_LOG(LogTemp, Error, TEXT("OpenCV:Not be able to open (index=%d)"), CameraIndex);
		bIsCapturing.store(false);
		return;
	}

	// IMPORTANTE:
	// De momento NO usamos Cap.set(FourCC / Width / Height / FPS).
	// En tu driver DirectShow esto provocaba crash en Kswdmcap.ax.

	UE_LOG(LogTemp, Log, TEXT("OpenCV Camera opened. Index=%d RealSize=%dx%d FPS=%f"),
		CameraIndex,
		(int32)Cap.get(cv::CAP_PROP_FRAME_WIDTH),
		(int32)Cap.get(cv::CAP_PROP_FRAME_HEIGHT),
		Cap.get(cv::CAP_PROP_FPS));

	cv::Mat FrameBGR;

	while (bIsCapturing.load())
	{
		Cap >> FrameBGR;

		if (FrameBGR.empty())
		{
			FPlatformProcess::Sleep(0.005f);
			continue;
		}

		// Asegurar BGR8
		if (FrameBGR.type() != CV_8UC3)
		{
			cv::Mat Converted;

			if (FrameBGR.channels() == 4)
			{
				cv::cvtColor(FrameBGR, Converted, cv::COLOR_BGRA2BGR);
			}
			else if (FrameBGR.channels() == 1)
			{
				cv::cvtColor(FrameBGR, Converted, cv::COLOR_GRAY2BGR);
			}
			else
			{
				FPlatformProcess::Sleep(0.005f);
				continue;
			}

			FrameBGR = Converted;
		}

		const int32 W = FrameBGR.cols;
		const int32 H = FrameBGR.rows;

		TArray<uint8> LocalCopy;
		LocalCopy.SetNumUninitialized(W * H * 3);
		FMemory::Memcpy(LocalCopy.GetData(), FrameBGR.data, LocalCopy.Num());

		{
			std::lock_guard<std::mutex> Lock(FrameMutex);
			LatestW = W;
			LatestH = H;
			LatestBGR = MoveTemp(LocalCopy);
			bHasNewFrame.store(true);
		}

		// Actualizar textura en GameThread solo si está activado.
		if (bCreateTextureOutput && !bShuttingDown.load())
		{
			TArray<uint8> ForTexture;
			{
				std::lock_guard<std::mutex> Lock(FrameMutex);
				ForTexture = LatestBGR;
			}

			TWeakObjectPtr<UWebcamCaptureComponent> WeakThis(this);

			AsyncTask(ENamedThreads::GameThread,
				[WeakThis, ForTexture = MoveTemp(ForTexture), W, H]()
				{
					if (!WeakThis.IsValid())
					{
						return;
					}

					UWebcamCaptureComponent* StrongThis = WeakThis.Get();
					if (!StrongThis || StrongThis->bShuttingDown.load())
					{
						return;
					}

					StrongThis->UpdateTextureFromBGR_GameThread(ForTexture, W, H);
				});
		}
		FPlatformProcess::Sleep(0.0f);
	}

	Cap.release();
}

// enum list of cameras
TArray<FString> UWebcamCaptureComponent::GetAvailableCameraOptions() const
{
	TArray<FString> Options;

	for (const FVTuberCameraDeviceInfo& Device : CachedCameraDevices)
	{
		Options.Add(Device.DisplayName);
	}

	if (Options.Num() == 0)
	{
		Options.Add(TEXT("0 - Camera 0"));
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
				Info.DisplayName = FString::Printf(TEXT("%d - %s"), EnumeratedCameraIndex, *CameraName);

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

		if (CachedCameraDevices.Num() == 0)
		{
			FVTuberCameraDeviceInfo Fallback;
			Fallback.Index = 0;
			Fallback.Name = TEXT("Camera 0");
			Fallback.DisplayName = TEXT("0 - Camera 0");
			CachedCameraDevices.Add(Fallback);
		}

		CameraSelection = CachedCameraDevices[0].DisplayName;

		UE_LOG(LogTemp, Log, TEXT("RefreshCameraList: %d cameras(s) detected(s)."), CachedCameraDevices.Num());

		for (const FVTuberCameraDeviceInfo& Device : CachedCameraDevices)
		{
			UE_LOG(LogTemp, Log, TEXT("Camera %d: %s"), Device.Index, *Device.Name);
		}
	}
void UWebcamCaptureComponent::TestSelectedCamera()
{
	if (!CameraSelection.IsEmpty())
	{
		CameraIndex = FCString::Atoi(*CameraSelection);
	}

		
	cv::VideoCapture TestCap;
#if PLATFORM_WINDOWS
	FString BackendUsed = TEXT("MSMF");
	bool bOpened = TestCap.open(CameraIndex, cv::CAP_MSMF);

	if (!bOpened)
	{
		TestCap.release();

		BackendUsed = TEXT("DSHOW");
		bOpened = TestCap.open(CameraIndex, cv::CAP_DSHOW);
	}
#else
	FString BackendUsed = TEXT("Default");
	bool bOpened = TestCap.open(CameraIndex);
#endif

	if (!bOpened)
	{
		UE_LOG(LogTemp, Error, TEXT("TestSelectedCamera: No se pudo abrir cámara '%s' Index=%d"),
			*CameraSelection,
			CameraIndex);
		return;
	}

	cv::Mat TestFrame;
	TestCap >> TestFrame;

	if (TestFrame.empty())
	{
		UE_LOG(LogTemp, Warning, TEXT("TestSelectedCamera: cámara abierta pero frame vacío. Selection=%s Index=%d Backend=%s"),
			*CameraSelection,
			CameraIndex,
			*BackendUsed);

		TestCap.release();
		return;
	}

	UE_LOG(LogTemp, Log, TEXT("TestSelectedCamera OK: %s Index=%d Backend=%s Frame=%dx%d FPS=%f"),
		*CameraSelection,
		CameraIndex,
		*BackendUsed,
		TestFrame.cols,
		TestFrame.rows,
		TestCap.get(cv::CAP_PROP_FPS));

	TestCap.release();
}