#include "Player/Customization/TownWardrobeComponent.h"

const FTownOwnedCloth* UTownWardrobeComponent::Find(const FTownCloth& Cloth) const
{
    return Pieces.FindByPredicate([&](const FTownOwnedCloth& Own){ return Own.Cloth==Cloth; });
}

bool UTownWardrobeComponent::Add(const FTownCloth& Cloth,int32 Paid)
{
    if (Cloth.IsNone() || Find(Cloth)) return false;
    Pieces.Add({Cloth,FMath::Max(0,Paid)});
    OnChanged.Broadcast();
    return true;
}

bool UTownWardrobeComponent::Remove(const FTownCloth& Cloth)
{
    const int32 Index=Pieces.IndexOfByPredicate([&](const FTownOwnedCloth& Own){ return Own.Cloth==Cloth; });
    if (Index==INDEX_NONE) return false;
    Pieces.RemoveAt(Index);
    OnChanged.Broadcast();
    return true;
}

void UTownWardrobeComponent::Restore(const TArray<FTownOwnedCloth>& Saved)
{
    Pieces.Reset();
    for (const auto& Own : Saved)
        if (!Own.Cloth.IsNone() && !Find(Own.Cloth)) Pieces.Add({Own.Cloth,FMath::Max(0,Own.Paid)});
    OnChanged.Broadcast();
}
