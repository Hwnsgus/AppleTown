#include "Core/Inventory/TownStorageComponent.h"

UTownStorageComponent::UTownStorageComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
}

bool UTownStorageComponent::Accepts(FName Item)
{
    return TownItems::Find(Item) && Item!=TownItems::Rod;
}

int32 UTownStorageComponent::Count(FName Item) const
{
    const auto* Stack=Kept.FindByPredicate([Item](const FTownStack& S){ return S.Item==Item; });
    return Stack ? Stack->Quantity : 0;
}

int32 UTownStorageComponent::Total() const
{
    int32 Sum=0;
    for (const auto& Stack : Kept) Sum+=Stack.Quantity;
    return Sum;
}

bool UTownStorageComponent::CanAdd(FName Item,int32 Quantity) const
{
    return Accepts(Item) && Quantity>0 && Quantity<=Capacity-Total();
}

bool UTownStorageComponent::TryAdd(FName Item,int32 Quantity)
{
    if (!CanAdd(Item,Quantity)) return false;
    if (auto* Stack=Kept.FindByPredicate([Item](const FTownStack& S){ return S.Item==Item; })) Stack->Quantity+=Quantity;
    else
    {
        Kept.Add(FTownStack{Item,Quantity});
        Sort();
    }
    OnChanged.Broadcast();
    return true;
}

bool UTownStorageComponent::TryRemove(FName Item,int32 Quantity)
{
    const int32 Index=Kept.IndexOfByPredicate([Item](const FTownStack& S){ return S.Item==Item; });
    if (Index==INDEX_NONE || Quantity<=0 || Kept[Index].Quantity<Quantity) return false;
    Kept[Index].Quantity-=Quantity;
    if (!Kept[Index].Quantity) Kept.RemoveAt(Index);
    OnChanged.Broadcast();
    return true;
}

void UTownStorageComponent::Sort()
{
    const auto Specs=TownItems::Catalog();
    Kept.Sort([&](const FTownStack& A,const FTownStack& B){ return TownItems::Find(A.Item)-Specs.GetData()<TownItems::Find(B.Item)-Specs.GetData(); });
}

bool UTownStorageComponent::IsValidSnapshot(TConstArrayView<FTownStack> Saved)
{
    TSet<FName> Seen;
    int64 Sum=0;
    for (const auto& Stack : Saved)
    {
        if (!Accepts(Stack.Item) || Stack.Quantity<=0 || Seen.Contains(Stack.Item)) return false;
        Seen.Add(Stack.Item);
        Sum+=Stack.Quantity;
    }
    return Sum<=Capacity;
}

bool UTownStorageComponent::Restore(TConstArrayView<FTownStack> Saved)
{
    if (!IsValidSnapshot(Saved)) return false;
    Kept=TArray<FTownStack>(Saved);
    Sort();
    OnChanged.Broadcast();
    return true;
}