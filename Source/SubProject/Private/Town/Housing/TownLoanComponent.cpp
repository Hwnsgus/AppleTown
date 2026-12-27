#include "Town/Housing/TownLoanComponent.h"

bool UTownLoanComponent::Reduce(int32 Amount)
{
    if (Amount<=0 || Amount>Left) return false;
    Left-=Amount;
    OnChanged.Broadcast();
    return true;
}

bool UTownLoanComponent::Restore(int32 Amount)
{
    if (!IsValidSnapshot(Amount)) return false;
    Left=Amount;
    return true;
}
