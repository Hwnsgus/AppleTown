#pragma once

#include "GameFramework/Actor.h"
#include "TownScenery.generated.h"

// The footprint stays small for broad crowns, overhanging roofs and projecting signboards.
UCLASS()
class SUBPROJECT_API ATownScenery : public AActor
{
    GENERATED_BODY()
public:
    ATownScenery();
    virtual void OnConstruction(const FTransform& Transform) override;
    UPROPERTY(VisibleAnywhere, Category="Scenery")
    TObjectPtr<class UStaticMeshComponent> Model;

    UPROPERTY(EditAnywhere, Category="Scenery")
    FVector HalfSize = FVector(0);

private:
    UPROPERTY(VisibleAnywhere)
    TObjectPtr<class UBoxComponent> Solid;
};
