#include "Tracking/Serialization/OpenSeeFacePacketParser.h"

namespace
{
	bool CanRead(
		const TArray<uint8>& Packet,
		const int32 Offset,
		const int32 NumBytes)
	{
		return Offset >= 0
			&& NumBytes >= 0
			&& Offset <= Packet.Num()
			&& NumBytes <= Packet.Num() - Offset;
	}
}

bool FOpenSeeFacePacketParser::ReadUInt8(
	const TArray<uint8>& Packet,
	int32& Offset,
	uint8& OutValue)
{
	if (!CanRead(Packet, Offset, sizeof(uint8)))
	{
		return false;
	}

	OutValue = Packet[Offset];
	Offset += sizeof(uint8);
	return true;
}

bool FOpenSeeFacePacketParser::ReadInt32(
	const TArray<uint8>& Packet,
	int32& Offset,
	int32& OutValue)
{
	if (!CanRead(Packet, Offset, sizeof(int32)))
	{
		return false;
	}

	FMemory::Memcpy(
		&OutValue,
		Packet.GetData() + Offset,
		sizeof(int32));

	Offset += sizeof(int32);
	return true;
}

bool FOpenSeeFacePacketParser::ReadFloat(
	const TArray<uint8>& Packet,
	int32& Offset,
	float& OutValue)
{
	if (!CanRead(Packet, Offset, sizeof(float)))
	{
		return false;
	}

	FMemory::Memcpy(
		&OutValue,
		Packet.GetData() + Offset,
		sizeof(float));

	Offset += sizeof(float);
	return true;
}

bool FOpenSeeFacePacketParser::ReadDouble(
	const TArray<uint8>& Packet,
	int32& Offset,
	double& OutValue)
{
	if (!CanRead(Packet, Offset, sizeof(double)))
	{
		return false;
	}

	FMemory::Memcpy(
		&OutValue,
		Packet.GetData() + Offset,
		sizeof(double));

	Offset += sizeof(double);
	return true;
}

bool FOpenSeeFacePacketParser::SkipBytes(
	const TArray<uint8>& Packet,
	int32& Offset,
	const int32 NumBytes)
{
	if (!CanRead(Packet, Offset, NumBytes))
	{
		return false;
	}

	Offset += NumBytes;
	return true;
}

bool FOpenSeeFacePacketParser::ParseFirstFace(
	const TArray<uint8>& Packet,
	FVTuberFaceFrame& OutFrame)
{
	OutFrame = FVTuberFaceFrame{};

	if (Packet.IsEmpty())
	{
		return false;
	}

	if (Packet.Num() % FrameSizeBytes != 0)
	{
		return false;
	}

	int32 Offset = 0;

	double Timestamp = 0.0;
	int32 FaceId = INDEX_NONE;

	float CameraWidth = 0.f;
	float CameraHeight = 0.f;

	float RightEyeOpen = 0.f;
	float LeftEyeOpen = 0.f;

	uint8 bGot3DPoints = 0;
	float Fit3DError = 0.f;

	if (!ReadDouble(Packet, Offset, Timestamp)
		|| !ReadInt32(Packet, Offset, FaceId)
		|| !ReadFloat(Packet, Offset, CameraWidth)
		|| !ReadFloat(Packet, Offset, CameraHeight)
		|| !ReadFloat(Packet, Offset, RightEyeOpen)
		|| !ReadFloat(Packet, Offset, LeftEyeOpen)
		|| !ReadUInt8(Packet, Offset, bGot3DPoints)
		|| !ReadFloat(Packet, Offset, Fit3DError))
	{
		return false;
	}

	// Quaternion bruto de OpenSeeFace.
	if (!SkipBytes(Packet, Offset, sizeof(float) * 4))
	{
		return false;
	}

	float RawEulerX = 0.f;
	float RawEulerY = 0.f;
	float RawEulerZ = 0.f;

	if (!ReadFloat(Packet, Offset, RawEulerX)
		|| !ReadFloat(Packet, Offset, RawEulerY)
		|| !ReadFloat(Packet, Offset, RawEulerZ))
	{
		return false;
	}

	const bool bValid3D =
		bGot3DPoints != 0
		&& FMath::IsFinite(Fit3DError);

	OutFrame.bHasFace = bValid3D;

	if (!bValid3D)
	{
		return true;
	}

	/*
	 * OpenSeeFace/Unity transforma:
	 *
	 * rotation.z = rotation.z - 90
	 * rotation.x = -(rotation.x + 180)
	 *
	 * Primero dejamos explícito el mapeo para comprobar ejes
	 * antes de fijarlo definitivamente.
	 */
	const float ConvertedPitch =
		FMath::UnwindDegrees(-(RawEulerX + 180.f));

	const float ConvertedYaw =
		FMath::UnwindDegrees(-RawEulerY);

	const float ConvertedRoll =
		FMath::UnwindDegrees(RawEulerZ - 90.f);

	OutFrame.Pitch = ConvertedPitch;
	OutFrame.Yaw = ConvertedYaw;
	OutFrame.Roll = ConvertedRoll;

	OutFrame.BlinkLeft = FMath::Clamp(1.f - LeftEyeOpen, 0.f, 1.f);
	OutFrame.BlinkRight = FMath::Clamp(1.f - RightEyeOpen, 0.f, 1.f);

	return true;
}