#include "VTuberUDPReceiverComponent.h"

#include "Common/UdpSocketBuilder.h"
#include "Common/UdpSocketReceiver.h"
#include "Interfaces/IPv4/IPv4Address.h"
#include "Interfaces/IPv4/IPv4Endpoint.h"
#include "Sockets.h"
#include "SocketSubsystem.h"
#include "Async/Async.h"

#include "Dom/JsonObject.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace  // auxiliary function to chey likely JSON
{
	bool IsLikelyJsonPacket(const FArrayReaderPtr& Data)
	{
		if (!Data.IsValid() || Data->Num() <= 0)
		{
			return false;
		}

		const uint8* Bytes = Data->GetData();
		const int32 NumBytes = Data->Num();

		for (int32 Index = 0; Index < NumBytes; ++Index)
		{
			const uint8 Byte = Bytes[Index];

			// Ignorar espacios, tabs y saltos de línea.
			if (Byte == ' ' || Byte == '\t' || Byte == '\r' || Byte == '\n')
			{
				continue;
			}

			return Byte == '{' || Byte == '[';
		}

		return false;
	}
}



UVTuberUDPReceiverComponent::UVTuberUDPReceiverComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UVTuberUDPReceiverComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	CloseReceiverPort();
	Super::EndPlay(EndPlayReason);
}

bool UVTuberUDPReceiverComponent::OpenReceiverPort()
{
	if (bIsOpen.load())
	{
		UE_LOG(LogTemp, Warning, TEXT("UDP Receiver already open on port %d."), ListenPort);
		return true;
	}

	if (ListenPort <= 0 || ListenPort > 65535)
	{
		UE_LOG(LogTemp, Error, TEXT("UDP Receiver invalid port: %d"), ListenPort);
		return false;
	}

	FIPv4Address ParsedAddress;
	if (!FIPv4Address::Parse(ListenAddress, ParsedAddress))
	{
		UE_LOG(LogTemp, Error, TEXT("UDP Receiver invalid address: %s"), *ListenAddress);
		return false;
	}

	const FIPv4Endpoint Endpoint(ParsedAddress, ListenPort);

	ListenSocket = FUdpSocketBuilder(TEXT("VTuberUDPReceiverSocket"))
		.AsNonBlocking()
		.AsReusable()
		.BoundToEndpoint(Endpoint)
		.WithReceiveBufferSize(ReceiveBufferSize);

	if (!ListenSocket)
	{
		UE_LOG(LogTemp, Error, TEXT("UDP Receiver failed to create socket. Address=%s Port=%d"), *ListenAddress, ListenPort);
		CloseReceiverPort();
		return false;
	}

	SocketReceiver = new FUdpSocketReceiver(ListenSocket, FTimespan::FromMilliseconds(10), TEXT("VTuberUDPReceiverThread"));

	if (!SocketReceiver)
	{
		UE_LOG(LogTemp, Error, TEXT("UDP Receiver failed to create FUdpSocketReceiver."));
		CloseReceiverPort();
		return false;
	}

	SocketReceiver->OnDataReceived().BindUObject(this, &UVTuberUDPReceiverComponent::HandleReceivedData);
	SocketReceiver->Start();

	bIsOpen.store(true);

	UE_LOG(LogTemp, Log, TEXT("UDP Receiver opened. Address=%s Port=%d"), *ListenAddress, ListenPort);
	return true;
}

void UVTuberUDPReceiverComponent::CloseReceiverPort()
{
	bIsOpen.store(false);
	bHasNewPacket.store(false);
	bHasNewMessage.store(false);
	LastPacketTimeSeconds.store(-1.0);

	if (SocketReceiver)
	{
		SocketReceiver->Stop();

		delete SocketReceiver;
		SocketReceiver = nullptr;
	}

	if (ListenSocket)
	{
		ListenSocket->Close();

		ISocketSubsystem* SocketSubsystem =
			ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM);

		if (SocketSubsystem)
		{
			SocketSubsystem->DestroySocket(ListenSocket);
		}

		ListenSocket = nullptr;
	}

	{
		FScopeLock Lock(&PacketMutex);
		LatestPacket.Reset();
	}

	{
		FScopeLock Lock(&MessageMutex);
		LatestMessage.Reset();
	}

	UE_LOG(LogTemp, Log, TEXT("UDP Receiver closed."));
}

bool UVTuberUDPReceiverComponent::IsReceiverOpen() const
{
	return bIsOpen.load() && ListenSocket != nullptr && SocketReceiver != nullptr;
}

bool UVTuberUDPReceiverComponent::GetLatestMessage(FString& OutMessage)
{
	if (!bHasNewMessage.exchange(false))
	{
		return false;
	}

	FScopeLock Lock(&MessageMutex);
	OutMessage = LatestMessage;
	return true;
}

void UVTuberUDPReceiverComponent::HandleReceivedData(
	const FArrayReaderPtr& Data,
	const FIPv4Endpoint& Endpoint)
{
	if (!Data.IsValid() || Data->Num() <= 0)
	{
		return;
	}
	// Always Save Data original
	{
		FScopeLock Lock(&PacketMutex);

		LatestPacket.Reset();
		LatestPacket.Append(
			Data->GetData(),
			Data->Num()
		);
	}

	bHasNewPacket.store(true);
	LastPacketTimeSeconds.store(FPlatformTime::Seconds());
	if (!IsLikelyJsonPacket(Data))
	{
		return;
	}

	//temporaly code for json
	TArray<uint8> LocalBytes;
	LocalBytes.SetNumUninitialized(Data->Num() + 1);

	FMemory::Memcpy(
		LocalBytes.GetData(),
		Data->GetData(),
		Data->Num()
	);

	LocalBytes[Data->Num()] = 0;

	const FString Message = UTF8_TO_TCHAR(
		reinterpret_cast<const char*>(LocalBytes.GetData())
	);

	{
		FScopeLock Lock(&MessageMutex);
		LatestMessage = Message;
	}

	bHasNewMessage.store(true);
	LastPacketTimeSeconds.store(FPlatformTime::Seconds());
	{
		FScopeLock Lock(&PacketMutex);

		LatestPacket.Reset();
		LatestPacket.Append(
			Data->GetData(),
			Data->Num()
		);
	}

	UE_LOG(
		LogTemp,
		Log,
		TEXT("UDP packet received: %d bytes"),
		Data->Num()
	);
	TWeakObjectPtr<UVTuberUDPReceiverComponent> WeakThis(this);

	AsyncTask(
		ENamedThreads::GameThread,
		[WeakThis, Message]()
		{
			if (!WeakThis.IsValid())
			{
				return;
			}

			UVTuberUDPReceiverComponent* StrongThis = WeakThis.Get();

			if (!StrongThis || !StrongThis->bIsOpen.load())
			{
				return;
			}

			StrongThis->OnMessageReceived.Broadcast(Message);
		}
	);
}


bool UVTuberUDPReceiverComponent::TryParseLatestFaceFrame(FVTuberFaceFrame& OutFrame)
{
	FString Message;
	if (!GetLatestMessage(Message))
	{
		return false;
	}

	TSharedPtr<FJsonObject> JsonObject;
	const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(Message);

	if (!FJsonSerializer::Deserialize(Reader, JsonObject) || !JsonObject.IsValid())
	{
		UE_LOG(LogTemp, Warning, TEXT("UDP JSON parse failed: %s"), *Message);
		return false;
	}

	auto ReadNumber = [&](const FString& Key, float DefaultValue) -> float
		{
			double Value = 0.0;
			if (JsonObject->TryGetNumberField(Key, Value))
			{
				return static_cast<float>(Value);
			}
			return DefaultValue;
		};

	auto ReadBool = [&](const FString& Key, bool DefaultValue) -> bool
		{
			bool Value = false;
			if (JsonObject->TryGetBoolField(Key, Value))
			{
				return Value;
			}
			return DefaultValue;
		};

	OutFrame.bHasFace = ReadBool(TEXT("hasFace"), true);
	OutFrame.TimeSeconds = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;

	OutFrame.Yaw = ReadNumber(TEXT("yaw"), 0.f);
	OutFrame.Pitch = ReadNumber(TEXT("pitch"), 0.f);
	OutFrame.Roll = ReadNumber(TEXT("roll"), 0.f);

	OutFrame.JawOpen = FMath::Clamp(ReadNumber(TEXT("jaw"), 0.f), 0.f, 1.f);
	OutFrame.BlinkL = FMath::Clamp(ReadNumber(TEXT("blinkL"), 0.f), 0.f, 1.f);
	OutFrame.BlinkR = FMath::Clamp(ReadNumber(TEXT("blinkR"), 0.f), 0.f, 1.f);
	OutFrame.Smile = FMath::Clamp(ReadNumber(TEXT("smile"), 0.f), 0.f, 1.f);

	return true;
}


float UVTuberUDPReceiverComponent::GetSecondsSinceLastPacket() const
{
	const double LastTime = LastPacketTimeSeconds.load();

	if (LastTime < 0.0)
	{
		return -1.f;
	}

	return static_cast<float>(FPlatformTime::Seconds() - LastTime);
}

bool UVTuberUDPReceiverComponent::HasRecentPacket(float MaxAgeSeconds) const
{
	if (MaxAgeSeconds <= 0.f)
	{
		return false;
	}

	const float Age = GetSecondsSinceLastPacket();
	return Age >= 0.f && Age <= MaxAgeSeconds;
}

bool UVTuberUDPReceiverComponent::GetLatestPacket(
	TArray<uint8>& OutPacket) 
{
	if (!bHasNewPacket.exchange(false))
	{
		OutPacket.Reset();
		return false;
	}

	FScopeLock Lock(&PacketMutex);

	if (LatestPacket.IsEmpty())
	{
		OutPacket.Reset();
		return false;
	}

	OutPacket = LatestPacket;
	return true;
}
