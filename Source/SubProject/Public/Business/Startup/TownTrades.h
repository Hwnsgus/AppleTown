#pragma once

#include "CoreMinimal.h"

// One thing a shop can sell. IDs are written to saves.
struct FTownGood
{
    FName Id;
    FText Name;
    // Icon name without the T_ prefix. An inventory item uses its own ID instead.
    FName Icon;
    int32 Price;
};

// A kind of business. Adding a row to the table is enough to offer a new one.
struct FTownTrade
{
    FName Id;
    FText Name;
    FText Hint;
    FName Icon;
    TArray<FTownGood> Goods;
    // Offered on the panel. A plan accepts any other short name as well.
    TArray<FString> Names;
};

namespace TownTrades
{
    SUBPROJECT_API TConstArrayView<FTownTrade> All();
    SUBPROJECT_API const FTownTrade* Find(FName Trade);
    SUBPROJECT_API const FTownGood* FindGood(FName Trade,FName Good);
    // Ingredients are paid only for what was sold, so an unsold day never costs anything.
    constexpr int32 Cost(int32 Price) { return Price*2/5; }
}
