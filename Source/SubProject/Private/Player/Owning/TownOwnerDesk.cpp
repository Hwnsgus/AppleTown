#include "Player/Owning/TownOwnerDesk.h"
#include "Business/Employment/TownHiringSubsystem.h"
#include "Business/Startup/TownBusinessComponent.h"
#include "Business/Startup/TownBusinessSubsystem.h"
#include "Business/Startup/TownTrades.h"
#include "Core/Audio/TownFeedback.h"
#include "Core/Character/TownCharacterBase.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "NPC/Character/TownNPCCharacter.h"
#include "NPC/Personality/TownResidentData.h"
#include "NPC/TownNeighborSubsystem.h"

#define LOCTEXT_NAMESPACE "TownDesk"

namespace
{
FText Reason(ETownBusinessResult Result)
{
    using E=ETownBusinessResult;
    switch (Result)
    {
    case E::Open: return LOCTEXT("Open","장사를 마감한 뒤에 바꿀 수 있어요.");
    case E::Busy: return LOCTEXT("Busy","지금 손이 바빠요. 잠깐만요!");
    case E::NoStock: return LOCTEXT("NoStock","오늘 준비한 물건이 다 팔렸어요.");
    case E::PurseFull: return LOCTEXT("Purse","지갑이 가득 차서 매상을 금고에 뒀어요.");
    case E::NotFounded: return LOCTEXT("NotFounded","마을 매니저에게 먼저 창업을 신청해 주세요.");
    case E::NotHere: return LOCTEXT("NotHere","가게 안에서 할 수 있어요.");
    default: return {};
    }
}

FText Reason(ETownHiringResult Result)
{
    using E=ETownHiringResult;
    switch (Result)
    {
    case E::Trading: return LOCTEXT("Trading","장사를 마감한 뒤에 이야기해요.");
    case E::Full: return LOCTEXT("Full","직원 자리가 다 찼어요.");
    case E::Away: return LOCTEXT("Away","지금은 다른 일을 하고 있어요.");
    case E::Poor: return LOCTEXT("Poor","계약금이 모자라요.");
    default: return {};
    }
}
}

ATownCharacterBase* UTownOwnerDesk::Owner() const
{
    const auto* PC=GetLocalPlayer()->GetPlayerController(GetWorld());
    return PC ? PC->GetPawn<ATownCharacterBase>() : nullptr;
}

ETownDeskPage UTownOwnerDesk::Page() const
{
    const auto* User=Owner();
    return User && User->GetWorld()->GetSubsystem<UTownBusinessSubsystem>()->IsAtShop(User) ? Current : ETownDeskPage::Closed;
}

void UTownOwnerDesk::Turn(ETownDeskPage Next)
{
    Current=Next;
    bEnding=false;
}

bool UTownOwnerDesk::Close()
{
    const bool bWas=Page()!=ETownDeskPage::Closed;
    Turn(ETownDeskPage::Closed);
    auto* User=Owner();
    auto* Hiring=User ? User->GetWorld()->GetSubsystem<UTownHiringSubsystem>() : nullptr;
    if (!Hiring || Hiring->Stage(User)==ETownTalk::None) return bWas;
    Hiring->Leave(User);
    return true;
}

void UTownOwnerDesk::Click(FName Button)
{
    auto* User=Owner();
    if (!User) return;
    auto* World=User->GetWorld();
    auto* Shop=World->GetSubsystem<UTownBusinessSubsystem>();
    auto* Hiring=World->GetSubsystem<UTownHiringSubsystem>();
    auto* Feedback=World->GetSubsystem<UTownFeedback>();
    auto* Business=User->FindComponentByClass<UTownBusinessComponent>();
    if (!Business || !Shop->IsAtShop(User)) return;
    const int32 Index=Button.GetNumber()-1;
    const auto Is=[&](const TCHAR* Name){ return Button.GetComparisonIndex()==FName(Name).GetComparisonIndex(); };
    const auto Tell=[&](const FText& Words){ if (!Words.IsEmpty()) Feedback->Notify(Words,TEXT("Full")); };
    const auto Tap=[&]{ Feedback->Play(TEXT("Sort"),1.12f,.6f); };
    // A conversation has the table to itself.
    const bool bTalking=Hiring->Stage(User)!=ETownTalk::None;
    if (Is(TEXT("BizAccept"))) { Tell(Reason(Hiring->Accept(User))); return; }
    if (Is(TEXT("BizLater"))) { Hiring->Postpone(User); return; }
    if (Is(TEXT("BizEnd")))
    {
        if (!bEnding) bEnding=true;
        else
        {
            bEnding=false;
            Hiring->EndContract(User);
        }
        return;
    }
    if (Is(TEXT("BizBye")))
    {
        Hiring->Leave(User);
        Turn(ETownDeskPage::Staff);
        return;
    }
    if (bTalking) return;

    if (Is(TEXT("BizShop")) && Business->IsFounded()) { Turn(ETownDeskPage::Shop); Tap(); }
    else if (Is(TEXT("BizStaff")) && Business->IsFounded()) { Turn(ETownDeskPage::Staff); Tap(); }
    else if (Is(TEXT("BizMenu")))
    {
        const auto* Kind=TownTrades::Find(Business->Get().Trade);
        if (!Kind || !Kind->Goods.IsValidIndex(Index)) return;
        if (Business->Toggle(Kind->Goods[Index].Id)) Tap();
        else Tell(LOCTEXT("LastGood","하나는 팔아야 가게를 열 수 있어요."));
    }
    else if (Is(TEXT("BizOpen")))
    {
        const auto Result=Shop->Open(User);
        if (Result!=ETownBusinessResult::Ok) { Tell(Reason(Result)); return; }
        Turn(ETownDeskPage::Closed);
        Feedback->Notify(LOCTEXT("Opened","장사 시작! 어서 오세요!"),TEXT("Equip"));
    }
    else if (Is(TEXT("BizClose")))
    {
        const auto Result=Shop->Close(User);
        Tell(Reason(Result));
        // The settlement is on this page.
        if (Result==ETownBusinessResult::Ok || Result==ETownBusinessResult::PurseFull) Turn(ETownDeskPage::Shop);
        if (Result==ETownBusinessResult::Ok) Feedback->Play(TEXT("Coin"));
    }
    else if (Is(TEXT("BizCollect")))
    {
        const auto Result=Shop->Collect(User);
        Tell(Reason(Result));
        if (Result==ETownBusinessResult::Ok) Feedback->Play(TEXT("Coin"));
    }
    else if (Is(TEXT("BizSale"))) Tell(Reason(Shop->Serve(User,Index)));
    else if (Is(TEXT("BizMeet")))
    {
        const auto Residents=World->GetSubsystem<UTownNeighborSubsystem>()->Residents();
        if (!Residents.IsValidIndex(Index)) return;
        const auto Result=Hiring->Meet(User,Residents[Index]->Resident->Id);
        if (Result==ETownHiringResult::Ok) Turn(ETownDeskPage::Closed);
        else Tell(Reason(Result));
    }
}
#undef LOCTEXT_NAMESPACE
