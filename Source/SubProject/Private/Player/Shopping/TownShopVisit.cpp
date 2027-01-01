#include "Player/Shopping/TownShopVisit.h"
#include "Business/Startup/TownBusinessSubsystem.h"
#include "Core/Audio/TownFeedback.h"
#include "Core/Character/TownCharacterBase.h"
#include "Core/Inventory/TownInventoryComponent.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Town/Shop/TownShopSubsystem.h"

ATownCharacterBase* UTownShopVisit::Customer() const
{
    const auto* PC=GetLocalPlayer()->GetPlayerController(GetWorld());
    return PC ? PC->GetPawn<ATownCharacterBase>() : nullptr;
}

bool UTownShopVisit::IsOpen() const
{
    auto* User=Customer();
    return User && User->GetWorld()->GetSubsystem<UTownShopSubsystem>()->IsTrading(User);
}

bool UTownShopVisit::IsBrowsing() const
{
    auto* User=Customer();
    return User && User->GetWorld()->GetSubsystem<UTownBusinessSubsystem>()->IsBrowsing(User);
}

void UTownShopVisit::Click(FName Button)
{
    if (IsBrowsing())
    {
        using E=ETownBusinessResult;
        auto* User=Customer();
        auto* Store=User->GetWorld()->GetSubsystem<UTownBusinessSubsystem>();
        const int32 Index=Button.GetNumber()-1;
        if (Button.GetComparisonIndex()!=FName(TEXT("GuestBuy")).GetComparisonIndex() || !Store->Seen().Menu.IsValidIndex(Index)) return;
        const auto Result=Store->Buy(User,Store->Seen().Menu[Index]);
        if (Result==E::Poor) User->Tell(UTownShopSubsystem::Reason(ETownTradeResult::Poor),TEXT("Full"));
        if (Result==E::NoStock) User->Tell(UTownShopSubsystem::Reason(ETownTradeResult::SoldOut),TEXT("Full"));
        return;
    }
    if (!IsOpen()) return;
    auto* User=Customer();
    auto* Shop=User->GetWorld()->GetSubsystem<UTownShopSubsystem>();
    const int32 Index=Button.GetNumber()-1;
    const auto Is=[&](const TCHAR* Name){ return Button.GetComparisonIndex()==FName(Name).GetComparisonIndex(); };
    auto Result=ETownTradeResult::Ok;
    if (Is(TEXT("ShopBuyTab"))) bSelling=false;
    else if (Is(TEXT("ShopSellTab"))) bSelling=true;
    else if (Is(TEXT("ShopSlot"))) Selected=FMath::Clamp(Index,0,UTownInventoryComponent::Capacity-1);
    else if (Is(TEXT("ShopSellOne"))) Result=Shop->Sell(User,Selected,1);
    else if (Is(TEXT("ShopSellAll"))) Result=Shop->Sell(User,Selected,User->Inventory->GetSlot(Selected).Quantity);
    else if (Is(TEXT("ShopOffer")))
    {
        const auto& Offers=Shop->Offers(User);
        if (!Offers.IsValidIndex(Index)) return;
        Result=Shop->Buy(User,Index,Offers[Index].Item);
    }
    const FText Reason=UTownShopSubsystem::Reason(Result);
    if (Reason.IsEmpty()) return;
    User->GetWorld()->GetSubsystem<UTownFeedback>()->Notify(Reason,TEXT("Full"));
}
