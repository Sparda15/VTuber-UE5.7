#include "CameraTrackingComponent.h"

#include "Engine/World.h"
#include "WebcamCaptureComponent.h"
//for cascade classifier (face detection)
#include "Interfaces/IPluginManager.h"
#include "Misc/Paths.h"

//Trackinglist
#include "Tracking/VTuberUDPTrackingProvider.h"

#include "Tracking/VTuberFakeTrackingProvider.h"


#include "OpenCVHelper.h"

UCameraTrackingComponent::UCameraTrackingComponent()
//
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = true;

	bAutoActivate = true;

	FaceCascade = nullptr;
	bFaceCascadeLoaded = false;
}

void UCameraTrackingComponent::BeginPlay()
{

	UE_LOG(LogTemp, Log, TEXT("OpenCV OpenCL disabled. Optimized=false. Threads=1."));

	Super::BeginPlay();

	Activate(true);
	SetComponentTickEnabled(true);

	cv::ocl::setUseOpenCL(false);
	cv::setUseOptimized(false);
	cv::setNumThreads(1);

	UE_LOG(
		LogTemp,
		Log,
		TEXT(
			"CameraTracking BeginPlay: Active=%s TickEnabled=%s"
		),
		IsActive() ? TEXT("true") : TEXT("false"),
		IsComponentTickEnabled() ? TEXT("true") : TEXT("false")
	);

	// Si no se asigno WebcamSource desde Blueprint, lo buscamos en el Owner:
	if (!WebcamSource)
	{
		WebcamSource = GetOwner() ? GetOwner()->FindComponentByClass<UWebcamCaptureComponent>() : nullptr;

		UE_LOG(LogTemp, Warning, TEXT("WebcamSource auto found = %s"), WebcamSource ? TEXT("YES") : TEXT("NO"));
	}

	if (!WebcamSource && TrackingSource == EVTuberTrackingSource::HaarDebug)
	{
		UE_LOG(LogTemp, Warning, TEXT("CameraTrackingComponent: No se encontro WebcamCaptureComponent en el Owner."));
	}

	// Carga el cascade classifier (si quieres hacer face detection)
	if (bEnableFaceDetection)
	{
		TSharedPtr<IPlugin> Plugin = IPluginManager::Get().FindPlugin(TEXT("VTuber_API"));

		if (Plugin.IsValid())
		{
			const FString CascadePath = FPaths::Combine(
				Plugin->GetBaseDir(),
				FaceCascadeRelativePath
			);

			UE_LOG(LogTemp, Warning, TEXT("CascadePath = %s"), *CascadePath);
			UE_LOG(LogTemp, Warning, TEXT("Cascade file exists = %s"), FPaths::FileExists(CascadePath) ? TEXT("YES") : TEXT("NO"));


			cv::CascadeClassifier* Cascade = new cv::CascadeClassifier();

			if (Cascade->load(TCHAR_TO_UTF8(*CascadePath)))
			{
				FaceCascade = Cascade;
				bFaceCascadeLoaded = true;

				UE_LOG(LogTemp, Log, TEXT("Face cascade loaded: %s"), *CascadePath);
			}
			else
			{
				delete Cascade;
				FaceCascade = nullptr;
				bFaceCascadeLoaded = false;

				UE_LOG(LogTemp, Error, TEXT("Can NOT load Cascade: %s"), *CascadePath);
			}
		}
		else
		{
			UE_LOG(LogTemp, Error, TEXT("No se pudo encontrar plugin VTuber_API."));
		}
	}
	CreateTrackingProvider();

}

void UCameraTrackingComponent::TickComponent(
	float DeltaTime,
	ELevelTick TickType,
	FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	//debug
	static double LastTickDiagnosticTime = 0.0;
	const double CurrentTime = FPlatformTime::Seconds();

	if (CurrentTime - LastTickDiagnosticTime >= 1.0)
	{
		LastTickDiagnosticTime = CurrentTime;

		UE_LOG(
			LogTemp,
			Log,
			TEXT(
				"CameraTracking Tick: Provider=%s Active=%s"
			),
			CurrentProvider ? TEXT("valid") : TEXT("null"),
			IsActive() ? TEXT("true") : TEXT("false")
		);
	}



	if (!CurrentProvider)
	{
		return;
	}

	FVTuberFaceFrame Out;
	Out.TimeSeconds = GetWorld()
		? GetWorld()->GetTimeSeconds()
		: 0.f;

	Out.bHasFace = false;

	const bool bProviderUpdated =
		CurrentProvider->Update(DeltaTime, Out);

	if (!bProviderUpdated)
	{
		// Continue the hold/loss path even when the UDP sender stops.
		Out = FVTuberFaceFrame{};
		Out.TimeSeconds = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
	}

	ApplyHoldAndSmoothing(DeltaTime, Out);
	PublishFaceFrame(Out);
}

void UCameraTrackingComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (FaceCascade)
	{
		delete FaceCascade;
		FaceCascade = nullptr;
	}

	bFaceCascadeLoaded = false;

	DestroyTrackingProvider();
	Super::EndPlay(EndPlayReason);

}


void UCameraTrackingComponent::PublishFaceFrame(const FVTuberFaceFrame& NewFrame)
{
	{
		FScopeLock Lock(&FaceFrameMutex);
		LatestFaceFrame = NewFrame;
	}
	bHasNewFaceFrame.store(true);

	// Evento BP (GameThread) – estamos en Tick, asi que ok:
	OnFaceFrameUpdated.Broadcast(NewFrame);
}

FVTuberFaceFrame UCameraTrackingComponent::GetLatestFaceFrame(bool& bOutHasNewFrame)
{
	bOutHasNewFrame = bHasNewFaceFrame.exchange(false);

	FVTuberFaceFrame Copy;
	{
		FScopeLock Lock(&FaceFrameMutex);
		Copy = LatestFaceFrame;
	}
	return Copy;
}

void UCameraTrackingComponent::RunHaarDebugTracking(const TArray<uint8>& BGR, int32 W, int32 H, FVTuberFaceFrame& Out)
{
	if (!bFaceCascadeLoaded || !FaceCascade)
	{
		return;
	}
	const float Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
	if ((Now - LastFaceDetectionRunTime) < FaceDetectionInterval)
	{
		Out = LastValidFaceFrame;
		Out.TimeSeconds = Now;
		return;
	}

	LastFaceDetectionRunTime = Now;

	if (BGR.Num() != W * H * 3 || W <= 0 || H <= 0)
	{
		return;
	}

	cv::Mat FrameBGR(H, W, CV_8UC3, const_cast<uint8*>(BGR.GetData()));
	cv::Mat SafeFrame = FrameBGR.clone();

	if (SafeFrame.empty())
	{
		return;
	}

	cv::Mat SmallFrame;
	if (SafeFrame.cols <= 1 || SafeFrame.rows <= 1)
	{
		return;
	}
	cv::resize(SafeFrame, SmallFrame, cv::Size(), 0.5, 0.5);

	cv::Mat Gray;
	cv::cvtColor(SmallFrame, Gray, cv::COLOR_BGR2GRAY);
	cv::equalizeHist(Gray, Gray);

	std::vector<cv::Rect> Faces;
	Faces.reserve(16);

	cv::CascadeClassifier* Cascade = FaceCascade;

	if (!Cascade || Cascade->empty())
	{
		UE_LOG(LogTemp, Error, TEXT("FaceCascade is null or empty."));
		return;
	}

	Cascade->detectMultiScale(
		Gray,
		Faces,
		FaceDetectionScaleFactor,
		FaceDetectionMinNeighbors,
		0,
		cv::Size(60, 60)
	);


	if (!Faces.empty())
	{
		bool bFoundValidFace = false;

		cv::Rect BestFace;

		for (const cv::Rect& Face : Faces)
		{
			if (Face.width <= 0 || Face.height <= 0)
			{
				continue;
			}

			if (Face.x < 0 || Face.y < 0)
			{
				continue;
			}

			if ((Face.x + Face.width) > Gray.cols || (Face.y + Face.height) > Gray.rows)
			{
				continue;
			}

			if (!bFoundValidFace || Face.area() > BestFace.area())
			{
				BestFace = Face;
				bFoundValidFace = true;
			}
		}

		if (bFoundValidFace)
		{
			// Como detectamos a media escala, reescalamos a tamaño original.
			BestFace.x *= 2;
			BestFace.y *= 2;
			BestFace.width *= 2;
			BestFace.height *= 2;

			BestFace.x = FMath::Clamp(BestFace.x, 0, W - 1);
			BestFace.y = FMath::Clamp(BestFace.y, 0, H - 1);
			BestFace.width = FMath::Clamp(BestFace.width, 1, W - BestFace.x);
			BestFace.height = FMath::Clamp(BestFace.height, 1, H - BestFace.y);

			const float FaceCenterX = BestFace.x + BestFace.width * 0.5f;
			const float FaceCenterY = BestFace.y + BestFace.height * 0.5f;

			const float SafeW = FMath::Max(static_cast<float>(W), 1.f);
			const float SafeH = FMath::Max(static_cast<float>(H), 1.f);

			const float NormX = (FaceCenterX / SafeW) * 2.f - 1.f;
			const float NormY = (FaceCenterY / SafeH) * 2.f - 1.f;

			Out.bHasFace = true;
			Out.Yaw = NormX * 35.f;
			Out.Pitch = -NormY * 20.f;
			Out.Roll = 0.f;
			Out.JawOpen = FMath::Clamp(BestFace.width / SafeW, 0.f, 1.f);
		}
	}
}

void UCameraTrackingComponent::ReadOpenSeeFaceFrame(FVTuberFaceFrame& Out)
{
	// Próximo hito: UDP OpenSeeFace
}

void UCameraTrackingComponent::ReadMediaPipeFrame(FVTuberFaceFrame& Out)
{
	// Próximo hito: UDP MediaPipe
}

void UCameraTrackingComponent::ApplyHoldAndSmoothing(float DeltaTime, FVTuberFaceFrame& Out)
{
	const float Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;

	if (Out.bHasFace)
	{
		LastValidFaceFrame = Out;
		LastFaceDetectionTime = Now;

	}
	else
	{
		const bool bRecentlyHadFace = LastValidFaceFrame.bHasFace
			&& (Now - LastFaceDetectionTime) <= FMath::Max(0.f, FaceLostHoldTime);

		if (bRecentlyHadFace)
		{
			Out = LastValidFaceFrame;
			Out.TimeSeconds = Now;
			Out.bHasFace = true;
		}
	}


	if (Out.bHasFace && bHasNeutralRotation)
	{
		FRotator CurrentRotation(
			Out.Pitch,
			Out.Yaw,
			Out.Roll
		);

		CurrentRotation.Normalize();

		const FRotator CalibratedRotation =
			(CurrentRotation - NeutralRotation).GetNormalized();

		Out.Pitch = CalibratedRotation.Pitch;
		Out.Yaw = CalibratedRotation.Yaw;
		Out.Roll = CalibratedRotation.Roll;
	}

	if (Out.bHasFace)
	{

		if (bInvertYaw)
		{
			Out.Yaw *= -1.f;
		}

		if (bInvertPitch)
		{
			Out.Pitch *= -1.f;
		}

		if (bInvertRoll)
		{
			Out.Roll *= -1.f;
		}

		Out.Yaw *= YawMultiplier;
		Out.Pitch *= PitchMultiplier;
		Out.Roll *= RollMultiplier;

		Out.Yaw = FMath::Clamp(Out.Yaw, -MaxYaw, MaxYaw);
		Out.Pitch = FMath::Clamp(Out.Pitch, -MaxPitch, MaxPitch);
		Out.Roll = FMath::Clamp(Out.Roll, -MaxRoll, MaxRoll);

	}


	const float SafeDeltaTime = FMath::Clamp(DeltaTime, 1.f / 240.f, 1.f / 15.f);
	const float SafeSmoothingSpeed = FMath::Max(FaceSmoothingSpeed, 0.01f);
	const float Alpha = 1.f - FMath::Exp(-SafeSmoothingSpeed * SafeDeltaTime);

	if (!bHasSmoothedFaceFrame)
	{
		SmoothedFaceFrame = Out;
		bHasSmoothedFaceFrame = true;
	}
	else
	{
		SmoothedFaceFrame.bHasFace = Out.bHasFace;
		SmoothedFaceFrame.TimeSeconds = Out.TimeSeconds;

		SmoothedFaceFrame.Yaw = FMath::Lerp(SmoothedFaceFrame.Yaw, Out.Yaw, Alpha);
		SmoothedFaceFrame.Pitch = FMath::Lerp(SmoothedFaceFrame.Pitch, Out.Pitch, Alpha);
		SmoothedFaceFrame.Roll = FMath::Lerp(SmoothedFaceFrame.Roll, Out.Roll, Alpha);
		SmoothedFaceFrame.JawOpen = FMath::Lerp(SmoothedFaceFrame.JawOpen, Out.JawOpen, Alpha);
		SmoothedFaceFrame.BlinkL = FMath::Lerp(SmoothedFaceFrame.BlinkL, Out.BlinkL, Alpha);
		SmoothedFaceFrame.BlinkR = FMath::Lerp(SmoothedFaceFrame.BlinkR, Out.BlinkR, Alpha);
		SmoothedFaceFrame.Smile = FMath::Lerp(SmoothedFaceFrame.Smile, Out.Smile, Alpha);

		Out = SmoothedFaceFrame;
	}

	Out.BlinkLeft = Out.BlinkL;
	Out.BlinkRight = Out.BlinkR;

}

//VTuberFakeTrackingProvider

void UCameraTrackingComponent::GenerateFakeTracking(float DeltaTime, FVTuberFaceFrame& Out)
{
	static float T = 0.f;
	T += DeltaTime;

	Out.bHasFace = true;
	Out.Yaw = FMath::Sin(T) * 30.f;
	Out.Pitch = 0.f;
	Out.Roll = 0.f;
	Out.JawOpen = (FMath::Sin(T * 2.f) + 1.f) * 0.5f;
}

void UCameraTrackingComponent::CreateTrackingProvider()
{
	DestroyTrackingProvider();

	switch (TrackingSource)
	{
	case EVTuberTrackingSource::Fake:
		CurrentProvider = std::make_unique<FVTuberFakeTrackingProvider>();
		break;

	case EVTuberTrackingSource::OpenSeeFaceUDP:
	case EVTuberTrackingSource::MediaPipeUDP:
		CurrentProvider =
			std::make_unique<FVTuberUDPTrackingProvider>();
		break;

	case EVTuberTrackingSource::HaarDebug:
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("HaarDebug remains inside CameraTrackingComponent temporarily.")
		);
		break;

	default:
		break;
	}

	if (!CurrentProvider)
	{
		return;
	}

	if (!CurrentProvider->Initialize(this))
	{
		UE_LOG(LogTemp, Error, TEXT("TrackingProvider failed to initialize."));
		CurrentProvider.reset();
	}
}

void UCameraTrackingComponent::DestroyTrackingProvider()
{
	if (CurrentProvider)
	{
		CurrentProvider->Shutdown();
		CurrentProvider.reset();
	}
}


void UCameraTrackingComponent::CalibrateNeutralPose()
{
	const FVTuberFaceFrame CurrentFrame = LastValidFaceFrame;
	const float Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;

	if (!CurrentFrame.bHasFace || Now - LastFaceDetectionTime > FaceLostHoldTime)
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("CalibrateNeutralPose failed: no valid face frame.")
		);
		return;
	}

	NeutralRotation = FRotator(
		CurrentFrame.Pitch,
		CurrentFrame.Yaw,
		CurrentFrame.Roll
	);

	NeutralRotation.Normalize();
	bHasNeutralRotation = true;
	bHasSmoothedFaceFrame = false;

	UE_LOG(
		LogTemp,
		Log,
		TEXT("Neutral pose calibrated. Pitch=%.3f Yaw=%.3f Roll=%.3f"),
		NeutralRotation.Pitch,
		NeutralRotation.Yaw,
		NeutralRotation.Roll
	);
}

void UCameraTrackingComponent::ClearNeutralPose()
{
	NeutralRotation = FRotator::ZeroRotator;
	bHasNeutralRotation = false;
	bHasSmoothedFaceFrame = false;

	UE_LOG(LogTemp, Log, TEXT("Neutral pose cleared."));
}
