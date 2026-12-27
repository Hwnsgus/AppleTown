#include "Business/Cafe/TownCafeStockComponent.h"

void UTownCafeStockComponent::Refill(int32 Quarter)
{
    if (Record.Quarter==Quarter) return;
    Record.Quarter=Quarter;
    Record.Used=0;
    OnChanged.Broadcast();
}

bool UTownCafeStockComponent::Reserve(int32 Order)
{
    if (Held.Contains(Order) || Left()<=0) return false;
    Held.Add(Order);
    return true;
}

bool UTownCafeStockComponent::Commit(int32 Order)
{
    if (!Held.Remove(Order)) return false;
    ++Record.Used;
    OnChanged.Broadcast();
    return true;
}

bool UTownCafeStockComponent::Restore(const FTownCafeRecord& Saved)
{
    if (!IsValidSnapshot(Saved)) return false;
    Record=Saved;
    Held.Reset();
    return true;
}
