// The wardrobe on the phone and the counter of the clothes shop. Both show the tiles of their desk and send clicks back by name.
#include "Player/UI/TownHUD.h"
#include "Core/Character/TownCharacterBase.h"
#include "Player/Customization/TownClothes.h"
#include "Player/Customization/TownStyleCatalog.h"
#include "Player/Customization/TownWardrobeDesk.h"
#include "Player/Customization/TownWardrobeSubsystem.h"
#include "Player/Shopping/TownBoutiqueDesk.h"
#include "Player/UI/TownFittingCanvas.h"
#include "Town/Shop/TownBoutiqueSubsystem.h"

namespace TownClothesUI
{
using namespace TownFittingUI;

// The colors as they are, because two of their names may sound alike.
void Dots(const FBagCanvas& UI,const FTownCloth& Cloth,float Right,float Y)
{
    const bool bHat=TownClothes::IsHat(Cloth);
    const auto Dot=[&](ETownStyleKind Kind,FName Id,float X)
    {
        const auto* Option=TownStyles::Find(Kind,Id);
        if (!Option) return;
        UI.Box(X,Y,18,18,9,Ink);
        UI.Box(X+2,Y+2,14,14,7,FLinearColor(Option->Color));
    };
    if (!bHat) Dot(ETownStyleKind::BottomColor,Cloth.Second,Right-18);
    Dot(bHat ? ETownStyleKind::HatColor : ETownStyleKind::TopColor,Cloth.Color,Right-(bHat ? 18 : 34));
}

void Pages(const FBagCanvas& UI,const TCHAR* Before,const TCHAR* After,int32 Page,int32 Count,float Middle,float Y)
{
    if (Count<2) return;
    Arrow(UI,Before,TEXT("‹"),Middle-84,Y,36,Pale);
    Arrow(UI,After,TEXT("›"),Middle+48,Y,36,Pale);
    UI.Text(FString::Printf(TEXT("%d / %d"),Page+1,Count),Middle,Y+18,18,Ink,90);
}
}

void ATownHUD::DrawWardrobe(ATownController* PC)
{
    using namespace TownClothesUI;
    FBagCanvas UI(*this,Canvas,PC);
    const auto* Desk=PC->WardrobeDesk();
    const auto At=Panel(UI);
    const float L=At.X,Y=At.Y;
    UI.Text(TEXT("옷장"),L+50,Y+38,31,Ink,120);
    UI.Text(TEXT("내 옷과 모자를 언제든 갈아입어요"),L+Inside-150,Y+40,17,Teal,290);
    const int32 Outfits=Desk->Tiles(false).Num(),Hats=Desk->Tiles(true).Num()-1;
    UI.Button(FName(TEXT("WearTab"),1),FString::Printf(TEXT("옷  %d"),Outfits),L,Y+72,294,40,Desk->IsHats() ? Pale : Teal);
    UI.Button(FName(TEXT("WearTab"),2),FString::Printf(TEXT("모자  %d"),Hats),L+306,Y+72,294,40,Desk->IsHats() ? Teal : Pale);

    constexpr float W=145,H=126,StepX=151.6f,StepY=133;
    const float Top=Y+126;
    const auto Shown=Desk->Shown();
    for (int32 I=0;I<Shown.Num();++I)
    {
        const int32 Number=Shown[I];
        const float X=L+(I%4)*StepX,T=Top+(I/4)*StepY;
        const bool bOn=Desk->IsOn(Number);
        const auto Cloth=TownClothes::FromNumber(Number);
        Tile(UI,FName(TEXT("WearPick"),Number+1),Desk->Picture(Number),X,T,W,H,68,bOn);
        UI.Text(Number==UTownWardrobeDesk::Bare ? TEXT("모자 벗기") : TownClothes::Name(Cloth).ToString(),X+W*.5f,T+88,16,bOn ? Teal : Ink,W-14);
        UI.Text(TownClothes::Colors(Cloth).ToString(),X+W*.5f,T+107,13,Teal,W-14);
        if (bOn) Badge(UI,TEXT("지금"),X+W,T,48,Teal);
    }
    const float Middle=L+Inside*.5f;
    Pages(UI,TEXT("WearPrev"),TEXT("WearNext"),Desk->Page(),Desk->Pages(),Middle,Top+3*StepY+2);
    UI.Text(TEXT("새 옷은 보글의 옷가게에서 살 수 있어요"),Middle,Y+PanelH-88,16,Teal,Inside-20);
    UI.Button(TEXT("WearCancel"),TEXT("그만두기"),L+20,Y+PanelH-62,190,46,Pale);
    UI.Button(TEXT("WearSave"),TEXT("이대로 입을게요"),L+226,Y+PanelH-62,Inside-246,46,Teal);
    Beside(UI,*GetWorld());
}

void ATownHUD::DrawBoutique(ATownController* PC)
{
    using namespace TownClothesUI;
    using E=ETownClothResult;
    FBagCanvas UI(*this,Canvas,PC);
    const auto* Desk=PC->BoutiqueDesk();
    const auto* User=PC->GetPawn<ATownCharacterBase>();
    const auto* Wallet=User ? User->FindComponentByClass<UTownWalletComponent>() : nullptr;
    if (!Wallet) return;
    const auto At=Panel(UI);
    const float L=At.X,Y=At.Y,Middle=L+Inside*.5f;
    const bool bSelling=Desk->IsSelling();
    UI.Text(bSelling ? TEXT("옷 팔기") : TEXT("오늘의 옷"),L+74,Y+38,31,Ink,180);
    UI.Coins(Money(Wallet->Balance()),L+Inside-160,Y+19,158);
    // The shopkeeper.
    UI.Box(L,Y+72,Inside,56,22,Pale);
    UI.Box(L+14,Y+84,72,32,16,Teal);
    UI.Text(TEXT("보글"),L+50,Y+100,18,Cream,60);
    UI.Text(Desk->Words().ToString(),L+342,Y+100,19,Ink,490);

    const auto Shown=Desk->Shown();
    const auto* Closets=GetWorld()->GetSubsystem<UTownWardrobeSubsystem>();
    const auto Owned=bSelling ? Closets->Owned(*User) : TArray<FTownOwnedCloth>();
    const auto Draw=[&](int32 Number,float X,float T,float W,float H,float High)
    {
        const auto Cloth=TownClothes::FromNumber(Number);
        const bool bPicked=Desk->Picked()==Number,bWorn=Desk->IsWorn(Number),bMine=Desk->IsOwned(Number);
        Tile(UI,FName(TEXT("TailorPick"),Number+1),Desk->Picture(Number),X,T,W,H,High,bPicked);
        const float Words=T+High+22;
        UI.Text(TownClothes::Name(Cloth).ToString(),X+W*.5f,Words,bSelling ? 16 : 19,bPicked ? Teal : Ink,W-16);
        UI.Text(TownClothes::Colors(Cloth).ToString(),X+W*.5f,Words+19,bSelling ? 13 : 15,Teal,W-16);
        const auto* Own=Owned.FindByPredicate([&](const FTownOwnedCloth& Each){ return Each.Cloth==Cloth; });
        const FString Price=bWorn ? FString(TEXT("입고 있어요")) : bSelling ? (Own ? TEXT("+")+Money(TownClothes::SalePrice(*Own)) : FString()) :
            bMine ? FString(TEXT("가졌어요")) : Money(TownClothes::Price(Cloth));
        UI.Box(X+14,Words+31,W-28,25,12,bWorn || (bMine && !bSelling) ? Mint : Honey);
        UI.Text(Price,X+W*.5f,Words+44,16,Ink,W-36);
        Dots(UI,Cloth,X+W-12,T+12);
    };
    if (bSelling)
    {
        for (int32 I=0;I<Shown.Num();++I) Draw(Shown[I],L+(I%4)*151.6f,Y+142+(I/4)*169,145,161,82);
        Pages(UI,TEXT("TailorPrev"),TEXT("TailorNext"),Desk->Page(),Desk->Pages(),Middle,Y+484);
        if (Shown.IsEmpty()) UI.Text(TEXT("옷장이 비어 있어요"),Middle,Y+290,22,Teal);
    }
    else
    {
        // Outfits above, hats below.
        int32 Count[2]={},Seen[2]={};
        for (const int32 Number : Shown) ++Count[TownClothes::IsHat(TownClothes::FromNumber(Number))];
        for (const int32 Number : Shown)
        {
            const int32 Row=TownClothes::IsHat(TownClothes::FromNumber(Number));
            constexpr float W=190,Gap=15;
            const float Wide=Count[Row]*W+(Count[Row]-1)*Gap;
            Draw(Number,Middle-Wide*.5f+Seen[Row]++*(W+Gap),Y+(Row ? 348 : 142),W,Row ? 184 : 198,Row ? 100 : 114);
        }
    }

    // The chosen one, and what can be done with it.
    const auto Cloth=TownClothes::FromNumber(Desk->Picked());
    const auto State=Desk->State();
    FString Line=bSelling ? TEXT("입고 있는 것은 팔 수 없어요") : TEXT("고르면 왼쪽에서 입은 모습을 볼 수 있어요");
    if (!Cloth.IsNone()) Line=TownClothes::Name(Cloth).ToString()+TEXT("   ·   ")+TownClothes::Colors(Cloth).ToString();
    UI.Text(Line,Middle,Y+550,18,Teal,Inside-20);
    UI.Text(bSelling ? TEXT("산 값의 절반을 돌려드려요") : TEXT("진열은 아침 6시에 바뀌어요"),Middle,Y+575,14,Ink,Inside-20);
    const float Row=Y+PanelH-76;
    UI.Button(TEXT("TailorBack"),TEXT("돌아가기"),L+6,Row,132,46,Pale);
    UI.Button(TEXT("TailorLeave"),TEXT("F   마치기"),L+146,Row,132,46,Pale);
    const float X=L+290,W=304;
    if (!bSelling && !Cloth.IsNone() && Desk->IsOwned(Desk->Picked()))
    {
        if (Desk->IsWorn(Desk->Picked())) UI.Button(TEXT("TailorTrade"),TEXT("지금 입고 있어요"),X,Row,W,46,Mist);
        else UI.Button(TEXT("TailorWear"),TEXT("바로 갈아입기"),X,Row,W,46,Mint);
    }
    else
    {
        const auto* Own=Owned.FindByPredicate([&](const FTownOwnedCloth& Each){ return Each.Cloth==Cloth; });
        const FString Words=Cloth.IsNone() ? FString(TEXT("옷을 골라 주세요")) : State==E::Worn ? FString(TEXT("입고 있는 것은 팔 수 없어요")) :
            bSelling ? (Own ? Money(TownClothes::SalePrice(*Own)) : FString())+TEXT("에 팔기") : Money(TownClothes::Price(Cloth))+TEXT("에 사기");
        UI.Button(TEXT("TailorTrade"),Words,X,Row,W,46,State==E::Ok ? Teal : Mist);
    }
    const float Model=Beside(UI,*GetWorld());
    if (!Cloth.IsNone()) UI.Pill(TEXT("입어 본 모습"),Model,UI.Height-106,160,17);
}
