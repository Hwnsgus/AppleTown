#include "Player/Catalog/TownFurnitureBookComponent.h"

UTownFurnitureBookComponent::UTownFurnitureBookComponent()
{
    PrimaryComponentTick.bCanEverTick=false;
}

int32 UTownFurnitureBookComponent::Count(ETownFurnitureGroup Group) const
{
    if (Group==ETownFurnitureGroup::All) return Seen.Num();
    int32 N=0;
    for (FName Id : TownItems::Furniture(Group)) N+=Knows(Id);
    return N;
}

bool UTownFurnitureBookComponent::Discover(FName Item)
{
    const auto* Spec=TownItems::Find(Item);
    if (!Spec || !Spec->IsFurniture() || Knows(Item)) return false;
    Seen.Add(Item);
    Latest=Item;
    OnChanged.Broadcast();
    return true;
}

TArray<FName> UTownFurnitureBookComponent::Snapshot() const
{
    TArray<FName> Items;
    Items.Reserve(Seen.Num());
    for (FName Id : TownItems::Furniture()) if (Knows(Id)) Items.Add(Id);
    return Items;
}

bool UTownFurnitureBookComponent::IsValidSnapshot(TConstArrayView<FName> Items)
{
    if (Items.Num()>TownItems::Furniture().Num()) return false;
    TSet<FName> Unique;
    for (FName Id : Items)
    {
        const auto* Spec=TownItems::Find(Id);
        if (!Spec || !Spec->IsFurniture() || Unique.Contains(Id)) return false;
        Unique.Add(Id);
    }
    return true;
}

bool UTownFurnitureBookComponent::Restore(TConstArrayView<FName> Items)
{
    if (!IsValidSnapshot(Items)) return false;
    Seen.Reset();
    Latest=NAME_None;
    for (FName Id : Items) Seen.Add(Id);
    OnChanged.Broadcast();
    return true;
}
