#pragma once

#include "CoreMinimal.h"

// What has to find a place. Cells count like ATownGrid: right, then down from the north-west.
enum class ETownSite : uint8 { Public, Home, Pond, Fruit, Tree };

struct FTownSite
{
    FName Id;
    ETownSite Kind = ETownSite::Tree;
    FIntPoint Size = FIntPoint(1,1);
};

// Runs from one coast to the other in reaches of eight cells. Each reach drifts up to three cells sideways.
struct FTownRiverCourse
{
    static constexpr int32 Reach = 8;
    // A bridge covers these cells of a straight reach.
    static constexpr int32 BridgeFrom = 3, BridgeTo = 6;

    bool bEastward = false;
    // First cell of the land, along the flow.
    int32 Start = 0;
    // The middle of the river at every joint, as a cell corner across the flow.
    TArray<int32> Line;
    TArray<int32> Bridges;

    bool IsEmpty() const { return Line.Num()<2; }
    // The middle and the sideways slope at a distance in cells from the start of the land.
    double Middle(double Along,double& Slope) const;
    bool IsWet(FIntPoint Cell) const;
    bool IsBridge(FIntPoint Cell) const;
    // Kept free so nobody can wall a bridge off.
    bool IsBridgeEnd(FIntPoint Cell) const;
};

// Where everything stands on one island. Only numbers: no world, no clock and no global chance,
// so a seed gives the same plan on every machine. Changing the rules below moves the villages in existing saves.
struct FTownIslandPlan
{
    struct FLand
    {
        FIntPoint Dimensions;
        FIntPoint Editable;
        int32 Beach = 0;
    };
    FTownRiverCourse River;
    // The cell where a new player arrives.
    FIntPoint Square = FIntPoint::ZeroValue;
    // North-west cell of every site.
    TMap<FName,FIntPoint> Sites;

    // False when no arrangement leaves every door, tree and shore within reach on foot.
    bool Make(int32 Seed,const FLand& Land,TArray<FTownSite> Wanted);
    uint32 Fingerprint() const;
};
