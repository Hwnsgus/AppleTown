#pragma once

#include "GameFramework/Actor.h"
#include "TownFireworks.generated.h"

// One instanced batch of rising and bursting sparks for the summer sky.
UCLASS()
class ATownFireworks : public AActor
{
    GENERATED_BODY()
public:
    ATownFireworks();
    void AddBurst(FVector Center);
    void Animate(double Time);
private:
    UPROPERTY()
    TObjectPtr<class UInstancedStaticMeshComponent> Sparks;
    TArray<FVector> Bursts;
    TArray<FTransform> Poses;
};
