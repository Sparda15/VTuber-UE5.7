#include "VTuberTestAvatar.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

AVTuberTestAvatar::AVTuberTestAvatar()
{
    RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
    HeadRoot = CreateDefaultSubobject<USceneComponent>(TEXT("HeadPivot"));
    HeadRoot->SetupAttachment(RootComponent);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    auto Part = [&](const TCHAR* Name, USceneComponent* Parent)
    {
        auto* Mesh = CreateDefaultSubobject<UStaticMeshComponent>(Name);
        Mesh->SetupAttachment(Parent);
        Mesh->SetStaticMesh(Sphere.Object);
        Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        return Mesh;
    };
    Head = Part(TEXT("Head"), HeadRoot);
    Face = Part(TEXT("FacePanel"), HeadRoot);
    EyeL = Part(TEXT("LeftEye"), HeadRoot);
    EyeR = Part(TEXT("RightEye"), HeadRoot);
    Mouth = Part(TEXT("Mouth"), HeadRoot);
    EarL = Part(TEXT("LeftEar"), HeadRoot);
    EarR = Part(TEXT("RightEar"), HeadRoot);
    Antenna = Part(TEXT("Antenna"), HeadRoot);
    Torso = Part(TEXT("Torso"), RootComponent);
}

void AVTuberTestAvatar::ColorMesh(UStaticMeshComponent* Mesh, FLinearColor Color, bool bUnlit)
{
    auto* Material = LoadObject<UMaterialInterface>(nullptr, bUnlit
        ? TEXT("/Game/VTuberTests/Materials/M_Flat.M_Flat")
        : TEXT("/Game/VTuberTests/Materials/M_Soft.M_Soft"));
    if (Material)
    {
        auto* Dynamic = UMaterialInstanceDynamic::Create(Material, this);
        Dynamic->SetVectorParameterValue(TEXT("Color"), Color);
        Mesh->SetMaterial(0, Dynamic);
    }
}

void AVTuberTestAvatar::OnConstruction(const FTransform& Transform)
{
    Super::OnConstruction(Transform);
    Head->SetRelativeScale3D(FVector(bFlat2D ? .025f : .85f, 1.15f, 1.05f));
    Face->SetRelativeLocation(FVector(bFlat2D ? 2 : 35, 0, 0));
    Face->SetRelativeScale3D(FVector(bFlat2D ? .015f : .22f, .92f, .72f));
    const float Front = bFlat2D ? 3.5f : 47.f;
    EyeL->SetRelativeLocation(FVector(Front, -21, 12));
    EyeR->SetRelativeLocation(FVector(Front, 21, 12));
    Mouth->SetRelativeLocation(FVector(Front, 0, -19));
    EarL->SetRelativeLocation(FVector(0, -61, 0));
    EarR->SetRelativeLocation(FVector(0, 61, 0));
    EarL->SetRelativeScale3D(FVector(bFlat2D ? .025f : .45f, .24f, .43f));
    EarR->SetRelativeScale3D(EarL->GetRelativeScale3D());
    Antenna->SetRelativeLocation(FVector(0, 0, 64));
    Antenna->SetRelativeScale3D(FVector(bFlat2D ? .025f : .16f, .16f, .16f));
    Torso->SetRelativeLocation(FVector(-6, 0, -78));
    Torso->SetRelativeScale3D(FVector(bFlat2D ? .025f : .65f, 1.05f, .45f));
    ColorMesh(Head, BodyColor, bFlat2D);
    ColorMesh(Torso, BodyColor, bFlat2D);
    ColorMesh(Face, FLinearColor(.015f, .027f, .055f), bFlat2D);
    for (auto* Mesh : {EyeL.Get(), EyeR.Get(), Mouth.Get()})
        ColorMesh(Mesh, FLinearColor(.82f, 1.f, .95f), true);
    for (auto* Mesh : {EarL.Get(), EarR.Get(), Antenna.Get()})
        ColorMesh(Mesh, FLinearColor(1.f, .28f, .08f), bFlat2D);
    ApplyTrackingFrame(FVTuberFaceFrame{});
}

void AVTuberTestAvatar::ApplyTrackingFrame(const FVTuberFaceFrame& Frame)
{
    const bool bValid = Frame.bHasFace;
    const float Left = bValid ? FMath::Clamp(Frame.BlinkL, 0.f, 1.f) : 0.f;
    const float Right = bValid ? FMath::Clamp(Frame.BlinkR, 0.f, 1.f) : 0.f;
    const float Jaw = bValid ? FMath::Clamp(Frame.JawOpen, 0.f, 1.f) : 0.f;
    const float Smile = bValid ? FMath::Clamp(Frame.Smile, 0.f, 1.f) : 0.f;
    // The planar puppet tilts in its plane; the 3D puppet uses all three axes.
    HeadRoot->SetRelativeRotation(bValid
        ? (bFlat2D ? FRotator(0, 0, Frame.Roll) : FRotator(Frame.Pitch, Frame.Yaw, Frame.Roll))
        : FRotator::ZeroRotator);
    if (bFlat2D)
        HeadRoot->SetRelativeLocation(FVector(0, bValid ? Frame.Yaw * .2f : 0, bValid ? Frame.Pitch * .2f : 0));
    EyeL->SetRelativeScale3D(FVector(.025f, .13f, FMath::Lerp(.19f, .025f, Left)));
    EyeR->SetRelativeScale3D(FVector(.025f, .13f, FMath::Lerp(.19f, .025f, Right)));
    Mouth->SetRelativeScale3D(FVector(.025f, .24f + Smile * .16f, .025f + Jaw * .22f));
}
