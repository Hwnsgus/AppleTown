#pragma once

#include "CoreMinimal.h"

enum class ETownCup : uint8 { None, Mug, Glass };
enum class ETownBrew : uint8 { None, Coffee, Tea, Apple, Milk };
enum class ETownTopping : uint8 { None, Milk, Honey, Petal };

// What went into one cup.
struct FTownMix
{
    ETownCup Cup=ETownCup::None;
    ETownBrew Base=ETownBrew::None;
    ETownTopping Topping=ETownTopping::None;

    bool IsReady() const { return Cup!=ETownCup::None && Base!=ETownBrew::None; }
    bool operator==(const FTownMix&) const = default;
};

struct FTownDrink
{
    FName Id;
    FText Name;
    FTownMix Mix;
    int32 Price;
};

namespace TownCafe
{
    SUBPROJECT_API TConstArrayView<FTownDrink> Menu();
    SUBPROJECT_API const FTownDrink* Find(FName Id);
    // Null for a mixture that is not on the menu. Customers still drink it.
    SUBPROJECT_API const FTownDrink* Match(const FTownMix& Mix);
    // Mesh and icon of whatever is in the cup.
    SUBPROJECT_API FName Art(const FTownMix& Mix);

    // How far the cup should be filled, from 0 to 1.
    constexpr float FillFrom=.70f, FillTo=.88f;
    constexpr bool IsNeat(float Fill) { return Fill>=FillFrom && Fill<=FillTo; }
    constexpr int32 Tip=15;
    // A surprise drink still earns half the price. A neat pour earns a tip on top.
    SUBPROJECT_API int32 Pay(const FTownDrink& Ordered,const FTownMix& Made,float Fill);
}
