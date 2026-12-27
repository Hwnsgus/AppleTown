// The player's own shop: founding, the shop page, staff, the talk about a contract and the counter while open.
#include "Player/UI/TownHUD.h"
#include "Business/Employment/TownHiringSubsystem.h"
#include "Business/Employment/TownStaffComponent.h"
#include "Business/Startup/TownBusinessComponent.h"
#include "Business/Startup/TownBusinessSubsystem.h"
#include "Business/Startup/TownLedgerComponent.h"
#include "Business/Startup/TownTrades.h"
#include "Core/Character/TownCharacterBase.h"
#include "Core/Wallet/TownWalletComponent.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "NPC/Character/TownNPCCharacter.h"
#include "NPC/Personality/TownResidentData.h"
#include "NPC/TownNeighborSubsystem.h"
#include "Player/Friendship/TownFriendshipComponent.h"
#include "Player/Owning/TownOwnerDesk.h"
#include "Player/UI/TownCanvas.h"

namespace
{
using namespace TownUI;
constexpr float DeskW=920,DeskH=560;
const FLinearColor Mist=FLinearColor::FromSRGBColor(FColor(223,217,196));
const FLinearColor Blush=FLinearColor::FromSRGBColor(FColor(255,214,196));

FString Money(int32 Amount) { return UTownWalletComponent::Format(Amount).ToString(); }
FString Spent(int32 Amount) { return Amount>0 ? TEXT("-")+Money(Amount) : Money(0); }

// 0 to 100, with a notch where a resident starts to help as a friend.
void Closeness(const FBagCanvas& UI,int32 Value,float X,float Y,float W)
{
    UI.Box(X,Y,W,14,7,Mist);
    const float Fill=W*Value/UTownFriendshipComponent::Full;
    if (Fill>=14) UI.Box(X,Y,Fill,14,7,Value>=UTownHiringSubsystem::FriendFrom ? Honey : Teal);
    UI.Box(X+W*UTownHiringSubsystem::FriendFrom/UTownFriendshipComponent::Full-2,Y-4,4,22,2,Ink);
}
}

void ATownHUD::DrawOwner(ATownController* PC,ATownCharacterBase* User)
{
    const auto* Shop=GetWorld()->GetSubsystem<UTownBusinessSubsystem>();
    const auto* Business=User->FindComponentByClass<UTownBusinessComponent>();
    if (!Business || !Shop->IsAtShop(User)) return;
    FBagCanvas UI(*this,Canvas,PC);
    const float W=UI.Width,H=UI.Height;
    if (!Business->IsFounded())
    {
        const float X=W*.5f;
        UI.Box(X-263,118,526,90,34,Ink);
        UI.Box(X-260,112,520,90,32,Cream);
        UI.Text(TEXT("비어 있는 점포예요"),X,140,23,Ink,480);
        UI.Text(TEXT("광장에 있는 마을 매니저에게 말하면 가게를 열 수 있어요"),X,172,18,Teal,480);
        return;
    }
    UI.Button(TEXT("BizShop"),TEXT("가게 관리"),256,28,130,46,Mint);
    if (!Shop->IsTrading())
    {
        UI.Button(TEXT("BizOpen"),TEXT("장사 시작"),W-188,132,158,50,Teal);
        return;
    }
    UI.Button(TEXT("BizClose"),TEXT("장사 마감"),W-188,132,158,50,Cream);
    const auto& Book=User->FindComponentByClass<UTownLedgerComponent>()->Get();
    UI.Pill(FString::Printf(TEXT("오늘 %d개   금고 %s"),Book.Sold,*Money(Book.Till)),W-140,212,220,17);
    UI.Box(30,84,216,36,18,Cream);
    UI.Text(FString::Printf(TEXT("준비한 물건 %d개   직원 %d명"),Shop->StockLeft(),Shop->OnDuty()),138,102,16,Teal,196);

    float Y=130;
    int32 Shown=0;
    for (const auto& Sale : Shop->Sales())
    {
        if (Sale.Stage==ETownSaleStage::Coming) continue;
        const auto* Good=TownTrades::FindGood(Business->Get().Trade,Sale.Good);
        if (!Good) continue;
        ++Shown;
        const bool bWaiting=Sale.Stage==ETownSaleStage::Waiting,bHover=bWaiting && UI.Hover(30,Y,254,92);
        UI.Box(30,Y,254,92,24,bHover ? Honey : bWaiting ? Teal : Pale);
        UI.Box(34,Y+4,246,84,21,Cream);
        UI.Icon(Icons.FindRef(Good->Icon),76,Y+46,72);
        UI.Text(Sale.Name.ToString(),196,Y+19,16,Teal,150);
        UI.Text(Good->Name.ToString(),196,Y+42,20,Ink,150);
        if (bWaiting)
        {
            UI.Box(126,Y+56,140,28,14,bHover ? Honey : Teal);
            UI.Text(TEXT("눌러서 건네기"),196,Y+70,15,bHover ? Ink : Cream);
            UI.Hit(FName(TEXT("BizSale"),Sale.Id+1),30,Y,254,92);
        }
        else UI.Text(Sale.Stage==ETownSaleStage::Leaving ? FString(TEXT("+"))+Money(Good->Price) : FString(TEXT("포장하는 중…")),196,Y+70,16,Teal,150);
        Y+=100;
    }
    if (!Shown)
    {
        UI.Box(W*.5f-230,H-140,460,50,24,Cream);
        UI.Text(Shop->StockLeft()<=0 ? TEXT("다 팔렸어요! 시간대가 바뀌면 다시 준비돼요") : Shop->IsQuiet() ? TEXT("지금은 바깥에 나온 주민이 없어요") :
            TEXT("손님을 기다리는 중이에요"),W*.5f,H-115,20,Ink,430);
    }
    else if (!Shop->Words().IsEmpty())
    {
        const FString Words=Shop->Words().ToString();
        const float Wide=FMath::Clamp(Words.Len()*17.f+60.f,260.f,600.f),X=W*.5f;
        UI.Box(X-Wide*.5f,124,Wide,54,26,Cream);
        UI.Box(X-Wide*.5f+22,106,92,30,15,Teal);
        UI.Text(Shop->Speaker().ToString(),X-Wide*.5f+68,121,17,Cream,80);
        UI.Text(Words,X,155,21,Ink,Wide-34);
    }
}

bool ATownHUD::DrawDesk(ATownController* PC,ATownCharacterBase* User)
{
    const auto* Desk=PC->GetLocalPlayer()->GetSubsystem<UTownOwnerDesk>();
    const auto* Hiring=GetWorld()->GetSubsystem<UTownHiringSubsystem>();
    if (Hiring->Stage(User)!=ETownTalk::None)
    {
        DrawContract(PC,User);
        return true;
    }
    const auto Page=Desk->Page();
    if (Page==ETownDeskPage::Closed) return false;
    const auto* Business=User->FindComponentByClass<UTownBusinessComponent>();
    const auto* Shop=GetWorld()->GetSubsystem<UTownBusinessSubsystem>();
    FBagCanvas UI(*this,Canvas,PC);
    const float X=(UI.Width-DeskW)*.5f,Y=FMath::Max(112.f,(UI.Height-DeskH)*.5f);
    DrawRect(FLinearColor(.018f,.039f,.047f,.42f),0,0,Canvas->SizeX,Canvas->SizeY);
    UI.Box(X-3,Y+7,DeskW+6,DeskH+3,42,Ink);
    UI.Box(X,Y,DeskW,DeskH,40,Cream);
    UI.Button(TEXT("Leave"),TEXT("F   닫기"),X+DeskW-136,Y+26,108,42,Teal);

    const auto& Plan=Business->Get();
    const auto* Kind=TownTrades::Find(Plan.Trade);
    UI.Text(Plan.Name,X+140,Y+47,30,Ink,216);
    UI.Button(TEXT("BizShop"),TEXT("가게"),X+262,Y+26,96,42,Page==ETownDeskPage::Shop ? Mint : Pale);
    UI.Button(TEXT("BizStaff"),TEXT("직원"),X+366,Y+26,96,42,Page==ETownDeskPage::Staff ? Mint : Pale);
    if (const auto* Wallet=User->FindComponentByClass<UTownWalletComponent>()) UI.Coins(Money(Wallet->Balance()),X+606,Y+28,158);

    if (Page==ETownDeskPage::Shop)
    {
        UI.Text(TEXT("오늘의 메뉴   누르면 넣고 뺄 수 있어요"),X+212,Y+104,18,Teal,370);
        for (int32 I=0;I<Kind->Goods.Num();++I)
        {
            const auto& Good=Kind->Goods[I];
            const float L=X+34+(I%3)*186,T=Y+124+(I/3)*196;
            const bool bOn=Business->Sells(Good.Id),bHover=UI.Hover(L,T,176,186);
            UI.Box(L,T,176,186,28,bHover ? Honey : bOn ? Teal : Mist);
            UI.Box(L+4,T+4,168,178,25,bOn ? Cream : Pale);
            UI.Icon(Icons.FindRef(Good.Icon),L+88,T+58,88);
            UI.Text(Good.Name.ToString(),L+88,T+117,20,Ink,156);
            UI.Text(Money(Good.Price),L+88,T+140,17,Teal);
            UI.Box(L+48,T+153,80,24,12,bOn ? Mint : Mist);
            UI.Text(bOn ? TEXT("판매 중") : TEXT("쉬는 중"),L+88,T+165,14,Ink);
            UI.Hit(FName(TEXT("BizMenu"),I+1),L,T,176,186);
        }
        const float L=X+600,CX=L+143;
        UI.Box(L,Y+92,286,342,30,Pale);
        const auto& Book=User->FindComponentByClass<UTownLedgerComponent>()->Get();
        UI.Text(TEXT("오늘의 장부"),CX,Y+120,22,Ink);
        const TPair<const TCHAR*,FString> Rows[]={{TEXT("판 물건"),FString::Printf(TEXT("%d개"),Book.Sold)},{TEXT("매출"),Money(Book.Sales)},
            {TEXT("재료값"),Spent(Book.Cost)},{TEXT("직원 급료"),Spent(Book.Wages)}};
        for (int32 I=0;I<4;++I)
        {
            UI.Text(Rows[I].Key,L+68,Y+160+I*34,18,Teal,100);
            UI.Text(Rows[I].Value,L+212,Y+160+I*34,19,Ink,126);
        }
        UI.Box(L+22,Y+288,242,3,1,Mist);
        UI.Text(TEXT("남은 돈"),L+68,Y+314,19,Ink,100);
        UI.Text(Money(Book.Sales-Book.Cost-Book.Wages),L+212,Y+314,22,Ink,126);
        const auto& Last=Shop->Last();
        if (!Shop->IsTrading() && Book.Till>0) UI.Button(TEXT("BizCollect"),TEXT("금고 ")+Money(Book.Till)+TEXT(" 받기"),L+22,Y+346,242,42,Mint);
        else UI.Text(Shop->IsTrading() ? TEXT("금고에 ")+Money(Book.Till) : Last.Income>0 ? FString(TEXT("지갑에 +"))+Money(Last.Income) :
            FString(TEXT("급료는 번 돈에서만 나가요")),CX,Y+360,17,Teal,250);
        if (!Shop->IsTrading()) UI.Text(TEXT("종류와 이름은 마을 매니저가 바꿔 줘요"),CX,Y+411,15,Teal,250);
        UI.Button(Shop->IsTrading() ? TEXT("BizClose") : TEXT("BizOpen"),Shop->IsTrading() ? TEXT("장사 마감") : TEXT("장사 시작"),L,Y+450,286,64,Teal);
        return true;
    }

    // Staff. Terms are shown before anybody is asked over.
    const auto* Staff=User->FindComponentByClass<UTownStaffComponent>();
    const auto* Bond=User->FindComponentByClass<UTownFriendshipComponent>();
    const auto* Hire=Hiring;
    UI.Text(FString::Printf(TEXT("함께 일하는 주민 %d / %d      친밀도 %d부터는 친구로서 도와줘요"),Staff->Contracts().Num(),UTownStaffComponent::Limit,
        UTownHiringSubsystem::FriendFrom),X+DeskW*.5f,Y+100,19,Teal,820);
    const auto Residents=GetWorld()->GetSubsystem<UTownNeighborSubsystem>()->Residents();
    const float RowH=FMath::Min(78.f,400.f/FMath::Max(1,Residents.Num()));
    for (int32 I=0;I<Residents.Num();++I)
    {
        const auto* Data=Residents[I]->Resident.Get();
        const auto* Old=Staff->Find(Data->Id);
        const auto Terms=Hire->TermsFor(User,Data->Id);
        const float T=Y+122+I*RowH,M=T+(RowH-8)*.5f;
        UI.Box(X+34,T,852,RowH-8,24,Old ? Mint : Terms.bFriend ? Blush : Pale);
        UI.Text(Data->DisplayName.ToString(),X+96,M,24,Ink,104);
        UI.Text(FString::Printf(TEXT("친밀도 %d"),Terms.Closeness),X+206,M-12,16,Teal,130);
        Closeness(UI,Terms.Closeness,X+152,M+6,150);
        const FString Offer=Old ? FString::Printf(TEXT("%s   급료 하루 %s"),Old->bFriend ? TEXT("친구 계약") : TEXT("직원 계약"),*Money(Old->Wage)) :
            Terms.bFriend ? FString::Printf(TEXT("계약금 없이   간식값 하루 %s"),*Money(Terms.Wage)) :
            FString::Printf(TEXT("계약금 %s   급료 하루 %s"),*Money(Terms.Fee),*Money(Terms.Wage));
        UI.Text(Offer,X+500,M,19,Ink,330);
        const FName Button(TEXT("BizMeet"),I+1);
        if (Shop->IsTrading()) UI.Text(Shop->IsOnDuty(Data->Id) ? TEXT("일하는 중") : TEXT("마감 뒤에"),X+780,M,18,Teal,150);
        else if (!Old && Staff->IsFull()) UI.Text(TEXT("자리가 없어요"),X+780,M,18,Teal,150);
        else UI.Button(Button,Old ? (Hire->CanImprove(User,Data->Id) ? TEXT("다시 계약") : TEXT("이야기하기")) : TEXT("제안하기"),X+704,M-21,156,42,Old ? Cream : Teal);
    }
    UI.Text(TEXT("급료는 손님이 있었던 날에만, 금고에 번 돈이 있을 때만 나가요."),X+DeskW*.5f,Y+532,18,Teal,820);
    return true;
}

void ATownHUD::DrawContract(ATownController* PC,ATownCharacterBase* User)
{
    const auto* Hiring=GetWorld()->GetSubsystem<UTownHiringSubsystem>();
    const auto* Guest=Hiring->Guest();
    if (!Guest) return;
    const auto* Desk=PC->GetLocalPlayer()->GetSubsystem<UTownOwnerDesk>();
    const auto* Staff=User->FindComponentByClass<UTownStaffComponent>();
    const auto Stage=Hiring->Stage(User);
    const auto& Terms=Hiring->Offer();
    const auto* Old=Staff->Find(Guest->Resident->Id);
    FBagCanvas UI(*this,Canvas,PC);
    const float X=(UI.Width-820)*.5f,Y=UI.Height-262;
    if (const auto* Wallet=User->FindComponentByClass<UTownWalletComponent>()) UI.Coins(Money(Wallet->Balance()),UI.Width-188,82,158);
    UI.Box(X-3,Y+6,826,238,38,Ink);
    UI.Box(X,Y,820,236,36,Terms.bFriend ? Blush : Cream);
    UI.Box(X+34,Y-20,124,40,20,Teal);
    UI.Text(Guest->Resident->DisplayName.ToString(),X+96,Y,22,Cream,104);
    UI.Box(X+168,Y-20,250,40,20,Mint);
    UI.Text(FString::Printf(TEXT("친밀도 %d"),Terms.Closeness),X+222,Y,17,Teal,90);
    Closeness(UI,Terms.Closeness,X+278,Y-7,124);
    UI.Text(Hiring->Words().ToString(),X+410,Y+58,26,Ink,760);
    if (Stage==ETownTalk::Offer)
    {
        UI.Box(X+110,Y+92,600,56,26,FLinearColor(1,1,1,.62f));
        UI.Text(Old ? FString::Printf(TEXT("급료 하루 %s   →   %s"),*Money(Old->Wage),*Money(Terms.Wage)) :
            Terms.bFriend ? FString::Printf(TEXT("친구 계약      계약금 없음      간식값 하루 %s"),*Money(Terms.Wage)) :
            FString::Printf(TEXT("직원 계약      계약금 %s      급료 하루 %s"),*Money(Terms.Fee),*Money(Terms.Wage)),X+410,Y+120,21,Ink,570);
        UI.Button(TEXT("BizAccept"),Terms.bFriend ? TEXT("고마워, 같이 하자!") : TEXT("계약할게요"),X+120,Y+168,280,48,Teal);
        UI.Button(TEXT("BizLater"),TEXT("다음에 이야기해요"),X+420,Y+168,280,48,Pale);
    }
    else if (Stage==ETownTalk::Chat && Old)
    {
        UI.Text(Desk->IsAskingToEnd() ? FString(TEXT("정말 계약을 끝낼까요? 언제든 다시 계약할 수 있어요.")) :
            FString::Printf(TEXT("%s      급료 하루 %s"),Old->bFriend ? TEXT("친구 계약") : TEXT("직원 계약"),*Money(Old->Wage)),X+410,Y+120,20,Teal,720);
        UI.Button(TEXT("BizBye"),TEXT("계속 잘 부탁해"),X+120,Y+168,280,48,Teal);
        UI.Button(TEXT("BizEnd"),Desk->IsAskingToEnd() ? TEXT("네, 끝낼게요") : TEXT("계약 끝내기"),X+420,Y+168,280,48,Pale);
    }
    else UI.Button(TEXT("BizBye"),TEXT("또 봐요"),X+270,Y+168,280,48,Teal);
}
