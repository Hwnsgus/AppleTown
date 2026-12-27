#pragma once

#include "Core/Crafting/TownRecipes.h"
#include "Subsystems/LocalPlayerSubsystem.h"
#include "TownCraftTable.generated.h"

class ATownCharacterBase;

// What this player has laid out on the 3 x 3 board. The bag keeps every item until the work is done.
UCLASS()
class SUBPROJECT_API UTownCraftTable : public ULocalPlayerSubsystem
{
    GENERATED_BODY()
public:
    ATownCharacterBase* Worker() const;
    bool IsOpen() const;
    static constexpr int32 RecipesPerPage=15;
    int32 RecipePage() const { return Page; }
    int32 PageCount() const { return FMath::DivideAndRoundUp(TownRecipes::All().Num(),RecipesPerPage); }

    TConstArrayView<FName> Board() const { return MakeArrayView(Cells); }
    FName Held() const { return Hand; }
    // In the bag and not yet on the board. Negative when the board shows more than the bag holds.
    int32 Left(FName Item) const;
    void Click(FName Button);

    void Hold(FName Item);
    void Touch(int32 Cell);
    void Clear();
    // Lays out a known recipe.
    bool Show(FName Result);
    bool Craft();

private:
    int32 Page=0;
    TStaticArray<FName,FTownRecipe::Cells> Cells{InPlace};
    FName Hand;
};
