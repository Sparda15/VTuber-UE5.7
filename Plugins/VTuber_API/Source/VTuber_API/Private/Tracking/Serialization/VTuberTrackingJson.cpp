#include "Tracking/Serialization/VTuberTrackingJson.h"

#include "Dom/JsonObject.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

bool FVTuberTrackingJson::Parse(
	const FString& Json,
	FVTuberFaceFrame& OutFrame)
{
	if (Json.IsEmpty())
	{
		return false;
	}

	TSharedPtr<FJsonObject> JsonObject;
	const TSharedRef<TJsonReader<>> Reader =
		TJsonReaderFactory<>::Create(Json);

	if (!FJsonSerializer::Deserialize(Reader, JsonObject) ||
		!JsonObject.IsValid())
	{
		return false;
	}

	auto ReadFloat =
		[&JsonObject](const TCHAR* FieldName, float DefaultValue)
		{
			double Value = 0.0;

			if (JsonObject->TryGetNumberField(FieldName, Value))
			{
				return static_cast<float>(Value);
			}

			return DefaultValue;
		};

	bool bHasFace = true;
	JsonObject->TryGetBoolField(TEXT("hasFace"), bHasFace);

	OutFrame.bHasFace = bHasFace;
	OutFrame.Yaw = ReadFloat(TEXT("yaw"), 0.f);
	OutFrame.Pitch = ReadFloat(TEXT("pitch"), 0.f);
	OutFrame.Roll = ReadFloat(TEXT("roll"), 0.f);

	OutFrame.JawOpen = FMath::Clamp(
		ReadFloat(TEXT("jaw"), 0.f), 0.f, 1.f);

	OutFrame.BlinkL = FMath::Clamp(
		ReadFloat(TEXT("blinkL"), 0.f), 0.f, 1.f);

	OutFrame.BlinkR = FMath::Clamp(
		ReadFloat(TEXT("blinkR"), 0.f), 0.f, 1.f);

	OutFrame.Smile = FMath::Clamp(
		ReadFloat(TEXT("smile"), 0.f), 0.f, 1.f);

	return true;
}