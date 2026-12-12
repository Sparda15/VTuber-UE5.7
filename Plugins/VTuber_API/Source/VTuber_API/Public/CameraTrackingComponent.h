#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include <atomic>
#include <memory>

#include "VTuberFaceTypes.h"
#include "CameraTrackingComponent.generated.h"

class UWebcamCaptureComponent;
class IVTuberTrackingProvider;

namespace cv
{
	class CascadeClassifier;
}

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnVTuberFaceFrameUpdated, const FVTuberFaceFrame&, Frame);


UENUM(BlueprintType)
enum class EVTuberTrackingSource : uint8
{
	Fake,
	HaarDebug,
	OpenSeeFaceUDP,
	MediaPipeUDP
};




UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class VTUBER_API_API UCameraTrackingComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UCameraTrackingComponent();

	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	// Fuente de frames (si lo dejas null, lo buscara en el Owner)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "VTuber|Input")
	TObjectPtr<UWebcamCaptureComponent> WebcamSource = nullptr;

	// Evento para Blueprint (se dispara cuando hay un frame nuevo de tracking)
	UPROPERTY(BlueprintAssignable, Category = "VTuber|Face")
	FOnVTuberFaceFrameUpdated OnFaceFrameUpdated;

	// Getter Blueprint-friendly (pull)
	UFUNCTION(BlueprintCallable, Category = "VTuber|Face")
	FVTuberFaceFrame GetLatestFaceFrame(bool& bOutHasNewFrame);

	// Debug opcional
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "VTuber|Debug")
	bool bLogFrameSize = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "VTuber|Tracking")
	EVTuberTrackingSource TrackingSource = EVTuberTrackingSource::Fake;



	UFUNCTION(BlueprintCallable, Category = "VTuber|Tracking")
	void CalibrateNeutralPose();
	UFUNCTION(BlueprintCallable, Category = "VTuber|Tracking")
	void ClearNeutralPose();

	bool HasTrackedFace() const { return LatestFaceFrame.bHasFace; }



	//for cutomizing orientation
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "VTuber|Tracking|Axis")
	bool bInvertYaw = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "VTuber|Tracking|Axis")
	bool bInvertPitch = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "VTuber|Tracking|Axis")
	bool bInvertRoll = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "VTuber|Tracking|Axis")
	float YawMultiplier = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "VTuber|Tracking|Axis")
	float PitchMultiplier = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "VTuber|Tracking|Axis")
	float RollMultiplier = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "VTuber|Tracking|Axis")
	float MaxYaw = 90.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "VTuber|Tracking|Axis")
	float MaxPitch = 60.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "VTuber|Tracking|Axis")
	float MaxRoll = 60.f;

private:
	// for cascade classifier (face detection)
	cv::CascadeClassifier* FaceCascade = nullptr;
	bool bFaceCascadeLoaded = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "VTuber|FaceDetection", meta = (AllowPrivateAccess = "true"))
	FString FaceCascadeRelativePath = TEXT("Data/haarcascade_frontalface_default.xml");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "VTuber|FaceDetection", meta = (AllowPrivateAccess = "true"))
	bool bEnableFaceDetection = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "VTuber|FaceDetection", meta = (AllowPrivateAccess = "true"))
	float FaceDetectionScaleFactor = 1.1f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "VTuber|FaceDetection", meta = (AllowPrivateAccess = "true"))
	int32 FaceDetectionMinNeighbors = 4;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "VTuber|FaceDetection", meta = (AllowPrivateAccess = "true"))
	float FaceLostHoldTime = 0.25f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "VTuber|Smoothing", meta = (AllowPrivateAccess = "true"))
	float FaceSmoothingSpeed = 10.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "VTuber|FaceDetection", meta = (AllowPrivateAccess = "true"))
	float FaceDetectionInterval = 0.15f;

	float LastFaceDetectionRunTime = -1000.f;




	// Latest frame output
	mutable FCriticalSection FaceFrameMutex;
	FVTuberFaceFrame LatestFaceFrame;
	std::atomic<bool> bHasNewFaceFrame{ false };

	// Hold last valid detection
	FVTuberFaceFrame LastValidFaceFrame;
	float LastFaceDetectionTime = -1000.f;

	// Smoothing
	FVTuberFaceFrame SmoothedFaceFrame;
	bool bHasSmoothedFaceFrame = false;



	FRotator NeutralRotation = FRotator::ZeroRotator;
	bool bHasNeutralRotation = false;



	std::unique_ptr<IVTuberTrackingProvider> CurrentProvider;

	void PublishFaceFrame(const FVTuberFaceFrame& NewFrame);
	void ApplyHoldAndSmoothing(float DeltaTime, FVTuberFaceFrame& Out);

	void CreateTrackingProvider();
	void DestroyTrackingProvider();


	void GenerateFakeTracking(float DeltaTime, FVTuberFaceFrame& Out);
	void RunHaarDebugTracking(const TArray<uint8>& BGR, int32 W, int32 H, FVTuberFaceFrame& Out);
	void ReadOpenSeeFaceFrame(FVTuberFaceFrame& Out);
	void ReadMediaPipeFrame(FVTuberFaceFrame& Out);
};