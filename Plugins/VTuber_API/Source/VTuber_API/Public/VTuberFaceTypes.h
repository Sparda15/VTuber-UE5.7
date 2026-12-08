#pragma once

#include "CoreMinimal.h"
#include "VTuberFaceTypes.generated.h"

USTRUCT(BlueprintType)
struct FVTuberFaceFrame
{
	GENERATED_BODY()

	// Validez
	UPROPERTY(BlueprintReadOnly, Category = "VTuber|Face")
	bool bHasFace = false;

	// Timestamp
	UPROPERTY(BlueprintReadOnly, Category = "VTuber|Face")
	float TimeSeconds = 0.f;

	// Rotacion cabeza (grados)
	UPROPERTY(BlueprintReadOnly, Category = "VTuber|Pose")
	float Yaw = 0.f;

	UPROPERTY(BlueprintReadOnly, Category = "VTuber|Pose")
	float Pitch = 0.f;

	UPROPERTY(BlueprintReadOnly, Category = "VTuber|Pose")
	float Roll = 0.f;

	// Expresiones normalizadas 0-1
	UPROPERTY(BlueprintReadOnly, Category = "VTuber|Eyes")
	float BlinkL = 0.f;

	UPROPERTY(BlueprintReadOnly, Category = "VTuber|Eyes")
	float BlinkR = 0.f;

	UPROPERTY(BlueprintReadOnly, Category = "VTuber|Eyes")
	float EyeYaw = 0.f;   // -1..1 (opcional futuro)

	UPROPERTY(BlueprintReadOnly, Category = "VTuber|Eyes")
	float EyePitch = 0.f; // -1..1 (opcional futuro)

	UPROPERTY(BlueprintReadOnly, Category = "VTuber|Mouth")
	float JawOpen = 0.f;

	UPROPERTY(BlueprintReadOnly, Category = "VTuber|Mouth")
	float Smile = 0.f;

	// Vowels (opcional)
	UPROPERTY(BlueprintReadOnly, Category = "VTuber|Mouth")
	float VowelA = 0.f;

	UPROPERTY(BlueprintReadOnly, Category = "VTuber|Mouth")
	float VowelI = 0.f;

	UPROPERTY(BlueprintReadOnly, Category = "VTuber|Mouth")
	float VowelU = 0.f;

	UPROPERTY(BlueprintReadOnly, Category = "VTuber|Mouth")
	float VowelE = 0.f;

	UPROPERTY(BlueprintReadOnly, Category = "VTuber|Mouth")
	float VowelO = 0.f;

	UPROPERTY(BlueprintReadOnly, Category = "VTuber|Mouth")
	float BlinkLeft = 0.f;

	UPROPERTY(BlueprintReadOnly, Category = "VTuber|Mouth")
	float BlinkRight = 0.f;
};
