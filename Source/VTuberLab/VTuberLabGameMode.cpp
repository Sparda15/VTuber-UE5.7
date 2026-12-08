#include "VTuberLabGameMode.h"
#include "CameraTrackingComponent.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "HAL/PlatformMisc.h"

void AVTuberLabGameMode::BeginPlay()
{
    Super::BeginPlay();
    AActor* Probe = GetWorld()->SpawnActor<AActor>();
    if (!Probe) { return; }
    UCameraTrackingComponent* Tracking = NewObject<UCameraTrackingComponent>(Probe);
    Probe->AddInstanceComponent(Tracking);
    Tracking->TrackingSource = EVTuberTrackingSource::Fake;
    Tracking->RegisterComponent();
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
