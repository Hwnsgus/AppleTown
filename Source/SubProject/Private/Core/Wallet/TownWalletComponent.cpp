#include "Core/Wallet/TownWalletComponent.h"

bool UTownWalletComponent::Pay(int32 Amount)
{
    if (!CanPay(Amount)) return false;
    Coins-=Amount;
    if (Amount>0) OnChanged.Broadcast();
    return true;
}

bool UTownWalletComponent::Earn(int32 Amount)
{
    if (!CanEarn(Amount)) return false;
    Coins+=Amount;
    if (Amount>0) OnChanged.Broadcast();
    return true;
}

bool UTownWalletComponent::Restore(int32 Amount)
{
    if (!IsValidBalance(Amount)) return false;
    Coins=Amount;
    return true;
}

FText UTownWalletComponent::Format(int32 Amount)
{
    return FText::Format(NSLOCTEXT("TownWallet","Coins","{0}닢"),FText::AsNumber(Amount));
}
