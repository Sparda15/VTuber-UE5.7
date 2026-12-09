#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "VTuberFaceTypes.h"
#include "VTuberGalleryGameMode.generated.h"
class AVTuberTestAvatar;

UCLASS()
class VTUBERLAB_API AVTuberGalleryHUD : public AHUD
{
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
};

UCLASS()
class VTUBERLAB_API AVTuberGalleryGameMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    AVTuberGalleryGameMode();
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    FVTuberFaceFrame DisplayFrame;
    FString PoseName = TEXT("LIVE DEMO");
private:
    UPROPERTY() TObjectPtr<AVTuberTestAvatar> Flat;
    UPROPERTY() TObjectPtr<AVTuberTestAvatar> Solid;
    bool bCapture = false;
    bool bLive = false;
    float Elapsed = 0;
    int32 Shot = 0;
    float NextShotTime = 3;
    void SetPose(int32 Index);
};
