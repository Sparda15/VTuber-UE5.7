#pragma once

#include "CoreMinimal.h"
#include "VTuberFaceTypes.h"

class VTUBER_API_API FVTuberTrackingJson
{
public:
	static bool Parse(
		const FString& Json,
		FVTuberFaceFrame& OutFrame
	);
};