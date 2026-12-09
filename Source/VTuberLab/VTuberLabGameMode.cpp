#include "VTuberLabGameMode.h"
#include "CameraTrackingComponent.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "HAL/PlatformMisc.h"
#include "VTuberUDPReceiverComponent.h"

void AVTuberLabGameMode::BeginPlay()
{
    Super::BeginPlay();
    AActor* Probe = GetWorld()->SpawnActor<AActor>();
    if (!Probe) { return; }
    const bool bUDPTest = FParse::Param(FCommandLine::Get(), TEXT("VTuberUDPTest"));
    if (bUDPTest)
    {
        auto* Receiver = NewObject<UVTuberUDPReceiverComponent>(Probe);
        Probe->AddInstanceComponent(Receiver);
        Receiver->ListenAddress = TEXT("127.0.0.1");
        Receiver->ListenPort = 11574;
        Receiver->RegisterComponent();
    }
    UCameraTrackingComponent* Tracking = NewObject<UCameraTrackingComponent>(Probe);
    Probe->AddInstanceComponent(Tracking);
    Tracking->TrackingSource = bUDPTest ? EVTuberTrackingSource::OpenSeeFaceUDP : EVTuberTrackingSource::Fake;
    Tracking->RegisterComponent();
    if (bUDPTest)
    {
        UE_LOG(LogTemp, Display, TEXT("VTuberLab: UDP test ready"));
        auto SeenFace = MakeShared<bool>(false);
        auto Calibrated = MakeShared<bool>(false);
        FTimerHandle UDPTestTimer;
        GetWorldTimerManager().SetTimer(UDPTestTimer, [Tracking, SeenFace, Calibrated]()
        {
            bool bNew = false;
            const auto Frame = Tracking->GetLatestFaceFrame(bNew);
            if (bNew && Frame.bHasFace && Frame.JawOpen > 0.6f && Frame.Smile > 0.5f
                && FMath::IsNearlyEqual(Frame.BlinkL, 0.75f, 0.02f)
                && FMath::IsNearlyEqual(Frame.BlinkR, 0.2f, 0.02f)
                && Frame.BlinkLeft == Frame.BlinkL && Frame.BlinkRight == Frame.BlinkR)
            {
                if (!*SeenFace)
                {
                    *SeenFace = true;
                    Tracking->CalibrateNeutralPose();
                }
                else if (FMath::Abs(Frame.Yaw) < 0.1f)
                {
                    *Calibrated = true;
                    // Repeated calibration must keep using raw pose, not subtract itself.
                    Tracking->CalibrateNeutralPose();
                }
            }
            if (*SeenFace && *Calibrated && bNew && !Frame.bHasFace && Frame.JawOpen < 0.05f)
            {
                UE_LOG(LogTemp, Display, TEXT("VTuberLab: UDP expressions, calibration and loss PASS"));
                FPlatformMisc::RequestExitWithStatus(false, 0);
            }
        }, 0.1f, true);
        return;
    }
    UE_LOG(LogTemp, Display, TEXT("VTuberLab: Fake tracking started; no camera is opened."));
    FTimerHandle Timer;
    GetWorldTimerManager().SetTimer(Timer, [Tracking]()
    {
        bool bNew = false;
        const FVTuberFaceFrame Frame = Tracking->GetLatestFaceFrame(bNew);
        const bool bPassed = bNew && Frame.bHasFace;
        UE_LOG(LogTemp, Display, TEXT("VTuberLab: smoke=%s hasFace=%d yaw=%.2f"),
            bPassed ? TEXT("PASS") : TEXT("FAIL"), Frame.bHasFace, Frame.Yaw);
        if (FParse::Param(FCommandLine::Get(), TEXT("VTuberSmokeTest")))
        {
            FPlatformMisc::RequestExitWithStatus(false, bPassed ? 0 : 1);
        }
    }, 2.0f, false);
}
