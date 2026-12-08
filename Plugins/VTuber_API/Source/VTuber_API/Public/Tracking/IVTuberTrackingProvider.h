#pragma once

#include "CoreMinimal.h"
#include "VTuberFaceTypes.h"

class UCameraTrackingComponent;

class IVTuberTrackingProvider
{
public:
	virtual ~IVTuberTrackingProvider() = default;

	virtual bool Initialize(UCameraTrackingComponent* InOwner)
	{
		Owner = InOwner;
		return Owner != nullptr;
	}

	virtual void Shutdown()
	{
		Owner = nullptr;
	}

	virtual bool Update(float DeltaTime, FVTuberFaceFrame& OutFrame) = 0;

protected:
	UCameraTrackingComponent* Owner = nullptr;
};