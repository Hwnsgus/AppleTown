#include "Core/Crafting/TownRecipeBookComponent.h"
#include "Core/Crafting/TownRecipes.h"

bool UTownRecipeBookComponent::Knows(FName Result) const
{
    const auto* Recipe=TownRecipes::Find(Result);
    return Recipe && (Recipe->bBasic || Found.Contains(Result));
}

bool UTownRecipeBookComponent::Learn(FName Result)
{
    if (!TownRecipes::Find(Result) || Knows(Result)) return false;
    Found.Add(Result);
    OnChanged.Broadcast();
    return true;
}

int32 UTownRecipeBookComponent::KnownCount() const
{
    int32 Total=0;
    for (const auto& Recipe : TownRecipes::All()) Total+=Knows(Recipe.Result);
    return Total;
}

bool UTownRecipeBookComponent::IsValidSnapshot(const TArray<FName>& Saved)
{
    TSet<FName> Seen;
    for (const FName Result : Saved)
    {
        if (!TownRecipes::Find(Result) || Seen.Contains(Result)) return false;
        Seen.Add(Result);
    }
    return true;
}

bool UTownRecipeBookComponent::Restore(const TArray<FName>& Saved)
{
    if (!IsValidSnapshot(Saved)) return false;
    Found=Saved;
    return true;
}
