#include "Core/Inventory/TownInventoryComponent.h"

UTownInventoryComponent::UTownInventoryComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
    Slots.SetNum(Capacity);
}

FTownStack UTownInventoryComponent::GetSlot(int32 Index) const
{
    return Slots.IsValidIndex(Index) ? Slots[Index] : FTownStack{};
}

int32 UTownInventoryComponent::Count(FName Item) const
{
    int32 Total = 0;
    for (const auto& Slot : Slots)
        if (Slot.Item == Item) Total += Slot.Quantity;
    return Total;
}

int32 UTownInventoryComponent::FindSlot(FName Item) const
{
    return Slots.IndexOfByPredicate([Item](const FTownStack& Slot){return Slot.Item==Item;});
}

int32 UTownInventoryComponent::OccupiedSlots() const
{
    int32 Used = 0;
    for (const auto& Slot : Slots)
        if (!Slot.IsEmpty()) ++Used;
    return Used;
}

bool UTownInventoryComponent::CanAdd(FName Item, int32 Quantity) const
{
    const auto* Spec = TownItems::Find(Item);
    if (!Spec || Quantity <= 0) return false;
    int32 Space = 0;
    for (const auto& Slot : Slots)
        if (Slot.Item == Item || Slot.IsEmpty()) Space += Spec->StackLimit - Slot.Quantity;
    return Quantity <= Space;
}

bool UTownInventoryComponent::Insert(TArray<FTownStack>& Into, FName Item, int32 Quantity)
{
    const auto* Spec = TownItems::Find(Item);
    if (!Spec || Quantity <= 0) return false;
    // Top up existing stacks before opening an empty slot.
    for (const FName Target : {Item, FName()})
    {
        for (auto& Slot : Into)
        {
            if (Slot.Item != Target) continue;
            const int32 Amount = FMath::Min(Quantity, Spec->StackLimit - Slot.Quantity);
            if (Amount <= 0) continue;
            Slot.Item = Item;
            Slot.Quantity += Amount;
            Quantity -= Amount;
            if (!Quantity) return true;
        }
    }
    return false;
}

bool UTownInventoryComponent::Withdraw(TArray<FTownStack>& From, FName Item, int32 Quantity)
{
    if (Item.IsNone() || Quantity <= 0) return false;
    for (int32 Index = From.Num()-1; Index >= 0 && Quantity > 0; --Index)
    {
        auto& Slot = From[Index];
        if (Slot.Item != Item) continue;
        const int32 Amount = FMath::Min(Quantity, Slot.Quantity);
        Slot.Quantity -= Amount;
        Quantity -= Amount;
        if (!Slot.Quantity) Slot = {};
    }
    return Quantity == 0;
}

bool UTownInventoryComponent::TryAdd(FName Item, int32 Quantity)
{
    if (!CanAdd(Item, Quantity)) return false;
    verify(Insert(Slots, Item, Quantity));
    OnReceived.Broadcast(Item);
    OnChanged.Broadcast();
    return true;
}

bool UTownInventoryComponent::CanExchange(TConstArrayView<FTownStack> Costs, const FTownStack& Gain) const
{
    auto Next = Slots;
    for (const auto& Cost : Costs)
        if (!Withdraw(Next, Cost.Item, Cost.Quantity)) return false;
    return Insert(Next, Gain.Item, Gain.Quantity);
}

bool UTownInventoryComponent::TryExchange(TConstArrayView<FTownStack> Costs, const FTownStack& Gain)
{
    auto Next = Slots;
    for (const auto& Cost : Costs)
        if (!Withdraw(Next, Cost.Item, Cost.Quantity)) return false;
    if (!Insert(Next, Gain.Item, Gain.Quantity)) return false;
    const FName Received=Gain.Item;
    Slots = MoveTemp(Next);
    OnReceived.Broadcast(Received);
    OnChanged.Broadcast();
    return true;
}

bool UTownInventoryComponent::RemoveAt(int32 Index, int32 Quantity)
{
    if (!Slots.IsValidIndex(Index) || Quantity <= 0 || Slots[Index].Quantity < Quantity) return false;
    auto& Slot = Slots[Index];
    Slot.Quantity -= Quantity;
    if (!Slot.Quantity) Slot = {};
    OnChanged.Broadcast();
    return true;
}

bool UTownInventoryComponent::MoveStack(int32 From, int32 To)
{
    if (!Slots.IsValidIndex(From) || !Slots.IsValidIndex(To) || From == To || Slots[From].IsEmpty()) return false;
    auto& A = Slots[From];
    auto& B = Slots[To];
    if (A.Item == B.Item)
    {
        const int32 Amount = FMath::Min(A.Quantity, TownItems::Find(B.Item)->StackLimit - B.Quantity);
        if (!Amount) return false;
        B.Quantity += Amount;
        A.Quantity -= Amount;
        if (!A.Quantity) A = {};
    }
    else Swap(A, B);
    OnChanged.Broadcast();
    return true;
}

void UTownInventoryComponent::Organize()
{
    TArray<FTownStack> Sorted;
    for (const auto& Spec : TownItems::Catalog())
    {
        for (int32 Left = Count(Spec.Id); Left > 0; Left -= Spec.StackLimit)
            Sorted.Add(FTownStack{Spec.Id, FMath::Min(Left, Spec.StackLimit)});
    }
    Sorted.SetNum(Capacity);
    if (Sorted == Slots) return;
    Slots = MoveTemp(Sorted);
    OnChanged.Broadcast();
}

bool UTownInventoryComponent::IsValidSnapshot(const TArray<FTownStack>& Saved)
{
    if (Saved.Num() != Capacity) return false;
    for (const auto& Slot : Saved)
    {
        if (Slot.IsEmpty() && Slot.Quantity == 0) continue;
        const auto* Spec = TownItems::Find(Slot.Item);
        if (!Spec || Slot.Quantity <= 0 || Slot.Quantity > Spec->StackLimit) return false;
    }
    return true;
}

bool UTownInventoryComponent::Restore(const TArray<FTownStack>& Saved)
{
    if (!IsValidSnapshot(Saved)) return false;
    Slots = Saved;
    OnChanged.Broadcast();
    return true;
}
