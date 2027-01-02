#include "Player/Visiting/TownServiceVisit.h"
#include "Business/Startup/TownBusinessComponent.h"
#include "Business/Startup/TownBusinessSubsystem.h"
#include "Business/Startup/TownTrades.h"
#include "Core/Audio/TownFeedback.h"
#include "Core/Character/TownCharacterBase.h"
#include "Core/Interaction/TownInteractionPoint.h"
#include "Core/Interaction/TownInteractionSubsystem.h"
#include "Core/Inventory/TownItems.h"
#include "Core/Wallet/TownWalletComponent.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "NPC/Dialogue/TownDialogue.h"
#include "NPC/Service/TownServiceManager.h"
#include "NPC/Service/TownServiceNPC.h"
#include "Player/Decoration/TownDecorator.h"
#include "Player/Input/TownController.h"
#include "Player/Shopping/TownBoutiqueDesk.h"
#include "Player/UI/TownNameField.h"
#include "Town/Housing/TownLoanComponent.h"
#include "Town/Housing/TownLoanSubsystem.h"
#include "Town/Museum/TownMuseumSubsystem.h"

#define LOCTEXT_NAMESPACE "TownService"

ATownCharacterBase* UTownServiceVisit::User() const
{
    const auto* PC=GetLocalPlayer()->GetPlayerController(GetWorld());
    return PC ? PC->GetPawn<ATownCharacterBase>() : nullptr;
}

ATownServiceNPC* UTownServiceVisit::Host() const
{
    auto* Guest=User();
    const auto* Point=Guest ? Guest->GetWorld()->GetSubsystem<UTownInteractionSubsystem>()->ActivePoint(Guest) : nullptr;
    auto* NPC=Point ? Cast<ATownServiceNPC>(Point->GetOwner()) : nullptr;
    return NPC && !NPC->Services.IsEmpty() ? NPC : nullptr;
}

ETownServicePage UTownServiceVisit::Page()
{
    const auto* NPC=Host();
    if (!NPC) return ETownServicePage::Closed;
    auto* Guest=User();
    const FGuid Id=Guest->GetWorld()->GetSubsystem<UTownInteractionSubsystem>()->ActiveId(Guest);
    if (Talk!=Id)
    {
        Talk=Id;
        Current=ETownServicePage::Menu;
        Speech=NPC->TalkPoint->Dialogue;
        PickedSum=0;
        GetLocalPlayer()->GetSubsystem<UTownNameField>()->Finish();
    }
    return Current;
}

void UTownServiceVisit::Turn(ETownServicePage Next,FName Topic)
{
    auto* Field=GetLocalPlayer()->GetSubsystem<UTownNameField>();
    if (Next==ETownServicePage::Name) Field->Begin(PickedName,NSLOCTEXT("TownDesk","NameHint","가게 이름을 써 주세요"),
        FSimpleDelegate::CreateUObject(this,&ThisClass::Submit),FSimpleDelegate::CreateUObject(this,&ThisClass::Leave));
    else Field->Finish();
    Current=Next;
    if (auto* NPC=Host()) Speech=FText::Format(NPC->Manager->Say(User(),Topic),FText::FromString(PickedName));
    if (auto* Guest=User()) Guest->GetWorld()->GetSubsystem<UTownFeedback>()->Play(TEXT("Sort"),1.12f,.6f);
}

void UTownServiceVisit::Leave()
{
    if (auto* PC=Cast<ATownController>(GetLocalPlayer()->GetPlayerController(GetWorld()))) PC->LeaveVisit();
}

void UTownServiceVisit::Submit()
{
    if (Page()!=ETownServicePage::Name) return;
    auto* Field=GetLocalPlayer()->GetSubsystem<UTownNameField>();
    const FString Typed=Field->Text().TrimStartAndEnd();
    const bool bLong=Typed.Len()>UTownBusinessComponent::NameLimit;
    const FString Clean=UTownBusinessComponent::CleanName(Typed);
    if (bLong || Clean.IsEmpty())
    {
        // What was typed stays, so it can be shortened.
        User()->GetWorld()->GetSubsystem<UTownFeedback>()->Notify(bLong ? LOCTEXT("Long","이름은 12자까지 쓸 수 있어요.") :
            LOCTEXT("Blank","가게 이름을 먼저 써 주세요."),TEXT("Full"));
        Field->Focus();
        return;
    }
    PickedName=Clean;
    Turn(ETownServicePage::Confirm,TownTopics::ShopConfirm);
}

void UTownServiceVisit::Click(FName Button)
{
    using P=ETownServicePage;
    const auto At=Page();
    if (At==P::Closed) return;
    auto* Guest=User();
    auto* World=Guest->GetWorld();
    auto* Manager=Host()->Manager.Get();
    auto* Feedback=World->GetSubsystem<UTownFeedback>();
    const int32 Index=Button.GetNumber()-1;
    const auto Is=[&](const TCHAR* Name){ return Button.GetComparisonIndex()==FName(Name).GetComparisonIndex(); };
    const auto Tell=[&](const FText& Reason){ Feedback->Notify(Reason,TEXT("Full")); };
    const auto* Business=Guest->FindComponentByClass<UTownBusinessComponent>();

    if (Is(TEXT("SvcMenu"))) Turn(P::Menu,TownTopics::Daily);
    else if (Is(TEXT("SvcJob")) && At==P::Menu)
    {
        const auto Job=ETownService(Index);
        if (!Manager->Offers(Job)) return;
        switch (Job)
        {
        case ETownService::Startup:
            if (World->GetSubsystem<UTownBusinessSubsystem>()->IsTrading()) { Tell(LOCTEXT("Open","장사를 마감한 뒤에 바꿀 수 있어요.")); return; }
            PickedTrade=Business->Get().Trade;
            PickedName=Business->Get().Name;
            Turn(P::Trade,TownTopics::ShopTrade);
            break;
        case ETownService::HomeLoan:
            PickedSum=0;
            Turn(P::Loan,Guest->FindComponentByClass<UTownLoanComponent>()->Owed() ? TownTopics::Loan : TownTopics::LoanDone);
            break;
        case ETownService::Museum:
            PickedSection=UTownMuseumSubsystem::Sections()[0];
            for (const FName Section : UTownMuseumSubsystem::Sections())
            {
                // Opens where there is something to give.
                const auto* Museum=World->GetSubsystem<UTownMuseumSubsystem>();
                const auto Items=UTownMuseumSubsystem::Wanted(Section);
                if (!Items.ContainsByPredicate([&](FName Item){ return Museum->Check(Guest,Item)==ETownDonation::Ok; })) continue;
                PickedSection=Section;
                break;
            }
            Turn(P::Museum,World->GetSubsystem<UTownMuseumSubsystem>()->Count()<UTownMuseumSubsystem::Wanted().Num() ?
                TownTopics::Museum : TownTopics::MuseumFull);
            break;
        case ETownService::BuyClothes:
        case ETownService::SellClothes:
            // A page of its own lies over this talk.
            if (auto* PC=Cast<ATownController>(Guest->GetController())) PC->BoutiqueDesk()->Open(PC,Job==ETownService::SellClothes);
            break;
        case ETownService::Decorate:
            if (Manager->Decorate(Guest))
            {
                if (auto* PC=Cast<ATownController>(Guest->GetController())) PC->Decorator()->Begin(PC);
            }
            else Tell(LOCTEXT("NoBuild","지금은 꾸밀 수 없어요."));
            break;
        }
    }
    else if (Is(TEXT("SvcTrade")) && At==P::Trade && TownTrades::All().IsValidIndex(Index))
    {
        PickedTrade=TownTrades::All()[Index].Id;
        Turn(P::Name,TownTopics::ShopName);
    }
    else if (Is(TEXT("SvcRetrade")) && (At==P::Name || At==P::Confirm))
    {
        if (At==P::Name) PickedName=GetLocalPlayer()->GetSubsystem<UTownNameField>()->Text();
        Turn(P::Trade,TownTopics::ShopTrade);
    }
    else if (Is(TEXT("SvcIdea")) && At==P::Name)
    {
        const auto* Kind=TownTrades::Find(PickedTrade);
        if (Kind && Kind->Names.IsValidIndex(Index)) GetLocalPlayer()->GetSubsystem<UTownNameField>()->Fill(Kind->Names[Index]);
    }
    else if (Is(TEXT("SvcFocus")) && At==P::Name) GetLocalPlayer()->GetSubsystem<UTownNameField>()->Focus();
    else if (Is(TEXT("SvcNamed"))) Submit();
    else if (Is(TEXT("SvcRename")) && At==P::Confirm) Turn(P::Name,TownTopics::ShopName);
    else if (Is(TEXT("SvcFound")) && At==P::Confirm)
    {
        using E=ETownBusinessResult;
        const bool bNew=!Business->IsFounded();
        switch (Manager->Found(Guest,PickedTrade,PickedName))
        {
        case E::Ok: break;
        case E::BagFull: Tell(LOCTEXT("BagFull","계산대 자리의 가구를 넣을 가방 칸이 모자라요.")); return;
        case E::Open: Tell(LOCTEXT("Open","장사를 마감한 뒤에 바꿀 수 있어요.")); return;
        case E::BadPlan: Tell(LOCTEXT("BadPlan","가게 종류와 이름을 골라 주세요.")); return;
        default: Tell(LOCTEXT("Busy","지금은 할 수 없어요. 잠시 뒤에 다시 말해 주세요.")); return;
        }
        Turn(P::Done,bNew ? TownTopics::ShopFounded : TownTopics::ShopChanged);
        Feedback->Notify(FText::Format(bNew ? LOCTEXT("Founded","{0}, 새 가게가 생겼어요!") : LOCTEXT("Changed","{0}|hpp(으로,로) 새단장했어요!"),
            FText::FromString(Business->Get().Name)),TEXT("Catch"));
    }
    else if (Is(TEXT("SvcSum")) && At==P::Loan)
    {
        const int32 Owed=Guest->FindComponentByClass<UTownLoanComponent>()->Owed();
        // The last button offers everything in the purse.
        PickedSum=FMath::Min(Owed,Index>=0 && Index<UE_ARRAY_COUNT(Sums) ? Sums[Index] : Guest->FindComponentByClass<UTownWalletComponent>()->Balance());
        Feedback->Play(TEXT("Sort"),1.12f,.6f);
    }
    else if (Is(TEXT("SvcRepay")) && At==P::Loan)
    {
        using E=ETownRepayResult;
        const auto Result=Manager->Repay(Guest,PickedSum);
        if (Result==E::Poor) Tell(LOCTEXT("Poor","가진 돈으로는 조금 모자라요."));
        else if (Result==E::Nothing) Tell(LOCTEXT("NoSum","갚을 금액을 골라 주세요."));
        if (Result!=E::Ok && Result!=E::Cleared) return;
        PickedSum=0;
        Turn(P::Loan,Result==E::Cleared ? TownTopics::LoanDone : TownTopics::LoanPaid);
        Feedback->Play(TEXT("Coin"));
        if (Result==E::Cleared) Feedback->Notify(LOCTEXT("Cleared","집 대출금을 모두 갚았어요!"),TEXT("Catch"));
    }
    else if (Is(TEXT("SvcPart")) && At==P::Museum && UTownMuseumSubsystem::Sections().IsValidIndex(Index))
    {
        PickedSection=UTownMuseumSubsystem::Sections()[Index];
        Feedback->Play(TEXT("Sort"),1.12f,.6f);
    }
    else if (Is(TEXT("SvcGive")) && At==P::Museum)
    {
        const auto Wanted=UTownMuseumSubsystem::Wanted();
        if (!Wanted.IsValidIndex(Index)) return;
        const auto Result=Manager->Donate(Guest,Wanted[Index]);
        if (Result==ETownDonation::Missing) Tell(LOCTEXT("Missing","아직 가방에 없어요. 마을에서 찾아볼까요?"));
        if (Result!=ETownDonation::Ok) return;
        const bool bFull=World->GetSubsystem<UTownMuseumSubsystem>()->Count()>=Wanted.Num();
        Turn(P::Museum,bFull ? TownTopics::MuseumFull : TownTopics::MuseumThanks);
        Feedback->Notify(FText::Format(LOCTEXT("Given","{0}|hpp(을,를) 전시했어요!"),TownItems::Find(Wanted[Index])->Name),TEXT("Catch"),Wanted[Index]);
    }
}
#undef LOCTEXT_NAMESPACE
