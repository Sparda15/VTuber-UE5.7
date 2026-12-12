#include "VTuberGalleryGameMode.h"
#include "VTuberTestAvatar.h"
#include "VTuberPanel.h"
#include "CameraTrackingComponent.h"
#include "VTuberUDPReceiverComponent.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Engine/DirectionalLight.h"
#include "Components/DirectionalLightComponent.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"
#include "UnrealClient.h"

AVTuberGalleryGameMode::AVTuberGalleryGameMode()
{
    PrimaryActorTick.bCanEverTick = true;
    HUDClass = AVTuberGalleryHUD::StaticClass();
    DefaultPawnClass = nullptr;
}

void AVTuberGalleryGameMode::BeginPlay()
{
    Super::BeginPlay();
    bCapture = FParse::Param(FCommandLine::Get(), TEXT("VTuberCapture"));
    bLive = FParse::Param(FCommandLine::Get(), TEXT("VTuberLive"));
    Flat = GetWorld()->SpawnActor<AVTuberTestAvatar>(FVector(0, 115, 20), FRotator::ZeroRotator);
    Solid = GetWorld()->SpawnActor<AVTuberTestAvatar>(FVector(0, -115, 20), FRotator::ZeroRotator);
    Flat->bFlat2D = true;
    Flat->BodyColor = FLinearColor(.1f, .36f, .95f);
    Flat->RerunConstructionScripts();
    Solid->RerunConstructionScripts();
    auto* Camera = GetWorld()->SpawnActor<ACameraActor>(FVector(640, 0, -15), FRotator(0, 180, 0));
    Camera->GetCameraComponent()->SetFieldOfView(48);
    Camera->GetCameraComponent()->PostProcessSettings.bOverride_AutoExposureMethod = true;
    Camera->GetCameraComponent()->PostProcessSettings.AutoExposureMethod = EAutoExposureMethod::AEM_Manual;
    Camera->GetCameraComponent()->PostProcessSettings.bOverride_AutoExposureBias = true;
    Camera->GetCameraComponent()->PostProcessSettings.AutoExposureBias = 0;
    Camera->GetCameraComponent()->PostProcessSettings.bOverride_AutoExposureApplyPhysicalCameraExposure = true;
    Camera->GetCameraComponent()->PostProcessSettings.AutoExposureApplyPhysicalCameraExposure = false;
    GetWorld()->GetFirstPlayerController()->SetViewTarget(Camera);
    for (int32 Index = 0; Index < 2; ++Index)
    {
        auto* Light = GetWorld()->SpawnActor<ADirectionalLight>(FVector(200, 0, 250), FRotator(-25, Index ? 150 : 220, 0));
        CastChecked<UDirectionalLightComponent>(Light->GetLightComponent())->SetForwardShadingPriority(Index ? 0 : 1);
        Light->GetLightComponent()->SetIntensity(Index ? 1.5f : 4.f);
    }
    if (bLive)
    {
        auto* Driver = GetWorld()->SpawnActor<AActor>();
        auto* Receiver = NewObject<UVTuberUDPReceiverComponent>(Driver);
        Driver->AddInstanceComponent(Receiver);
        Receiver->ListenAddress = TEXT("127.0.0.1");
        Receiver->RegisterComponent();
        auto* Tracking = NewObject<UCameraTrackingComponent>(Driver);
        Driver->AddInstanceComponent(Tracking);
        Tracking->TrackingSource = EVTuberTrackingSource::OpenSeeFaceUDP;
        Tracking->OnFaceFrameUpdated.AddDynamic(Flat, &AVTuberTestAvatar::ApplyTrackingFrame);
        Tracking->OnFaceFrameUpdated.AddDynamic(Solid, &AVTuberTestAvatar::ApplyTrackingFrame);
        Tracking->RegisterComponent();
        if (FParse::Param(FCommandLine::Get(), TEXT("VTuberPanel")))
        {
            ShowVTuberPanel(Tracking);
        }
        PoseName = TEXT("OPENSEEFACE / UDP 11573");
    }
    else SetPose(0);
}

void AVTuberGalleryGameMode::SetPose(int32 Index)
{
    DisplayFrame = FVTuberFaceFrame{};
    DisplayFrame.bHasFace = true;
    switch (Index)
    {
    case 0: PoseName = TEXT("01 / NEUTRAL"); break;
    case 1:
        PoseName = TEXT("02 / WINK + SMILE");
        DisplayFrame.BlinkL = 1; DisplayFrame.Smile = 1;
        DisplayFrame.Roll = -12; DisplayFrame.Yaw = -20;
        break;
    default:
        PoseName = TEXT("03 / MOUTH + HEAD POSE");
        DisplayFrame.JawOpen = .9f; DisplayFrame.Yaw = 24;
        DisplayFrame.Pitch = -10; DisplayFrame.Roll = 8;
        break;
    }
}

void AVTuberGalleryGameMode::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (bLive && bCapture)
    {
        Elapsed += DeltaSeconds;
        if (Elapsed > 5 && Shot == 0)
        {
            FScreenshotRequest::RequestScreenshot(FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("VTuberPanel.png")), true, false);
            ++Shot;
        }
        if (Elapsed > 7) FPlatformMisc::RequestExit(false);
    }
    if (!Flat || !Solid || bLive) return;
    Elapsed += DeltaSeconds;
    if (!bCapture) SetPose(FMath::FloorToInt(Elapsed / 3.f) % 3);
    Flat->ApplyTrackingFrame(DisplayFrame);
    Solid->ApplyTrackingFrame(DisplayFrame);
    if (bCapture && Elapsed >= NextShotTime)
    {
        const FString Directory = FPaths::Combine(FPaths::ProjectDir(), TEXT("artifacts/VTuberGallery"));
        IFileManager::Get().MakeDirectory(*Directory, true);
        const TCHAR* Names[] = { TEXT("01_neutral.png"), TEXT("02_wink_smile.png"), TEXT("03_mouth_pose.png") };
        if (Shot < 3)
        {
            FScreenshotRequest::RequestScreenshot(FPaths::Combine(Directory, Names[Shot]), false, false);
            UE_LOG(LogTemp, Display, TEXT("VTuberGallery screenshot requested: %s"), Names[Shot]);
            ++Shot;
            NextShotTime += 3;
        }
        else FPlatformMisc::RequestExit(false);
    }
    // Give each screenshot a full frame before changing the next pose.
    if (bCapture && Shot > 0 && Elapsed > NextShotTime - 2.5f && Shot < 3) SetPose(Shot);
}

void AVTuberGalleryHUD::DrawHUD()
{
    Super::DrawHUD();
    if (!Canvas) return;
    const float S = Canvas->SizeX / 1600.f;
    const FLinearColor Muted(.45f, .58f, .68f);
    auto Text = [&](const FString& Value, float X, float Y, float Scale, FLinearColor Color)
    { DrawText(Value, Color, X*S, Y*S, GEngine->GetLargeFont(), Scale*S, false); };
    DrawRect(FLinearColor(.025f, .07f, .085f), 55*S, 52*S, 5*S, 82*S);
    Text(TEXT("VTUBER / EXPRESSION LAB"), 80, 48, 2.4f, FLinearColor::White);
    Text(TEXT("UNREAL ENGINE 5.7.4   /   PROCEDURAL TEST PUPPETS"), 82, 105, 1.f, Muted);
    Text(TEXT("2D / FLAT PUPPET"), 290, 665, 1.5f, FLinearColor(.35f,.65f,1));
    Text(TEXT("3D / VOLUME PUPPET"), 940, 665, 1.5f, FLinearColor(.15f,.85f,.8f));
    Text(TEXT("Planar tilt + expression scaling"), 290, 705, .95f, Muted);
    Text(TEXT("Yaw / pitch / roll + expressions"), 940, 705, .95f, Muted);
    auto* Mode = Cast<AVTuberGalleryGameMode>(GetWorld()->GetAuthGameMode());
    if (Mode)
    {
        Text(Mode->PoseName, 82, 795, 1.3f, FLinearColor::White);
        Text(Mode->PoseName.StartsWith(TEXT("OPENSEEFACE")) ? TEXT("LIVE TRACKING  /  SAME FRAME INPUT") : TEXT("SYNTHETIC POSES  /  SAME FRAME INPUT"), 82, 842, .9f, Muted);
    }
}
