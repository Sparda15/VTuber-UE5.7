#include "Tracking/VTuberFakeTrackingProvider.h"

bool FVTuberFakeTrackingProvider::Update(float DeltaTime, FVTuberFaceFrame& OutFrame)
{
	Time += DeltaTime;

	OutFrame.bHasFace = true;
	OutFrame.Yaw = FMath::Sin(Time) * 30.f;
	OutFrame.Pitch = 0.f;
	OutFrame.Roll = 0.f;
	OutFrame.JawOpen = (FMath::Sin(Time * 2.f) + 1.f) * 0.5f;

	return true;
}