#include "Tracking/VTuberUDPTrackingProvider.h"

#include "CameraTrackingComponent.h"
#include "VTuberUDPReceiverComponent.h"


#include "Tracking/Serialization/OpenSeeFacePacketParser.h"
#include "Tracking/Serialization/VTuberTrackingJson.h"

bool FVTuberUDPTrackingProvider::Initialize(
	UCameraTrackingComponent* InOwner)
{
	if (!IVTuberTrackingProvider::Initialize(InOwner))
	{
		UE_LOG(
			LogTemp,
			Error,
			TEXT("UDPTrackingProvider: invalid CameraTracking owner.")
		);

		return false;
	}

	AActor* OwnerActor = InOwner->GetOwner();
	if (!IsValid(OwnerActor))
	{
		UE_LOG(
			LogTemp,
			Error,
			TEXT("UDPTrackingProvider: owner Actor is invalid.")
		);

		IVTuberTrackingProvider::Shutdown();
		return false;
	}

	UVTuberUDPReceiverComponent* FoundReceiver =
		OwnerActor->FindComponentByClass<UVTuberUDPReceiverComponent>();

	if (!IsValid(FoundReceiver))
	{
		UE_LOG(
			LogTemp,
			Error,
			TEXT("UDPTrackingProvider: no VTuberUDPReceiverComponent found on owner.")
		);

		IVTuberTrackingProvider::Shutdown();
		return false;
	}

	Receiver = FoundReceiver;

	if (!FoundReceiver->IsReceiverOpen())
	{
		if (!FoundReceiver->OpenReceiverPort())
		{
			UE_LOG(
				LogTemp,
				Error,
				TEXT("UDPTrackingProvider: receiver port could not be opened.")
			);

			Receiver.Reset();
			IVTuberTrackingProvider::Shutdown();
			return false;
		}
		bOpenedReceiverByProvider = true;
	}
	else
	{
		bOpenedReceiverByProvider = false;
	}

	UE_LOG(
		LogTemp,
		Log,
		TEXT("UDPTrackingProvider initialized.")
	);

	return true;
}

void FVTuberUDPTrackingProvider::Shutdown()
{
	UVTuberUDPReceiverComponent* ReceiverComponent = Receiver.Get();

	if (bOpenedReceiverByProvider && IsValid(ReceiverComponent))
	{
		ReceiverComponent->CloseReceiverPort();
	}

	bOpenedReceiverByProvider = false;
	Receiver.Reset();
	IVTuberTrackingProvider::Shutdown();
}

bool FVTuberUDPTrackingProvider::Update(
	float DeltaTime,
	FVTuberFaceFrame& OutFrame)
{
	UVTuberUDPReceiverComponent* ReceiverComponent = Receiver.Get();

	if (!IsValid(ReceiverComponent))
	{
		return false;
	}

	TArray<uint8> Packet;

	if (!ReceiverComponent->GetLatestPacket(Packet))
	{
		return false;
	}

	FVTuberFaceFrame ParsedFrame;

	if (!FOpenSeeFacePacketParser::ParseFirstFace(Packet, ParsedFrame))
	{
		return false;
	}

	ParsedFrame.TimeSeconds =
		Owner && Owner->GetWorld()
		? Owner->GetWorld()->GetTimeSeconds()
		: 0.f;

	OutFrame = ParsedFrame;
	return true;
}
