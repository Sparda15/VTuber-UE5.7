#pragma once

#include "CoreMinimal.h"
#include "Tracking/IVTuberTrackingProvider.h"

class UVTuberUDPReceiverComponent;

class VTUBER_API_API FVTuberUDPTrackingProvider final
	: public IVTuberTrackingProvider
{
public:
	virtual bool Initialize(
		UCameraTrackingComponent* InOwner) override;

	virtual void Shutdown() override;

	virtual bool Update(
		float DeltaTime,
		FVTuberFaceFrame& OutFrame) override;

private:
	TWeakObjectPtr<UVTuberUDPReceiverComponent> Receiver;
	bool bOpenedReceiverByProvider = false;
};