// Part-time work at the cafe. The counter stays visible, so the panel keeps to the lower edge.
#include "Player/UI/TownHUD.h"
#include "Business/Cafe/TownCafeStockComponent.h"
#include "Business/Cafe/TownCafeSubsystem.h"
#include "Core/Character/TownCharacterBase.h"
#include "Core/Trade/TownDealSubsystem.h"
#include "Core/Wallet/TownWalletComponent.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "NPC/Character/TownNPCCharacter.h"
#include "NPC/Personality/TownResidentData.h"
#include "Player/UI/TownCanvas.h"
#include "Player/Working/TownCafeShift.h"

namespace
{
using namespace TownUI;

struct FPart
{
    const TCHAR* Art;
    const TCHAR* Name;
};
const FPart CupParts[]={{TEXT(""),TEXT("")},{TEXT("CafeMug"),TEXT("머그잔")},{TEXT("CafeGlass"),TEXT("유리잔")}};
const FPart BaseParts[]={{TEXT(""),TEXT("")},{TEXT("CafeCoffee"),TEXT("커피")},{TEXT("CafeTea"),TEXT("홍차")},
    {TEXT("CafeApple"),TEXT("사과즙")},{TEXT("CafeMilk"),TEXT("우유")}};
const FPart TopParts[]={{TEXT(""),TEXT("그대로")},{TEXT("CafeMilk"),TEXT("우유 거품")},{TEXT("CafeHoney"),TEXT("꿀")},{TEXT("CafePetal"),TEXT("꽃잎")}};
}

void ATownHUD::DrawCafe(ATownController* PC,ATownCharacterBase* User)
{
    FBagCanvas UI(*this,Canvas,PC);
    const float W=UI.Width,H=UI.Height;
    const auto* Cafe=GetWorld()->GetSubsystem<UTownCafeSubsystem>();
    const auto* Shift=PC->GetLocalPlayer()->GetSubsystem<UTownCafeShift>();
    const auto* Now=Shift->Ticket();
    const auto Art=[&](const TCHAR* Name){ return Icons.FindRef(FName(Name)).Get(); };

    UI.Box(30,28,232,46,23,Cream);
    UI.Text(FString::Printf(TEXT("몽글 카페   남은 재료 %d잔"),Cafe->CupsLeft()),146,51,19,Ink,214);
    UI.Button(TEXT("Leave"),TEXT("Esc   그만하기"),W-186,28,156,46,Cream);
    if (const auto* Wallet=User->FindComponentByClass<UTownWalletComponent>())
        UI.Coins(UTownWalletComponent::Format(Wallet->Balance()).ToString(),W-188,82,158);
    if (Cafe->ShiftCups()>0)
        UI.Pill(FString::Printf(TEXT("오늘 %d잔   %s"),Cafe->ShiftCups(),*UTownWalletComponent::Format(Cafe->ShiftPay()).ToString()),W-109,148,170,18);

    // Tickets.
    float Y=88;
    bool bComing=false;
    for (const auto& Order : Cafe->Orders())
    {
        if (Order.Stage==ETownOrderStage::Coming)
        {
            bComing=true;
            continue;
        }
        const auto* Drink=TownCafe::Find(Order.Drink);
        const bool bChosen=Now && Now->Id==Order.Id,bHover=UI.Hover(30,Y,244,98);
        UI.Box(30,Y,244,98,24,bHover ? Honey : bChosen ? Teal : Pale);
        UI.Box(34,Y+4,236,90,21,Cream);
        UI.Hit(FName(TEXT("CafeTicket"),Order.Id+1),30,Y,244,98);
        UI.Icon(Icons.FindRef(TownCafe::Art(Drink->Mix)),78,Y+49,80);
        UI.Text(Order.Name.ToString()+(Order.Stage==ETownOrderStage::Ready ? TEXT("   완성!") : TEXT("")),194,Y+19,16,Teal,146);
        UI.Text(Drink->Name.ToString(),194,Y+41,21,Ink,146);
        if (Order.Stage==ETownOrderStage::Unpaid) UI.Text(TEXT("품삯 받기"),194,Y+72,17,Teal);
        else
        {
            const TCHAR* Parts[]={CupParts[int32(Drink->Mix.Cup)].Art,BaseParts[int32(Drink->Mix.Base)].Art,TopParts[int32(Drink->Mix.Topping)].Art};
            const int32 Count=Drink->Mix.Topping==ETownTopping::None ? 2 : 3;
            for (int32 I=0;I<Count;++I) UI.Icon(Art(Parts[I]),194+(I-(Count-1)*.5f)*40,Y+73,34);
        }
        Y+=106;
    }

    // What the last customer said.
    if (!Cafe->Words().IsEmpty() && GetWorld()->GetSubsystem<UTownCafeSubsystem>()->Orders().Num()+Cafe->ShiftCups()>0)
    {
        const FString Words=Cafe->Words().ToString();
        const float Wide=FMath::Clamp(Words.Len()*17.f+60.f,260.f,640.f),X=W*.5f;
        UI.Box(X-Wide*.5f,124,Wide,54,26,Cream);
        UI.Box(X-Wide*.5f+22,106,92,30,15,Teal);
        UI.Text(Cafe->Speaker().ToString(),X-Wide*.5f+68,121,17,Cream,80);
        UI.Text(Words,X,155,21,Ink,Wide-34);
    }

    const float L=(W-1140)*.5f,T=H-202;
    UI.Box(L-3,T+6,1146,186,36,Ink);
    UI.Box(L,T,1140,184,34,Cream);
    if (!Now)
    {
        UI.Text(bComing ? TEXT("손님이 오고 있어요") : Cafe->CupsLeft()<=0 ? TEXT("재료가 다 떨어졌어요") :
            Cafe->IsQuiet() ? TEXT("지금은 바깥에 나온 주민이 없어요") : TEXT("손님을 기다리는 중이에요"),W*.5f,T+76,28,Ink);
        UI.Text(Cafe->CupsLeft()<=0 ? TEXT("아침, 낮, 저녁, 밤이 바뀔 때마다 새 재료가 들어와요.") :
            Cafe->IsQuiet() ? TEXT("시간이 바뀌면 다시 들러 보세요.") : TEXT("언제든 걸어 나가면 일이 끝나요."),W*.5f,T+115,19,Teal);
        return;
    }
    const auto* Drink=TownCafe::Find(Now->Drink);
    const float RX=L+906;
    if (Now->Stage==ETownOrderStage::Waiting)
    {
        const auto Group=[&](const TCHAR* Title,const TCHAR* Button,TConstArrayView<FPart> Parts,int32 First,int32 Picked,float X)
        {
            const int32 Count=Parts.Num()-First;
            UI.Text(Title,X+Count*41-3,T+25,19,Teal);
            for (int32 I=First;I<Parts.Num();++I)
            {
                const float BX=X+(I-First)*82,BY=T+44;
                const bool bPicked=Picked==I,bHover=UI.Hover(BX,BY,76,118);
                UI.Box(BX,BY,76,118,22,bHover ? Honey : bPicked ? Teal : Pale);
                if (bPicked || bHover) UI.Box(BX+4,BY+4,68,110,19,bPicked ? Mint : Cream);
                if (*Parts[I].Art) UI.Icon(Art(Parts[I].Art),BX+38,BY+46,66);
                else UI.Text(TEXT("·"),BX+38,BY+46,44,Teal);
                UI.Text(Parts[I].Name,BX+38,BY+98,16,Ink,68);
                UI.Hit(FName(Button,I+1),BX,BY,76,118);
            }
        };
        const auto& Cup=Shift->Mix();
        Group(TEXT("잔"),TEXT("CafeCup"),CupParts,1,int32(Cup.Cup),L+24);
        Group(TEXT("음료"),TEXT("CafeBase"),BaseParts,1,int32(Cup.Base),L+210);
        Group(TEXT("더하기"),TEXT("CafeTop"),TopParts,0,int32(Cup.Topping),L+560);
        if (Cup.IsReady())
        {
            const auto* Known=TownCafe::Match(Cup);
            UI.Icon(Icons.FindRef(TownCafe::Art(Cup)),RX+104,T+56,84);
            UI.Text(Known ? Known->Name.ToString() : FString(TEXT("이름 없는 음료")),RX+104,T+107,19,Ink,200);
        }
        else UI.Text(TEXT("잔과 음료를 골라요"),RX+104,T+72,19,Teal,204);
        const bool bCan=Cup.IsReady() && Cafe->CupsLeft()>0;
        UI.Button(TEXT("CafeMain"),Cafe->CupsLeft()<=0 ? TEXT("재료가 없어요") : TEXT("F   따르기"),RX,T+122,208,46,bCan ? Teal : Mist);
        return;
    }
    if (Now->Stage==ETownOrderStage::Pouring)
    {
        const float Fill=Cafe->Fill(User),BX=L+50,BY=T+82,BW=800;
        UI.Text(TEXT("초록 칸에서 멈추면 딱 좋아요"),BX+BW*.5f,T+44,22,Ink);
        UI.Box(BX,BY,BW,44,22,Mist);
        UI.Box(BX+BW*TownCafe::FillFrom,BY-6,BW*(TownCafe::FillTo-TownCafe::FillFrom),56,12,FLinearColor::FromSRGBColor(FColor(118,196,142)));
        if (BW*Fill>=30) UI.Box(BX,BY+7,BW*Fill,30,15,Honey);
        UI.Box(BX+BW*Fill-4,BY-10,8,64,4,Ink);
        UI.Text(TEXT("넘쳐도 괜찮아요. 맛은 그대로예요."),BX+BW*.5f,T+158,17,Teal);
        UI.Icon(Icons.FindRef(TownCafe::Art(Now->Made)),RX+104,T+62,100);
        UI.Button(TEXT("CafeMain"),TEXT("F   멈추기"),RX,T+122,208,46,Teal);
        return;
    }
    const auto* Made=TownCafe::Match(Now->Made);
    UI.Icon(Icons.FindRef(TownCafe::Art(Now->Made)),L+128,T+92,142);
    const bool bUnpaid=Now->Stage==ETownOrderStage::Unpaid;
    UI.Text(bUnpaid ? FString(TEXT("지갑이 가득 차서 품삯을 맡아 뒀어요")) : TownCafe::IsNeat(Now->Fill) ? FString(TEXT("딱 맞게 따랐어요!")) :
        Now->Fill<TownCafe::FillFrom ? FString(TEXT("살짝 모자라지만 맛있어 보여요")) : FString(TEXT("찰랑찰랑 가득 찼어요")),L+540,T+72,28,Ink,620);
    UI.Text(bUnpaid ? FString(TEXT("닢을 조금 쓴 뒤에 다시 눌러 주세요.")) : Now->Made==Drink->Mix ?
        FString::Printf(TEXT("%s에게 줄 %s"),*Now->Name.ToString(),*Drink->Name.ToString()) :
        FString::Printf(TEXT("%s 대신 %s…  이것도 좋아할까요?"),*Drink->Name.ToString(),Made ? *Made->Name.ToString() : TEXT("이름 없는 음료")),
        L+540,T+116,20,Teal,620);
    UI.Button(TEXT("CafeMain"),bUnpaid ? TEXT("F   품삯 받기") : TEXT("F   건네기"),RX,T+66,208,54,Teal);
}

void ATownHUD::DrawCafeNotice(ATownController* PC,ATownCharacterBase* User)
{
    FBagCanvas UI(*this,Canvas,PC);
    const auto* Cafe=GetWorld()->GetSubsystem<UTownCafeSubsystem>();
    const float X=(UI.Width-600)*.5f,Y=(UI.Height-330)*.5f;
    DrawRect(FLinearColor(.018f,.039f,.047f,.42f),0,0,Canvas->SizeX,Canvas->SizeY);
    UI.Box(X-3,Y+7,606,333,40,Ink);
    UI.Box(X,Y,600,330,38,Cream);
    UI.Text(TEXT("몽글 카페"),X+300,Y+46,32,Ink);
    const auto Drinks=TownCafe::Menu();
    const float Gap=520.f/Drinks.Num();
    for (int32 I=0;I<Drinks.Num();++I) UI.Icon(Icons.FindRef(TownCafe::Art(Drinks[I].Mix)),X+40+Gap*(I+.5f),Y+116,FMath::Min(76.f,Gap));
    UI.Text(TEXT("주문대로 만들어 건네면 바로 품삯을 받아요."),X+300,Y+180,20,Ink,540);
    UI.Text(FString::Printf(TEXT("남은 재료 %d잔      언제든 그만둘 수 있어요"),Cafe->CupsLeft()),X+300,Y+210,18,Teal,540);
    UI.Button(TEXT("CafeBegin"),TEXT("알바 시작"),X+76,Y+250,270,54,Teal);
    UI.Button(TEXT("Leave"),TEXT("F   다음에"),X+364,Y+250,160,54,Pale);
}

void ATownHUD::DrawCafeOrder(ATownController* PC,ATownCharacterBase* User)
{
    FBagCanvas UI(*this,Canvas,PC);
    const auto* Cafe=GetWorld()->GetSubsystem<UTownCafeSubsystem>();
    const auto* Wallet=User->FindComponentByClass<UTownWalletComponent>();
    const auto* Staff=Cast<ATownNPCCharacter>(Cafe->Staff());
    if (Wallet) UI.Coins(UTownWalletComponent::Format(Wallet->Balance()).ToString(),UI.Width-188,28,158);
    // The counter stays in view, like the panel for work.
    const float X=(UI.Width-960)*.5f,Y=UI.Height-262;
    UI.Box(X-3,Y+6,966,246,38,Ink);
    UI.Box(X,Y,960,244,36,Cream);
    const FString Name=Staff ? Staff->Resident->DisplayName.ToString() : FString();
    if (const auto* Mine=Cafe->OrderOf(User))
    {
        const auto* Drink=TownCafe::Find(Mine->Drink);
        UI.Icon(Icons.FindRef(TownCafe::Art(Drink->Mix)),X+150,Y+118,140);
        UI.Text(FText::Format(NSLOCTEXT("TownShift","Making","{0}|hpp(이,가) {1}|hpp(을,를) 만들고 있어요"),FText::FromString(Name),Drink->Name).ToString(),X+540,Y+78,25,Ink,620);
        const float Fill=Mine->Stage==ETownOrderStage::Waiting ? 0.f : Mine->Stage==ETownOrderStage::Pouring ? Cafe->Fill(Cafe->Staff()) : 1.f;
        UI.Box(X+300,Y+108,480,24,12,Mist);
        if (480*Fill>=24) UI.Box(X+300,Y+108,480*Fill,24,12,Honey);
        UI.Text(TEXT("받을 때 값을 내요. 그만두면 돈은 그대로예요."),X+540,Y+158,18,Teal,620);
        UI.Button(TEXT("Leave"),TEXT("F   그만두기"),X+450,Y+182,180,44,Pale);
        return;
    }
    // A guest's question is on its way.
    const bool bAsking=GetWorld()->GetSubsystem<UTownDealSubsystem>()->Asking()!=nullptr;
    UI.Text(Name+(bAsking ? TEXT("    주문 받았어! 잠깐만.") : TEXT("    어떤 음료로 줄까?")),X+300,Y+36,25,Ink,500);
    UI.Text(FString::Printf(TEXT("남은 재료 %d잔"),Cafe->CupsLeft()),X+842,Y+36,18,Teal,180);
    const auto Drinks=TownCafe::Menu();
    for (int32 I=0;I<Drinks.Num();++I)
    {
        const float L=X+24+I*153,T=Y+62;
        const bool bCan=!bAsking && Cafe->CupsLeft()>0 && Wallet && Wallet->CanPay(Drinks[I].Price),bHover=UI.Hover(L,T,147,122);
        UI.Box(L,T,147,122,24,bHover ? Honey : bCan ? Mint : Mist);
        UI.Box(L+4,T+4,139,114,21,Cream);
        UI.Icon(Icons.FindRef(TownCafe::Art(Drinks[I].Mix)),L+73,T+40,68);
        UI.Text(Drinks[I].Name.ToString(),L+73,T+82,18,Ink,130);
        UI.Text(Money(Drinks[I].Price),L+73,T+104,17,Teal,130);
        UI.Hit(FName(TEXT("CafeBuy"),I+1),L,T,147,122);
    }
    const bool bGuest=User->IsVisitor();
    if (bGuest) UI.Text(TEXT("카페 알바는 섬 주인만 할 수 있어요"),X+222,Y+213,17,Teal,340);
    else UI.Button(TEXT("CafeSwap"),TEXT("교대하고 알바하기"),X+282,Y+192,210,42,Mint);
    UI.Button(TEXT("Leave"),TEXT("F   다음에"),X+(bGuest ? 395 : 508),Y+192,170,42,Pale);
}
