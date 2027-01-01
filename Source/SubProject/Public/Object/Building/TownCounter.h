#pragma once

#include "Object/TownScenery.h"
#include "TownCounter.generated.h"

// The counter of the player's shop. +X faces the customers. The business subsystem puts it up in the hall.
UCLASS()
class SUBPROJECT_API ATownCounter : public ATownScenery
{
    GENERATED_BODY()
public:
    ATownCounter();
    static constexpr int32 Seats = 3;
    // Where guests from other islands buy. The owner works behind it instead.
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Shop")
    TObjectPtr<class UTownInteractionPoint> Point;
    // Index 0 is the owner in the middle, then one place on each side for staff.
    FVector StaffSpot(int32 Index) const;
    FVector CustomerSpot(int32 Index) const;
    void SetGoods(int32 Index,class UStaticMesh* Mesh,class UMaterialInterface* Finish);

private:
    UPROPERTY(VisibleAnywhere)
    TArray<TObjectPtr<class UStaticMeshComponent>> Goods;
};
