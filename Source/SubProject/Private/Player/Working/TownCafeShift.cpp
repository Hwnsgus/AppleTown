#include "Player/Working/TownCafeShift.h"
#include "Business/Cafe/TownCafeStaffSubsystem.h"
#include "Business/Cafe/TownCafeSubsystem.h"
#include "Core/Audio/TownFeedback.h"
#include "Core/Character/TownCharacterBase.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"

ATownCharacterBase* UTownCafeShift::Worker() const
{
    const auto* PC=GetLocalPlayer()->GetPlayerController(GetWorld());
    return PC ? PC->GetPawn<ATownCharacterBase>() : nullptr;
}

bool UTownCafeShift::IsOpen() const
{
    auto* User=Worker();
    return User && User->GetWorld()->GetSubsystem<UTownCafeSubsystem>()->IsWorking(User);
}

bool UTownCafeShift::IsReading() const
{
    auto* User=Worker();
    return User && User->GetWorld()->GetSubsystem<UTownCafeSubsystem>()->IsVisiting(User);
}

bool UTownCafeShift::IsOrdering() const
{
    auto* User=Worker();
    return User && User->GetWorld()->GetSubsystem<UTownCafeSubsystem>()->IsOrdering(User);
}

const FTownOrder* UTownCafeShift::Ticket() const
{
    const auto* User=Worker();
    if (!User) return nullptr;
    const auto Orders=User->GetWorld()->GetSubsystem<UTownCafeSubsystem>()->Orders();
    const FTownOrder* First=nullptr;
    for (const auto& Order : Orders)
    {
        if (Order.Stage==ETownOrderStage::Coming) continue;
        if (Order.Stage==ETownOrderStage::Pouring || Order.Id==Chosen) return &Order;
        if (!First) First=&Order;
    }
    return First;
}

void UTownCafeShift::Primary()
{
    if (!IsOpen()) return;
    auto* User=Worker();
    auto* Cafe=User->GetWorld()->GetSubsystem<UTownCafeSubsystem>();
    const auto* Order=Ticket();
    if (!Order) return;
    auto Result=ETownCafeResult::Ok;
    if (Order->Stage==ETownOrderStage::Pouring) Cafe->StopPouring(User);
    else if (Order->Stage==ETownOrderStage::Waiting) Result=Cafe->Brew(User,Order->Id,Cup);
    else
    {
        Result=Cafe->Serve(User,Order->Id);
        Cup=FTownMix{};
        Chosen=0;
    }
    FText Reason;
    switch (Result)
    {
    case ETownCafeResult::Unfinished: Reason=NSLOCTEXT("TownShift","Unfinished","잔과 음료를 먼저 골라 주세요."); break;
    case ETownCafeResult::NoStock: Reason=NSLOCTEXT("TownShift","NoStock","재료가 다 떨어졌어요."); break;
    case ETownCafeResult::PurseFull: Reason=NSLOCTEXT("TownShift","Purse","지갑이 가득 차서 품삯을 맡아 뒀어요."); break;
    default: return;
    }
    User->GetWorld()->GetSubsystem<UTownFeedback>()->Notify(Reason,TEXT("Full"));
}

void UTownCafeShift::Click(FName Button)
{
    if (Button==TEXT("CafeBegin"))
    {
        auto* User=Worker();
        if (User && User->GetWorld()->GetSubsystem<UTownCafeSubsystem>()->Begin(User))
        {
            Cup=FTownMix{};
            Chosen=0;
            User->GetWorld()->GetSubsystem<UTownFeedback>()->Play(TEXT("Equip"));
        }
        return;
    }
    const int32 Index=Button.GetNumber()-1;
    const auto Is=[&](const TCHAR* Name){ return Button.GetComparisonIndex()==FName(Name).GetComparisonIndex(); };
    if (IsOrdering())
    {
        auto* User=Worker();
        if (Is(TEXT("CafeSwap"))) User->GetWorld()->GetSubsystem<UTownCafeStaffSubsystem>()->HandOver(User);
        if (!Is(TEXT("CafeBuy")) || !TownCafe::Menu().IsValidIndex(Index)) return;
        auto* Feedback=User->GetWorld()->GetSubsystem<UTownFeedback>();
        switch (User->GetWorld()->GetSubsystem<UTownCafeSubsystem>()->Buy(User,TownCafe::Menu()[Index].Id))
        {
        case ETownCafeResult::Ok: Feedback->Play(TEXT("Chat")); break;
        case ETownCafeResult::Poor: Feedback->Notify(NSLOCTEXT("TownShift","Poor","가진 돈으로는 조금 모자라요."),TEXT("Full")); break;
        case ETownCafeResult::NoStock: Feedback->Notify(NSLOCTEXT("TownShift","NoStock","재료가 다 떨어졌어요."),TEXT("Full")); break;
        case ETownCafeResult::Busy: Feedback->Notify(NSLOCTEXT("TownShift","NoSeat","앞 손님이 있어요. 조금만 기다려요."),TEXT("Full")); break;
        default: break;
        }
        return;
    }
    if (!IsOpen()) return;
    if (Is(TEXT("CafeMain")))
    {
        Primary();
        return;
    }
    auto* World=Worker()->GetWorld();
    if (Is(TEXT("CafeTicket")))
    {
        const auto* Order=World->GetSubsystem<UTownCafeSubsystem>()->Find(Index);
        if (!Order || Order->Stage==ETownOrderStage::Coming) return;
        Chosen=Index;
    }
    else
    {
        // The cup in hand is already being filled.
        const auto* Order=Ticket();
        if (Order && Order->Stage==ETownOrderStage::Pouring) return;
        if (Is(TEXT("CafeCup")) && Index>=1 && Index<=2) Cup.Cup=ETownCup(Index);
        else if (Is(TEXT("CafeBase")) && Index>=1 && Index<=4) Cup.Base=ETownBrew(Index);
        else if (Is(TEXT("CafeTop")) && Index>=0 && Index<=3) Cup.Topping=ETownTopping(Index);
        else return;
    }
    World->GetSubsystem<UTownFeedback>()->Play(TEXT("Sort"),1.12f,.6f);
}
