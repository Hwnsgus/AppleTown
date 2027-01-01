#pragma once

#include "GameFramework/Actor.h"
#include "TownFurniture.generated.h"

// Physical representation only. The decoration subsystem owns the footprint and turns.
UCLASS(Transient, NotBlueprintable)
class SUBPROJECT_API ATownFurniture : public AActor
{
    GENERATED_BODY()
public:
    ATownFurniture();
    void Display(class UStaticMesh* Mesh, const FTransform& Pose, class UMaterialInterface* Finish);
    // Adds what this kind of furniture can do. A bed offers sleep, a bench offers crafting and a lamp gives light.
    void Equip(FName Item);
    FName Item() const { return Kind; }
private:
    FName Kind;
    UPROPERTY()
    TObjectPtr<class UStaticMeshComponent> Model;

    UPROPERTY()
    TObjectPtr<class UBoxComponent> Body;
};
