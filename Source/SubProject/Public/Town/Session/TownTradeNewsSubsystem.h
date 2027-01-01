#pragma once

#include "Subsystems/WorldSubsystem.h"
#include "TownTradeNewsSubsystem.generated.h"

// Shows guests the counters of the host's island: the stall, the cafe and the host's own shop. It sells nothing.
UCLASS()
class SUBPROJECT_API UTownTradeNewsSubsystem : public UWorldSubsystem
{
    GENERATED_BODY()
public:
    virtual void OnWorldBeginPlay(UWorld& World) override;
    virtual void Deinitialize() override;

private:
    FTimerHandle Timer;
    void Update();
    void Publish(class ATownGameState& State) const;
    void Follow(const ATownGameState& State) const;
};
