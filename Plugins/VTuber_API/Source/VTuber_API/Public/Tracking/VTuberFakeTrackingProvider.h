#pragma once

#include "CoreMinimal.h"
#include "Tracking/IVTuberTrackingProvider.h"

class FVTuberFakeTrackingProvider final : public IVTuberTrackingProvider
{
public:
	virtual bool Update(float DeltaTime, FVTuberFaceFrame& OutFrame) override;

private:
	float Time = 0.f;
};