#pragma once

#include "CoreMinimal.h"

class ATownGrid;
class UTownDecorationSubsystem;

// Walkable cells of the island, or of a room while somebody is in it. Fixed scenery is measured once. Furniture is read live from the decoration layer.
class SUBPROJECT_API FTownWalkMap
{
public:
    // The address of the room, or none for the island.
    void Build(UWorld& World,const ATownGrid& Ground,const UTownDecorationSubsystem& Decoration,FName Address=NAME_None);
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
    FName Room;
    int32 Index(FIntPoint Cell) const { return Cell.Y*Size.X+Cell.X; }
};
