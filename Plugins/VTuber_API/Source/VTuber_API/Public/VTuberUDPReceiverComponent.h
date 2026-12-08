#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Common/UdpSocketReceiver.h"
#include "Interfaces/IPv4/IPv4Endpoint.h"
#include <atomic>

#include "VTuberFaceTypes.h"

#include "VTuberUDPReceiverComponent.generated.h"

class FUdpSocketReceiver;
class FSocket;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnVTuberUDPMessageReceived, const FString&, Message);

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class VTUBER_API_API UVTuberUDPReceiverComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UVTuberUDPReceiverComponent();

	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "VTuber|UDP")
	int32 ListenPort = 11573;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "VTuber|UDP")
	FString ListenAddress = TEXT("0.0.0.0");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "VTuber|UDP")
	int32 ReceiveBufferSize = 2 * 1024 * 1024;

	UPROPERTY(BlueprintAssignable, Category = "VTuber|UDP")
	FOnVTuberUDPMessageReceived OnMessageReceived;

	UFUNCTION(BlueprintCallable, Category = "VTuber|UDP")
	bool OpenReceiverPort();

	UFUNCTION(BlueprintCallable, Category = "VTuber|UDP")
	void CloseReceiverPort();

	UFUNCTION(BlueprintCallable, Category = "VTuber|UDP")
	bool IsReceiverOpen() const;

	UFUNCTION(BlueprintCallable, Category = "VTuber|UDP")
	bool GetLatestMessage(FString& OutMessage);

	// VTuberFaceTypes

	UFUNCTION(BlueprintCallable, Category = "VTuber|UDP")
	bool TryParseLatestFaceFrame(FVTuberFaceFrame& OutFrame);
	
	//Check UDP Flow stills alive
	UFUNCTION(BlueprintCallable, Category = "VTuber|UDP")
	float GetSecondsSinceLastPacket() const;

	UFUNCTION(BlueprintCallable, Category = "VTuber|UDP")
	bool HasRecentPacket(float MaxAgeSeconds = 1.0f) const;

	UFUNCTION(BlueprintCallable, Category = "VTuber|UDP")
	bool GetLatestPacket(TArray<uint8>& OutPacket);

private:
	FSocket* ListenSocket = nullptr;
	FUdpSocketReceiver* SocketReceiver = nullptr;

	mutable FCriticalSection PacketMutex;
	TArray<uint8> LatestPacket;

	mutable FCriticalSection MessageMutex;
	FString LatestMessage;
	std::atomic<bool> bHasNewMessage{ false };
	std::atomic<bool> bIsOpen{ false };
	std::atomic<double> LastPacketTimeSeconds{ -1.0 };
	std::atomic<bool> bHasNewPacket{ false };
	void HandleReceivedData(const FArrayReaderPtr& Data, const FIPv4Endpoint& Endpoint);

};