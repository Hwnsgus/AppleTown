#pragma once

#include "GameFramework/Actor.h"
#include "TownDecorationCursor.generated.h"

// A collision-free full-size sample and a small patch of ground markings for the local editor.
UCLASS(Transient,NotBlueprintable)
class SUBPROJECT_API ATownDecorationCursor : public AActor
{
    GENERATED_BODY()
public:
    ATownDecorationCursor();
    void Show(const class ATownGrid& Grid,FIntPoint Cell,FIntPoint Size,class UStaticMesh* Mesh,
        const FTransform& Pose,class UMaterialInterface* Finish);
private:
    UPROPERTY()
    TObjectPtr<class UInstancedStaticMeshComponent> Marks;
    UPROPERTY()
    TObjectPtr<class UStaticMeshComponent> Sample;
    FIntPoint LastCell=FIntPoint(-1,-1);
    FIntPoint LastSize=FIntPoint::ZeroValue;
};
