#include "Player/Catalog/TownFurnitureBookComponent.h"

UTownFurnitureBookComponent::UTownFurnitureBookComponent()
{
    PrimaryComponentTick.bCanEverTick=false;
}

int32 UTownFurnitureBookComponent::Count(ETownFurnitureGroup Group) const
{
    int32 N=0;
    for (FName Id : TownItems::Furniture(Group)) N+=Knows(Id);
    return N;
}

TArray<FName> UTownFurnitureBookComponent::Finds(FName Section)
{
    TArray<FName> Items;
    const FString Prefix=Section.ToString()+TEXT(".");
    for (const auto& Spec : TownItems::Catalog())
        if (!Spec.IsFurniture() && Spec.Id!=TownItems::Rod && (Section.IsNone() || Spec.Id.ToString().StartsWith(Prefix))) Items.Add(Spec.Id);
    return Items;
}

int32 UTownFurnitureBookComponent::CountFinds(FName Section) const
{
    int32 N=0;
    for (FName Id : Finds(Section)) N+=Knows(Id);
    return N;
}

bool UTownFurnitureBookComponent::Discover(FName Item)
{
    const auto* Spec=TownItems::Find(Item);
    if (!Spec || Item==TownItems::Rod || Knows(Item)) return false;
    Seen.Add(Item);
    if (Spec->IsFurniture()) Latest=Item;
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

TArray<FName> UTownFurnitureBookComponent::FoundSnapshot() const
{
    return Finds().FilterByPredicate([this](FName Id){ return Knows(Id); });
}

bool UTownFurnitureBookComponent::IsValidFinds(TConstArrayView<FName> Items)
{
    const auto All=Finds();
    TSet<FName> Unique;
    for (FName Id : Items)
    {
        if (!All.Contains(Id) || Unique.Contains(Id)) return false;
        Unique.Add(Id);
    }
    return true;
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

bool UTownFurnitureBookComponent::Restore(TConstArrayView<FName> Items,TConstArrayView<FName> Found)
{
    if (!IsValidSnapshot(Items) || !IsValidFinds(Found)) return false;
    Seen.Reset();
    Latest=NAME_None;
    for (FName Id : Items) Seen.Add(Id);
    for (FName Id : Found) Seen.Add(Id);
    OnChanged.Broadcast();
    return true;
}
