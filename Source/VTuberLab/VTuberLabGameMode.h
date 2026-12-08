#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "VTuberLabGameMode.generated.h"

UCLASS()
class VTUBERLAB_API AVTuberLabGameMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    virtual void BeginPlay() override;
};
