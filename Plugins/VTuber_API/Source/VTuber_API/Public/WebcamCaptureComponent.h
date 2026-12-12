#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include <thread>
#include <mutex>
#include <atomic>
#include <RHI.h>
#include "TextureResource.h"

#include "WebcamCaptureComponent.generated.h"

USTRUCT(BlueprintType)
struct FVTuberCameraDeviceInfo // struct for names
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "VTuber|Webcam")
	int32 Index = 0;

	UPROPERTY(BlueprintReadOnly, Category = "VTuber|Webcam")
	FString Name;

	UPROPERTY(BlueprintReadOnly, Category = "VTuber|Webcam")
	FString DisplayName;

};

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class VTUBER_API_API UWebcamCaptureComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	/// </>
	///	 Gets the list of available camera devices. This is populated by RefreshCameraList, 
	/// which you can call from Blueprint or C++.
	/// The format of CameraSelection options is "Index - DisplayName".
	/// </>
	UPROPERTY(Transient, VisibleAnywhere, BlueprintReadOnly, Category = "VTuber|Webcam")
	TArray<FVTuberCameraDeviceInfo> CachedCameraDevices;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "VTuber|Webcam", meta = (GetOptions = "GetAvailableCameraOptions"))
	FString CameraSelection;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "VTuber|Webcam")
	bool bAutoStartCapture = false;


	UFUNCTION(BlueprintCallable, CallInEditor, Category = "VTuber|Webcam")
	void RefreshCameraList();

	UFUNCTION()
	TArray<FString> GetAvailableCameraOptions() const;

	UWebcamCaptureComponent();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	// --- Blueprint API ---
	UFUNCTION(BlueprintCallable, Category = "VTuber|Webcam")
	void StartCapture();

	UFUNCTION(BlueprintCallable, Category = "VTuber|Webcam")
	void StopCapture();

	UFUNCTION(BlueprintCallable, Category = "VTuber|Webcam")
	bool IsCapturing() const { return bIsCapturing.load(); }

	// Textura opcional (si quieres visualizar en UMG/material)
	UPROPERTY(BlueprintReadOnly, Category = "VTuber|Webcam")
	TObjectPtr<UTexture2D> WebcamTexture = nullptr;

	// Configuracion
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "VTuber|Webcam")
	int32 CameraIndex = INDEX_NONE;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "VTuber|Webcam")
	int32 MaxCameraProbeIndex = 8;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "VTuber|Webcam")
	int32 RequestedWidth = 640;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "VTuber|Webcam")
	int32 RequestedHeight = 480;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "VTuber|Webcam")
	int32 RequestedFPS = 30;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "VTuber|Webcam")
	bool bCreateTextureOutput = false;

	// --- C++ API para el tracking (NO Blueprint) ---
	// Devuelve un buffer BGR8 (3 bytes por pixel). Thread-safe.
	bool TryGetLatestFrameBGR(TArray<uint8>& OutBGR, int32& OutW, int32& OutH);

	UFUNCTION(BlueprintCallable, CallInEditor, Category = "VTuber|Webcam")
	void TestSelectedCamera();
private:
	bool ResolveCamera();
	// thread
	std::thread CaptureThread;
	std::atomic<bool> bIsCapturing{ false };

	std::atomic<bool> bShuttingDown{ false };

	// ultimo frame BGR
	std::mutex FrameMutex;
	TArray<uint8> LatestBGR;
	int32 LatestW = 0;
	int32 LatestH = 0;
	std::atomic<bool> bHasNewFrame{ false };

	void CaptureThreadFunction();
	void EnsureTexture(int32 W, int32 H);
	void UpdateTextureFromBGR_GameThread(const TArray<uint8>& BGR, int32 W, int32 H);

	// textura (solo si bCreateTextureOutput es true)
	FUpdateTextureRegion2D* UpdateRegion = nullptr;
};
