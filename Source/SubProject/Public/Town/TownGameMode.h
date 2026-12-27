#pragma once

#include "GameFramework/GameModeBase.h"
#include "TownGameMode.generated.h"

UCLASS()
class SUBPROJECT_API ATownGameMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    ATownGameMode();
    virtual void StartPlay() override;
};
