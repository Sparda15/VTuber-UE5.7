#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "VTuberFaceTypes.h"
#include "VTuberTestAvatar.generated.h"

class UStaticMeshComponent;

/** Small procedural puppet for testing the same tracking frame in 2D and 3D. */
UCLASS(Blueprintable)
class VTUBERLAB_API AVTuberTestAvatar : public AActor
{
    GENERATED_BODY()
public:
    AVTuberTestAvatar();
    virtual void OnConstruction(const FTransform& Transform) override;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="VTuber Test")
    bool bFlat2D = false;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="VTuber Test")
    FLinearColor BodyColor = FLinearColor(0.04f, 0.65f, 0.7f);

    UFUNCTION(BlueprintCallable, Category="VTuber Test")
    void ApplyTrackingFrame(const FVTuberFaceFrame& Frame);

private:
    UPROPERTY() TObjectPtr<USceneComponent> HeadRoot;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Head;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Face;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> EyeL;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> EyeR;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Mouth;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> EarL;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> EarR;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Antenna;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Torso;
    void ColorMesh(UStaticMeshComponent* Mesh, FLinearColor Color, bool bUnlit);
};
