#pragma once

#include "CoreMinimal.h"
#include "VTuberFaceTypes.h"

class VTUBER_API_API FOpenSeeFacePacketParser
{
public:
	static constexpr int32 LandmarkCount = 68;
	static constexpr int32 Point3DCount = 70;
	static constexpr int32 FeatureCount = 14;
	static constexpr int32 FrameSizeBytes = 1785;

	static bool ParseFirstFace(
		const TArray<uint8>& Packet,
		FVTuberFaceFrame& OutFrame);

private:
	static bool ReadUInt8(
		const TArray<uint8>& Packet,
		int32& Offset,
		uint8& OutValue);

	static bool ReadInt32(
		const TArray<uint8>& Packet,
		int32& Offset,
		int32& OutValue);

	static bool ReadFloat(
		const TArray<uint8>& Packet,
		int32& Offset,
		float& OutValue);

	static bool ReadDouble(
		const TArray<uint8>& Packet,
		int32& Offset,
		double& OutValue);

	static bool SkipBytes(
		const TArray<uint8>& Packet,
		int32& Offset,
		int32 NumBytes);
};