// Talking to somebody with a job. Short questions use the speech box, choices with pictures use a panel.
#include "Player/UI/TownHUD.h"
#include "Business/Startup/TownBusinessComponent.h"
#include "Business/Startup/TownTrades.h"
#include "Core/Character/TownCharacterBase.h"
#include "Core/Interaction/TownInteractionPoint.h"
#include "Core/Inventory/TownInventoryComponent.h"
#include "Core/Wallet/TownWalletComponent.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "NPC/Service/TownServiceManager.h"
#include "NPC/Service/TownServiceNPC.h"
#include "Player/UI/TownCanvas.h"
#include "Player/UI/TownNameField.h"
#include "Player/Visiting/TownServiceVisit.h"
#include "Town/Housing/TownLoanComponent.h"
#include "Town/Museum/TownMuseumSubsystem.h"

namespace
{
using namespace TownUI;
constexpr float TalkW=820,PanelW=920;


FString JobName(ETownService Job,bool bFounded)
{
    switch (Job)
    {
    case ETownService::Startup: return bFounded ? TEXT("가게 새단장") : TEXT("가게 창업하기");
    case ETownService::Decorate: return TEXT("마을 꾸미기");
    case ETownService::HomeLoan: return TEXT("집 대출금 갚기");
    case ETownService::Museum: return TEXT("기증하기");
    case ETownService::BuyClothes: return TEXT("옷 사기");
    case ETownService::SellClothes: return TEXT("옷 팔기");
    default: return {};
    }
}

// The speaker's name tag and words along the top of a box.
void Speech(const FBagCanvas& UI,const FString& Name,const FString& Words,float X,float Y,float W,float H)
{
    UI.Box(X-3,Y+6,W+6,H+2,38,Ink);
    UI.Box(X,Y,W,H,36,Cream);
    UI.Box(X+34,Y-20,124,40,20,Teal);
    UI.Text(Name,X+96,Y,22,Cream,104);
    UI.Text(Words,X+W*.5f,Y+50,25,Ink,W-60);
}
}

void ATownHUD::DrawService(ATownController* PC,ATownCharacterBase* User)
{
    using P=ETownServicePage;
    auto* Visit=PC->GetLocalPlayer()->GetSubsystem<UTownServiceVisit>();
    const auto Page=Visit->Page();
    const auto* Host=Visit->Host();
    if (!Host) return;
    FBagCanvas UI(*this,Canvas,PC);
    const float W=UI.Width,H=UI.Height,X=(W-TalkW)*.5f,CX=W*.5f;
    const FString Name=Host->TalkPoint->DisplayName.ToString(),Words=Visit->Words().ToString();
    const auto* Business=User->FindComponentByClass<UTownBusinessComponent>();
    const auto* Wallet=User->FindComponentByClass<UTownWalletComponent>();

    if (Page==P::Menu)
    {
        const auto& Jobs=Host->Services;
        const float Y=H-196,Each=(TalkW-56)/(Jobs.Num()+1);
        Speech(UI,Name,Words,X,Y,TalkW,166);
        for (int32 I=0;I<Jobs.Num();++I)
            UI.Button(FName(TEXT("SvcJob"),int32(Jobs[I])+1),JobName(Jobs[I],Business && Business->IsFounded()),X+28+I*Each,Y+94,Each-12,48,Teal);
        UI.Button(TEXT("Leave"),TEXT("F   다음에 올게요"),X+28+Jobs.Num()*Each,Y+94,Each-12,48,Pale);
        return;
    }

    if (Page==P::Trade || Page==P::Museum)
    {
        const float L0=(W-PanelW)*.5f,PanelH=Page==P::Trade ? 430.f : 512.f,Y=FMath::Max(112.f,(H-PanelH)*.5f);
        DrawRect(FLinearColor(.018f,.039f,.047f,.42f),0,0,Canvas->SizeX,Canvas->SizeY);
        Speech(UI,Name,Words,L0,Y,PanelW,PanelH);
        if (Page==P::Trade)
        {
            const auto Trades=TownTrades::All();
            for (int32 I=0;I<Trades.Num();++I)
            {
                const float L=L0+34+I*288,T=Y+88;
                const bool bPicked=Visit->Trade()==Trades[I].Id,bHover=UI.Hover(L,T,276,238);
                UI.Box(L,T,276,238,32,bHover ? Honey : bPicked ? Teal : Pale);
                if (bHover || bPicked) UI.Box(L+5,T+5,266,228,28,bPicked ? Mint : Cream);
                UI.Icon(Icons.FindRef(Trades[I].Icon),L+138,T+64,104);
                UI.Text(Trades[I].Name.ToString(),L+138,T+132,28,Ink);
                UI.Text(Trades[I].Hint.ToString(),L+138,T+162,17,Teal,250);
                for (int32 G=0;G<Trades[I].Goods.Num();++G) UI.Icon(Icons.FindRef(Trades[I].Goods[G].Icon),L+28+G*44,T+204,40);
                UI.Hit(FName(TEXT("SvcTrade"),I+1),L,T,276,238);
            }
            UI.Text(TEXT("창업도 새단장도 무료예요.  언제든 다시 바꿀 수 있어요."),L0+300,Y+376,18,Teal,480);
        }
        else
        {
            const auto* Museum=GetWorld()->GetSubsystem<UTownMuseumSubsystem>();
            const auto Wanted=UTownMuseumSubsystem::Wanted();
            const auto Sections=UTownMuseumSubsystem::Sections();
            const float Tab=860.f/Sections.Num();
            for (int32 I=0;I<Sections.Num();++I)
            {
                const int32 Given=Museum->Count(Sections[I]),All=UTownMuseumSubsystem::Wanted(Sections[I]).Num();
                UI.Button(FName(TEXT("SvcPart"),I+1),FString::Printf(TEXT("%s   %d / %d"),*UTownMuseumSubsystem::SectionName(Sections[I]).ToString(),Given,All),
                    L0+34+I*Tab,Y+78,Tab-6,40,Visit->Section()==Sections[I] ? Teal : Given==All ? Honey : Pale);
            }
            const auto Shown=UTownMuseumSubsystem::Wanted(Visit->Section());
            // A long section gets small cards with the picture beside the name.
            const bool bSmall=Shown.Num()>8;
            const int32 Columns=Shown.Num()>16 ? 5 : 4;
            const int32 Rows=FMath::Max(2,FMath::DivideAndRoundUp(Shown.Num(),Columns));
            const float Each=860.f/Columns,Wide=Each-10;
            const float RowH=308.f/Rows;
            for (int32 Pos=0;Pos<Shown.Num();++Pos)
            {
                const FName Item=Shown[Pos];
                const float L=L0+34+(Pos%Columns)*Each,T=Y+132+(Pos/Columns)*RowH,High=RowH-10;
                const bool bGiven=Museum->Has(Item);
                const int32 Count=User->Inventory->Count(Item);
                const bool bReady=!bGiven && Count>0,bHover=bReady && UI.Hover(L,T,Wide,High);
                UI.Box(L,T,Wide,High,bSmall ? 20 : 26,bHover ? Honey : bReady ? Teal : bGiven ? Mint : Mist);
                if (bReady) UI.Box(L+4,T+4,Wide-8,High-8,bSmall ? 17 : 23,Cream);
                if (!bGiven) UI.Hit(FName(TEXT("SvcGive"),Wanted.Find(Item)+1),L,T,Wide,High);
                if (bSmall)
                {
                    const float TX=L+56+(Wide-62)*.5f;
                    UI.Icon(Icons.FindRef(Item),L+32,T+High*.5f,50);
                    UI.Text(TownItems::Find(Item)->Name.ToString(),TX,T+High*.35f,17,Ink,Wide-66);
                    UI.Text(bGiven ? FString(TEXT("전시 중")) : bReady ? FString::Printf(TEXT("기증하기  %d"),Count) : FString(TEXT("아직 못 찾았어요")),
                        TX,T+High*.7f,14,Teal,Wide-66);
                    continue;
                }
                UI.Icon(Icons.FindRef(Item),L+102,T+High*.35f,High*.56f);
                UI.Text(TownItems::Find(Item)->Name.ToString(),L+102,T+High*.7f,20,Ink,186);
                UI.Text(bGiven ? FString(TEXT("전시 중")) : bReady ? FString::Printf(TEXT("눌러서 기증하기   보유 %d"),Count) :
                    FString(TEXT("아직 못 찾았어요")),L+102,T+High*.86f,15,Teal,186);
            }
            UI.Text(FString::Printf(TEXT("전시 %d / %d      한 종류에 하나씩, 기증한 물건은 전시실에 남아요."),Museum->Count(),Wanted.Num()),L0+320,Y+460,18,Teal,540);
        }
        UI.Button(TEXT("SvcMenu"),TEXT("돌아가기"),L0+PanelW-306,Y+PanelH-76,130,46,Pale);
        UI.Button(TEXT("Leave"),TEXT("F   마치기"),L0+PanelW-164,Y+PanelH-76,130,46,Teal);
        return;
    }

    if (Page==P::Name)
    {
        auto* Field=PC->GetLocalPlayer()->GetSubsystem<UTownNameField>();
        const float Y=H-318;
        Speech(UI,Name,Words,X,Y,TalkW,288);
        const FString Typed=Field->Text().TrimStartAndEnd();
        const bool bLong=Typed.Len()>UTownBusinessComponent::NameLimit;
        const float L=X+130,T=Y+82;
        UI.Box(L,T,560,58,27,bLong ? Coral : Teal);
        UI.Box(L+4,T+4,552,50,23,FLinearColor::White);
        UI.Text(FString::Printf(TEXT("%d / %d"),Typed.Len(),UTownBusinessComponent::NameLimit),L+516,T+30,16,bLong ? Coral : Teal,70);
        UI.Hit(TEXT("SvcFocus"),L,T,560,58);
        Field->Place(FBox2f(FVector2f((L+66)/W,(T+4)/H),FVector2f((L+480)/W,(T+54)/H)),26*UI.S*.66f);
        if (const auto* Kind=TownTrades::Find(Visit->Trade()))
        {
            UI.Text(TEXT("이런 이름은 어때요?"),X+112,Y+176,17,Teal,150);
            for (int32 I=0;I<Kind->Names.Num();++I)
                UI.Button(FName(TEXT("SvcIdea"),I+1),Kind->Names[I],X+200+I*148,Y+157,140,38,Typed==Kind->Names[I] ? Mint : Pale);
        }
        UI.Button(TEXT("SvcRetrade"),TEXT("종류 다시 고르기"),X+150,Y+216,210,48,Pale);
        UI.Button(TEXT("SvcNamed"),TEXT("이 이름으로 할게요"),X+376,Y+216,294,48,bLong || Typed.IsEmpty() ? Mist : Teal);
        return;
    }

    if (Page==P::Confirm || Page==P::Done)
    {
        const auto* Kind=TownTrades::Find(Visit->Trade());
        // The sign as it will hang over the door.
        const float SY=H*.5f-150;
        UI.Box(CX-253,SY-3,506,136,40,Ink);
        UI.Box(CX-250,SY-8,500,136,38,Honey);
        UI.Box(CX-240,SY+2,480,116,32,Cream);
        if (Kind) UI.Icon(Icons.FindRef(Kind->Icon),CX-178,SY+60,88);
        UI.Text(Visit->Name(),CX+44,SY+48,38,Ink,320);
        if (Kind) UI.Text(Kind->Name.ToString(),CX+44,SY+88,19,Teal,320);
        const float Y=H-196;
        Speech(UI,Name,Words,X,Y,TalkW,166);
        if (Page==P::Done)
        {
            UI.Button(TEXT("SvcMenu"),TEXT("다른 이야기도 있어요"),X+120,Y+94,280,48,Pale);
            UI.Button(TEXT("Leave"),TEXT("F   고마워요!"),X+420,Y+94,280,48,Teal);
            return;
        }
        UI.Button(TEXT("SvcRename"),TEXT("이름을 고칠래요"),X+120,Y+94,280,48,Pale);
        UI.Button(TEXT("SvcFound"),Business && Business->IsFounded() ? TEXT("좋아요, 바꿔 주세요!") : TEXT("좋아요, 가게를 열게요!"),X+420,Y+94,280,48,Teal);
        return;
    }

    if (Page!=P::Loan) return;
    const auto* Loan=User->FindComponentByClass<UTownLoanComponent>();
    if (!Loan || !Wallet) return;
    const int32 Owed=Loan->Owed(),Paid=UTownLoanComponent::Principal-Owed;
    const float LH=Owed ? 300.f : 226.f,Y=H-LH-30;
    UI.Coins(Money(Wallet->Balance()),W-188,82,158);
    Speech(UI,Name,Words,X,Y,TalkW,LH);
    UI.Text(Owed ? TEXT("남은 대출금 ")+Money(Owed) : FString(TEXT("남은 대출금 없음")),X+170,Y+98,20,Ink,250);
    UI.Text(FString::Printf(TEXT("지금까지 %s 갚음"),*Money(Paid)),X+TalkW-170,Y+98,17,Teal,260);
    UI.Box(X+50,Y+116,TalkW-100,18,9,Mist);
    if (const float Fill=(TalkW-100)*Paid/UTownLoanComponent::Principal; Fill>=18) UI.Box(X+50,Y+116,Fill,18,9,Honey);
    if (Owed)
    {
        const int32 All=FMath::Min(Owed,Wallet->Balance());
        constexpr int32 Num=UE_ARRAY_COUNT(UTownServiceVisit::Sums);
        for (int32 I=0;I<=Num;++I)
        {
            const int32 Sum=I<Num ? FMath::Min(Owed,UTownServiceVisit::Sums[I]) : All;
            const bool bPicked=Visit->Sum()>0 && Visit->Sum()==Sum;
            UI.Button(FName(TEXT("SvcSum"),I+1),I<Num ? Money(UTownServiceVisit::Sums[I]) : FString(All==Owed ? TEXT("남은 만큼 전부") : TEXT("가진 만큼 전부")),
                X+40+I*150,Y+152,140,42,bPicked ? Mint : Pale);
        }
    }
    const float BY=Y+LH-82;
    UI.Button(TEXT("SvcMenu"),TEXT("돌아가기"),X+(Owed ? 120 : 270),BY,Owed ? 200 : 280,48,Pale);
    if (Owed) UI.Button(TEXT("SvcRepay"),Visit->Sum()>0 ? Money(Visit->Sum())+TEXT(" 갚기") : FString(TEXT("금액을 골라 주세요")),
        X+340,BY,360,48,Visit->Sum()>0 && Wallet->CanPay(Visit->Sum()) ? Teal : Mist);
}
