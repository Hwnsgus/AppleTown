#include "Business/Startup/TownLedgerComponent.h"

void UTownLedgerComponent::Turn(int32 Day)
{
    if (Book.Day==Day) return;
    Book.Day=Day;
    Book.Sold=Book.Sales=Book.Cost=Book.Wages=0;
    OnChanged.Broadcast();
}

void UTownLedgerComponent::Sell(int32 Price,int32 Cost)
{
    if (Price<0 || Cost<0 || Cost>Price) return;
    const auto Add=[](int32& Sum,int32 Amount){ Sum=FMath::Min(Limit,Sum+FMath::Min(Amount,Limit)); };
    Add(Book.Sold,1);
    Add(Book.Sales,Price);
    Add(Book.Cost,Cost);
    Add(Book.Till,Price-Cost);
    Add(Book.TotalSold,1);
    OnChanged.Broadcast();
}

int32 UTownLedgerComponent::PayWage(int32 Amount)
{
    const int32 Paid=FMath::Clamp(Amount,0,Book.Till);
    if (Paid<=0) return 0;
    Book.Till-=Paid;
    Book.Wages=FMath::Min(Limit,Book.Wages+Paid);
    OnChanged.Broadcast();
    return Paid;
}

int32 UTownLedgerComponent::Collect()
{
    const int32 All=Book.Till;
    if (All<=0) return 0;
    Book.Till=0;
    OnChanged.Broadcast();
    return All;
}

bool UTownLedgerComponent::IsValidSnapshot(const FTownLedger& Saved)
{
    for (const int32 Value : {Saved.Day,Saved.Sold,Saved.Sales,Saved.Cost,Saved.Wages,Saved.Till,Saved.TotalSold})
        if (Value<0 || Value>Limit) return false;
    return Saved.Cost<=Saved.Sales;
}

bool UTownLedgerComponent::Restore(const FTownLedger& Saved)
{
    if (!IsValidSnapshot(Saved)) return false;
    Book=Saved;
    return true;
}
