#pragma once

#include "GameFramework/Actor.h"
#include "TownGrid.generated.h"

class UBoxComponent;

// One coordinate frame per floor. Cells count right (+Y) and down (-X) from the north-west.
UCLASS()
class SUBPROJECT_API ATownGrid : public AActor
{
    GENERATED_BODY()
public:
    ATownGrid();
    virtual void OnConstruction(const FTransform& Transform) override;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Grid", meta=(Units="cm",ClampMin="1"))
    float TileCm = 100.f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Grid")
    FIntPoint Dimensions = FIntPoint(6,6);

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Grid")
    FIntPoint Editable = FIntPoint(6,6);

    // Extra walkable cells on each beach. The remaining outer ring is water.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Grid", meta=(ClampMin="0"))
    int32 Beach = 0;

    UFUNCTION(BlueprintPure, Category="Grid")
    FIntPoint EditableStart() const { return (Dimensions-Editable)/2; }

    UFUNCTION(BlueprintPure, Category="Grid")
    FIntPoint WalkableSize() const { return Editable + FIntPoint(Beach,Beach)*2; }

    UFUNCTION(BlueprintPure, Category="Grid")
    bool WorldToCell(FVector World, FIntPoint& Cell) const;

    UFUNCTION(BlueprintPure, Category="Grid")
    FVector CellCenter(FIntPoint Cell) const;

    // Bounds only. The decoration subsystem checks occupancy separately.
    UFUNCTION(BlueprintPure, Category="Grid")
    bool IsInEditableBounds(FIntPoint TopLeft, FIntPoint Size) const;

    UFUNCTION(BlueprintCallable, Category="Grid")
    void Configure(FIntPoint FullSize, FIntPoint EditSize, int32 Shore, float UnitCm);

private:
    UPROPERTY(VisibleAnywhere, Category="Grid")
    TObjectPtr<UBoxComponent> Floor;

    UPROPERTY(VisibleAnywhere, Category="Grid")
    TArray<TObjectPtr<UBoxComponent>> Borders;

    void Rebuild();
};
