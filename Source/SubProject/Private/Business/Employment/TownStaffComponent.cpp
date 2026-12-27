#include "Business/Employment/TownStaffComponent.h"

const FTownContract* UTownStaffComponent::Find(FName Resident) const
{
    return Staff.FindByPredicate([&](const FTownContract& C){ return C.Resident==Resident; });
}

bool UTownStaffComponent::Sign(FName Resident,int32 Wage,bool bFriend)
{
    if (Resident.IsNone() || Wage<0) return false;
    auto* Contract=Staff.FindByPredicate([&](const FTownContract& C){ return C.Resident==Resident; });
    if (!Contract)
    {
        if (IsFull()) return false;
        Contract=&Staff.AddDefaulted_GetRef();
        Contract->Resident=Resident;
    }
    Contract->Wage=Wage;
    Contract->bFriend=bFriend;
    OnChanged.Broadcast();
    return true;
}

bool UTownStaffComponent::End(FName Resident)
{
    if (!Staff.RemoveAll([&](const FTownContract& C){ return C.Resident==Resident; })) return false;
    OnChanged.Broadcast();
    return true;
}

bool UTownStaffComponent::MarkPaid(FName Resident,int32 Day)
{
    auto* Contract=Staff.FindByPredicate([&](const FTownContract& C){ return C.Resident==Resident; });
    if (!Contract || Contract->PaidDay==Day) return false;
    Contract->PaidDay=Day;
    OnChanged.Broadcast();
    return true;
}

bool UTownStaffComponent::IsValidSnapshot(const TArray<FTownContract>& Saved)
{
    if (Saved.Num()>Limit) return false;
    TSet<FName> Seen;
    for (const auto& Contract : Saved)
    {
        if (Contract.Resident.IsNone() || Contract.Wage<0 || Contract.Wage>1000000 || Contract.PaidDay<0 || Seen.Contains(Contract.Resident)) return false;
        Seen.Add(Contract.Resident);
    }
    return true;
}

bool UTownStaffComponent::Restore(const TArray<FTownContract>& Saved)
{
    if (!IsValidSnapshot(Saved)) return false;
    Staff=Saved;
    return true;
}
