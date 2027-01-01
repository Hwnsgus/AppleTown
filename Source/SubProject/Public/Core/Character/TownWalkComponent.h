#pragma once

#include "GameFramework/CharacterMovementComponent.h"
#include "TownWalkComponent.generated.h"

// Walking that knows about running. Each move tells the host whether it was a run, so both sides use the same speed.
UCLASS()
class SUBPROJECT_API UTownWalkComponent : public UCharacterMovementComponent
{
    GENERATED_BODY()
public:
    static constexpr float RunRate = 1.56f;
    void SetRunning(bool bRun) { bRunning=bRun; }
    bool IsRunning() const { return bRunning; }

    virtual float GetMaxSpeed() const override;
    virtual void UpdateFromCompressedFlags(uint8 Flags) override;
    virtual bool ClientUpdatePositionAfterServerUpdate() override;
    virtual class FNetworkPredictionData_Client* GetPredictionData_Client() const override;

private:
    bool bRunning = false;
};
