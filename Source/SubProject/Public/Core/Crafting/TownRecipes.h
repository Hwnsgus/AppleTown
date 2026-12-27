#pragma once

#include "Core/Inventory/TownItems.h"

// A shape on a 3 x 3 board. Where the shape sits and which way it is mirrored do not matter.
struct SUBPROJECT_API FTownRecipe
{
    static constexpr int32 Side = 3;
    static constexpr int32 Cells = Side*Side;

    FName Result;
    int32 Yield = 1;
    TStaticArray<FName,Cells> Shape;
    // Known from the start. Everything else is found by trying it out, or bought as a recipe card.
    bool bBasic = false;

    TArray<FTownStack> Cost() const;
    FTownStack Output() const { return {Result,Yield}; }
};

namespace TownRecipes
{
    SUBPROJECT_API TConstArrayView<FTownRecipe> All();
    SUBPROJECT_API const FTownRecipe* Find(FName Result);
    SUBPROJECT_API const FTownRecipe* Match(TConstArrayView<FName> Board);
}
