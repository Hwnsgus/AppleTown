#pragma once

#include "Components/InstancedStaticMeshComponent.h"
#include "GameFramework/Actor.h"
#include "TownPathLayer.generated.h"

// One render batch for each tile shape. Stable instance IDs survive swap removal.
UCLASS(Transient, NotBlueprintable)
class SUBPROJECT_API ATownPathLayer : public AActor
{
    GENERATED_BODY()
public:
    ATownPathLayer();
    void Display(FIntPoint Cell, UStaticMesh* Mesh, const FTransform& Pose);
    void Clear();
    int32 TileCount() const { return Tiles.Num(); }
private:
    struct FTile
    {
        UInstancedStaticMeshComponent* Batch;
        FPrimitiveInstanceId Id;
    };
    TMap<FIntPoint,FTile> Tiles;
    UPROPERTY()
    TMap<TObjectPtr<UStaticMesh>,TObjectPtr<UInstancedStaticMeshComponent>> Batches;
};
