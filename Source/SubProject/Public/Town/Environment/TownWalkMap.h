#pragma once

#include "CoreMinimal.h"

class ATownGrid;
class UTownDecorationSubsystem;

// Walkable cells of the island, or of a room while it is open. Fixed scenery is measured once. Furniture is read live from the decoration layer.
class SUBPROJECT_API FTownWalkMap
{
public:
    void Build(UWorld& World,const ATownGrid& Ground,const UTownDecorationSubsystem& Decoration);
    void Reset();
    bool IsReady() const { return Grid.IsValid() && Layout.IsValid(); }

    bool IsOpen(FIntPoint Cell) const;
    FIntPoint CellAt(const FVector& World) const;
    FVector Center(FIntPoint Cell) const;
    // Shortest walk, where one cell of path counts as 0.6 cells of grass. Residents follow the player's roads.
    bool Find(const FVector& From,FIntPoint Goal,TArray<FVector>& Route) const;
    bool FindOpenNear(FIntPoint Middle,int32 Radius,FRandomStream& Random,FIntPoint& Cell) const;

private:
    TWeakObjectPtr<const ATownGrid> Grid;
    TWeakObjectPtr<const UTownDecorationSubsystem> Layout;
    FIntPoint Size = FIntPoint::ZeroValue;
    TBitArray<> Fixed;
    bool bRoom = false;
    int32 Index(FIntPoint Cell) const { return Cell.Y*Size.X+Cell.X; }
};
