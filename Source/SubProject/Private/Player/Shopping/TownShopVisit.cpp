#include "Player/Shopping/TownShopVisit.h"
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

void UTownShopVisit::Click(FName Button)
{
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
    FText Reason;
    switch (Result)
    {
    case ETownTradeResult::SoldOut: Reason=NSLOCTEXT("TownVisit","SoldOut","오늘은 다 팔렸어요."); break;
    case ETownTradeResult::Poor: Reason=NSLOCTEXT("TownVisit","Poor","가진 돈으로는 조금 모자라요."); break;
    case ETownTradeResult::NoSpace: Reason=NSLOCTEXT("TownVisit","NoSpace","더 담을 자리가 없어요."); break;
    case ETownTradeResult::Known: Reason=NSLOCTEXT("TownVisit","Known","이미 알고 있는 제작법이에요."); break;
    case ETownTradeResult::Unsellable: Reason=NSLOCTEXT("TownVisit","Keep","이건 팔 수 없어요."); break;
    default: return;
    }
    User->GetWorld()->GetSubsystem<UTownFeedback>()->Notify(Reason,TEXT("Full"));
}
