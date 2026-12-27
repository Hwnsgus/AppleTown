#include "Business/Employment/TownWorkRecordComponent.h"

int32 UTownWorkRecordComponent::Total() const
{
    int32 Sum=0;
    for (const auto& Entry : History.Cups) Sum+=Entry.Value;
    return Sum;
}

void UTownWorkRecordComponent::Served(FName Resident,bool bNeat)
{
    if (Resident.IsNone()) return;
    int32& Count=History.Cups.FindOrAdd(Resident);
    Count=FMath::Min(Count+1,1000000);
    if (bNeat) History.Neat=FMath::Min(History.Neat+1,1000000);
    OnChanged.Broadcast();
}

bool UTownWorkRecordComponent::IsValidSnapshot(const FTownWorkHistory& Saved)
{
    if (Saved.Neat<0 || Saved.Neat>1000000) return false;
    for (const auto& Entry : Saved.Cups)
        if (Entry.Key.IsNone() || Entry.Value<0 || Entry.Value>1000000) return false;
    return true;
}

bool UTownWorkRecordComponent::Restore(const FTownWorkHistory& Saved)
{
    if (!IsValidSnapshot(Saved)) return false;
    History=Saved;
    return true;
}
