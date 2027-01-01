#pragma once

#include "Components/ActorComponent.h"
#include "TownBerthComponent.generated.h"

USTRUCT()
struct FTownBerth
{
    GENERATED_BODY()
    UPROPERTY()
    bool bTaken = false;
    // Where the middle of the body's capsule would be, and which way it would face.
    UPROPERTY()
    FVector_NetQuantize10 Place = FVector::ZeroVector;
    UPROPERTY()
    float Yaw = 0.f;
};

// Where a player is seen while they rest. Only the picture moves there. The character stays where it stood,
// so nobody is pushed out of the way, nobody can get stuck in a bed, and getting up needs no free spot.
UCLASS()
class SUBPROJECT_API UTownBerthComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    UTownBerthComponent();
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

    bool IsTaken() const { return Berth.bTaken; }
    FTransform Pose() const { return FTransform(FRotator(0,Berth.Yaw,0),Berth.Place); }
    // On the host's computer.
    void Take(const FVector& Place,float Yaw);
    void Leave();

private:
    UPROPERTY(Replicated)
    FTownBerth Berth;
};
