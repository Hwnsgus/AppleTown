// The stall and the workbench. Both panels read the bag live and send every click back by name.
#include "Player/UI/TownHUD.h"
#include "Business/Startup/TownBusinessSubsystem.h"
#include "Business/Startup/TownTrades.h"
#include "Core/Character/TownCharacterBase.h"
#include "Core/Crafting/TownCraftingSubsystem.h"
#include "Core/Crafting/TownRecipeBookComponent.h"
#include "Core/Inventory/TownInventoryComponent.h"
#include "Core/Trade/TownDealSubsystem.h"
#include "Core/Wallet/TownWalletComponent.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "Player/Crafting/TownCraftTable.h"
#include "Player/Shopping/TownShopVisit.h"
#include "Player/Visiting/TownServiceVisit.h"
#include "Player/UI/TownCanvas.h"
#include "Player/Working/TownCafeShift.h"
#include "Town/Shop/TownShopSubsystem.h"

namespace
{
using namespace TownUI;
constexpr float ShopW=920,ShopH=560;

FVector2f Panel(const FBagCanvas& UI,AHUD& Hud,UCanvas* Canvas)
{
    const float X=(UI.Width-ShopW)*.5f,Y=FMath::Max(112.f,(UI.Height-ShopH)*.5f);
    Hud.DrawRect(FLinearColor(.018f,.039f,.047f,.42f),0,0,Canvas->SizeX,Canvas->SizeY);
    UI.Box(X-3,Y+7,ShopW+6,ShopH+3,42,Ink);
    UI.Box(X,Y,ShopW,ShopH,40,Cream);
    UI.Button(TEXT("Leave"),TEXT("F   닫기"),X+ShopW-136,Y+26,108,42,Teal);
    return {X,Y};
}

void Purse(const FBagCanvas& UI,const ATownCharacterBase& User,float X,float Y)
{
    const auto* Wallet=User.FindComponentByClass<UTownWalletComponent>();
    if (Wallet) UI.Coins(UTownWalletComponent::Format(Wallet->Balance()).ToString(),X,Y,158);
}
}

bool ATownHUD::DrawVisit(ATownController* PC,ATownCharacterBase* User)
{
    const auto* Player=PC->GetLocalPlayer();
    if (Player->GetSubsystem<UTownServiceVisit>()->IsOpen()) DrawService(PC,User);
    else if (Player->GetSubsystem<UTownShopVisit>()->IsOpen()) DrawShop(PC,User);
    else if (Player->GetSubsystem<UTownShopVisit>()->IsBrowsing()) DrawStore(PC,User);
    else if (Player->GetSubsystem<UTownCraftTable>()->IsOpen()) DrawCraft(PC,User);
    else if (Player->GetSubsystem<UTownCafeShift>()->IsOpen()) DrawCafe(PC,User);
    else if (Player->GetSubsystem<UTownCafeShift>()->IsReading()) DrawCafeNotice(PC,User);
    else if (Player->GetSubsystem<UTownCafeShift>()->IsOrdering()) DrawCafeOrder(PC,User);
    else return DrawDesk(PC,User);
    return true;
}

void ATownHUD::DrawShop(ATownController* PC,ATownCharacterBase* User)
{
    FBagCanvas UI(*this,Canvas,PC);
    const auto At=Panel(UI,*this,Canvas);
    const float X=At.X,Y=At.Y;
    const auto* Visit=PC->GetLocalPlayer()->GetSubsystem<UTownShopVisit>();
    auto* Shop=GetWorld()->GetSubsystem<UTownShopSubsystem>();
    const auto* Bag=User->Inventory.Get();
    UI.Text(TEXT("사과 가판대"),X+122,Y+47,32,Ink);
    UI.Button(TEXT("ShopBuyTab"),TEXT("사기"),X+236,Y+26,96,42,Visit->IsSelling() ? Pale : Mint);
    UI.Button(TEXT("ShopSellTab"),TEXT("팔기"),X+340,Y+26,96,42,Visit->IsSelling() ? Mint : Pale);
    Purse(UI,*User,X+606,Y+28);

    if (Visit->IsSelling())
    {
        for (int32 I=0;I<Bag->Capacity;++I)
        {
            const float L=X+34+(I%5)*94,T=Y+96+(I/5)*94;
            const auto Slot=Bag->GetSlot(I);
            const auto* Spec=TownItems::Find(Slot.Item);
            const bool bSelected=Visit->Slot()==I,bHover=UI.Hover(L,T,86,86);
            const bool bKeep=Spec && Spec->SalePrice()<=0;
            UI.Box(L,T,86,86,24,bHover ? Honey : bSelected ? Teal : bKeep ? Mist : Pale);
            if (bHover || bSelected) UI.Box(L+4,T+4,78,78,21,bSelected ? Mint : Cream);
            UI.Hit(FName(TEXT("ShopSlot"),I+1),L,T,86,86);
            if (!Spec) continue;
            UI.Icon(BagIcon(Slot.Item),L+43,T+41,66);
            if (Spec->StackLimit==1) continue;
            UI.Box(L+50,T+57,32,24,12,Ink);
            UI.Text(FString::FromInt(Slot.Quantity),L+66,T+69,17,Cream);
        }
        UI.Box(X+524,Y+96,366,368,30,Pale);
        const auto Slot=Bag->GetSlot(Visit->Slot());
        const auto* Spec=TownItems::Find(Slot.Item);
        const float CX=X+707;
        if (!Spec) UI.Text(TEXT("팔 물건을 골라 보세요"),CX,Y+280,24,Ink);
        else
        {
            UI.Box(CX-66,Y+116,132,132,66,Cream);
            UI.Icon(BagIcon(Slot.Item),CX,Y+182,112);
            UI.Text(Spec->Name.ToString(),CX,Y+274,29,Ink);
            if (Spec->SalePrice()<=0) UI.Text(TEXT("소중한 물건이라 팔 수 없어요"),CX,Y+340,20,Teal,320);
            else
            {
                UI.Text(FString::Printf(TEXT("한 개에 %s"),*UTownWalletComponent::Format(Spec->SalePrice()).ToString()),CX,Y+312,20,Teal);
                UI.Button(TEXT("ShopSellOne"),TEXT("한 개 팔기"),X+552,Y+344,310,46,Teal);
                if (Slot.Quantity>1)
                    UI.Button(TEXT("ShopSellAll"),FString::Printf(TEXT("%d개 모두 팔기   %s"),Slot.Quantity,
                        *UTownWalletComponent::Format(Spec->SalePrice()*Slot.Quantity).ToString()),X+552,Y+402,310,42,Mint);
            }
        }
        UI.Text(TEXT("사과도, 물고기도, 직접 만든 가구도 팔 수 있어요."),X+ShopW*.5f,Y+514,19,Teal,820);
        return;
    }

    const auto& Offers=Shop->Offers(User);
    const auto* Asked=GetWorld()->GetSubsystem<UTownDealSubsystem>()->Asking();
    for (int32 I=0;I<Offers.Num();++I)
    {
        const auto& Offer=Offers[I];
        const auto* Spec=TownItems::Find(Offer.Item);
        const float L=X+30+(I%4)*218,T=Y+88+(I/4)*214,CX=L+103;
        const auto State=Shop->CheckBuy(User,I,Offer.Item);
        const bool bGone=State==ETownTradeResult::SoldOut || State==ETownTradeResult::Known;
        UI.Box(L,T,206,204,28,bGone ? Mist : Pale);
        UI.Box(CX-48,T+12,96,96,Offer.bRecipe ? 16 : 48,Offer.bRecipe ? Mint : Cream);
        UI.Icon(Icons.FindRef(Offer.Item),CX,T+60,Offer.bRecipe ? 70 : 88);
        if (Offer.bRecipe)
        {
            UI.Box(L+12,T+12,64,26,13,Teal);
            UI.Text(TEXT("제작법"),L+44,T+25,16,Cream);
        }
        else if (Offer.Quantity>1)
        {
            UI.Box(CX+22,T+82,44,26,13,Ink);
            UI.Text(FString::Printf(TEXT("×%d"),Offer.Quantity),CX+44,T+95,17,Cream);
        }
        UI.Text(Spec->Name.ToString(),CX,T+125,21,Ink,188);
        UI.Text(Offer.bRecipe ? FString(TEXT("재료를 놓는 모양을 배워요")) :
            Offer.Stock<=0 ? FString::Printf(TEXT("보유 %d"),Bag->Count(Offer.Item)) :
            FString::Printf(TEXT("%d번 더 살 수 있어요   ·   보유 %d"),Offer.Stock,Bag->Count(Offer.Item)),CX,T+147,15,Teal,190);
        if (bGone)
        {
            UI.Box(L+14,T+161,178,33,16,Cream);
            UI.Text(State==ETownTradeResult::Known ? TEXT("알고 있어요") : TEXT("다 팔렸어요"),CX,T+178,18,Teal);
        }
        else if (Asked && Asked->Item==Offer.Item)
        {
            UI.Box(L+14,T+161,178,33,16,Cream);
            UI.Text(TEXT("잠깐만요…"),CX,T+178,18,Teal);
        }
        else
        {
            const bool bPoor=State==ETownTradeResult::Poor;
            UI.Button(FName(TEXT("ShopOffer"),I+1),UTownWalletComponent::Format(Offer.Price).ToString()+(bPoor ? TEXT("") : TEXT("   사기")),
                L+14,T+161,178,33,bPoor ? Cream : Teal);
        }
    }
    UI.Text(TEXT("아침 6시마다 새 물건이 들어와요.   포근한 천과 작업대는 늘 있어요."),X+ShopW*.5f,Y+532,18,Teal,840);
}

void ATownHUD::DrawStore(ATownController* PC,ATownCharacterBase* User)
{
    FBagCanvas UI(*this,Canvas,PC);
    const auto At=Panel(UI,*this,Canvas);
    const float X=At.X,Y=At.Y;
    const auto* Shop=GetWorld()->GetSubsystem<UTownBusinessSubsystem>();
    const auto* Wallet=User->FindComponentByClass<UTownWalletComponent>();
    const auto* Asked=GetWorld()->GetSubsystem<UTownDealSubsystem>()->Asking();
    const auto& Seen=Shop->Seen();
    UI.Text(Shop->Sign().ToString(),X+180,Y+47,30,Ink,290);
    Purse(UI,*User,X+606,Y+28);
    if (!Seen.bOpen)
    {
        UI.Text(TEXT("지금은 장사를 쉬고 있어요"),X+ShopW*.5f,Y+270,30,Ink,800);
        UI.Text(TEXT("친구가 가게를 열면 다시 들러 보세요."),X+ShopW*.5f,Y+314,20,Teal,800);
        return;
    }
    UI.Text(FString::Printf(TEXT("남은 물건 %d개"),Seen.Left),X+470,Y+48,20,Teal,220);
    for (int32 I=0;I<Seen.Menu.Num();++I)
    {
        const auto* Good=TownTrades::FindGood(Seen.Trade,Seen.Menu[I]);
        if (!Good) continue;
        const float L=X+40+(I%3)*286,T=Y+92+(I/3)*214,CX=L+134;
        const bool bGone=Seen.Left<=0,bPoor=!Wallet || !Wallet->CanPay(Good->Price);
        UI.Box(L,T,268,202,28,bGone ? Mist : Pale);
        UI.Box(CX-50,T+12,100,100,50,Cream);
        UI.Icon(Icons.FindRef(Good->Icon),CX,T+62,90);
        UI.Text(Good->Name.ToString(),CX,T+132,22,Ink,244);
        if (bGone || Asked)
        {
            UI.Box(L+34,T+155,200,35,17,Cream);
            UI.Text(bGone ? TEXT("다 팔렸어요") : Asked->Item==Good->Id ? TEXT("잠깐만요…") : TEXT("·"),CX,T+172,18,Teal);
        }
        else UI.Button(FName(TEXT("GuestBuy"),I+1),UTownWalletComponent::Format(Good->Price).ToString()+(bPoor ? TEXT("") : TEXT("   사기")),
            L+34,T+155,200,35,bPoor ? Cream : Teal);
    }
    UI.Text(TEXT("산 물건은 그 자리에서 즐겨요. 낸 돈은 친구의 가게 금고로 들어가요."),X+ShopW*.5f,Y+532,18,Teal,840);
}

void ATownHUD::DrawCraft(ATownController* PC,ATownCharacterBase* User)
{
    FBagCanvas UI(*this,Canvas,PC);
    const auto At=Panel(UI,*this,Canvas);
    const float X=At.X,Y=At.Y;
    const auto* Table=PC->GetLocalPlayer()->GetSubsystem<UTownCraftTable>();
    const auto* Crafting=GetWorld()->GetSubsystem<UTownCraftingSubsystem>();
    const auto* Book=User->FindComponentByClass<UTownRecipeBookComponent>();
    if (!Book) return;
    UI.Text(TEXT("튼튼 작업대"),X+122,Y+47,32,Ink);
    UI.Text(TEXT("재료를 고르고 칸에 놓아 보세요"),X+428,Y+48,20,Teal,330);

    // Materials. Choosing one again puts it down.
    FString Tip;
    int32 Shown=0;
    const auto Items=TownItems::Catalog();
    for (int32 I=0;I<Items.Num();++I)
    {
        const auto& Spec=Items[I];
        const bool bUsed=TownRecipes::All().ContainsByPredicate([&](const FTownRecipe& R){ return MakeArrayView(R.Shape).Contains(Spec.Id); });
        if (!bUsed) continue;
        const float L=X+30+(Shown%2)*120,T=Y+92+(Shown/2)*136;
        ++Shown;
        const int32 Left=Table->Left(Spec.Id);
        const bool bHeld=Table->Held()==Spec.Id,bHover=UI.Hover(L,T,112,128);
        UI.Box(L,T,112,128,26,bHeld ? Teal : bHover ? Honey : Left>0 ? Pale : Mist);
        if (bHeld || bHover) UI.Box(L+4,T+4,104,120,23,bHeld ? Mint : Cream);
        UI.Icon(Icons.FindRef(Spec.Id),L+56,T+48,78);
        UI.Text(Spec.Name.ToString(),L+56,T+104,18,Ink,100);
        UI.Box(L+68,T+66,36,24,12,Left<0 ? Coral : Ink);
        UI.Text(FString::FromInt(FMath::Max(0,Left)),L+86,T+78,17,Cream,30);
        UI.Hit(FName(TEXT("CraftItem"),I+1),L,T,112,128);
        if (bHover) Tip=Spec.Description.ToString();
    }

    // Board.
    const float BX=X+302,BY=Y+92;
    UI.Box(BX-10,BY-8,324,324,34,Pale);
    for (int32 I=0;I<FTownRecipe::Cells;++I)
    {
        const float L=BX+(I%3)*102,T=BY+2+(I/3)*102;
        const FName Item=Table->Board()[I];
        const bool bHover=UI.Hover(L,T,100,100),bShort=!Item.IsNone() && Table->Left(Item)<0;
        UI.Box(L,T,100,100,24,bHover ? Honey : bShort ? Coral : Mist);
        UI.Box(L+4,T+4,92,92,21,Cream);
        if (!Item.IsNone()) UI.Icon(Icons.FindRef(Item),L+50,T+50,76);
        else if (bHover && !Table->Held().IsNone()) UI.Icon(Icons.FindRef(Table->Held()),L+50,T+50,46);
        UI.Hit(FName(TEXT("CraftCell"),I+1),L,T,100,100);
    }

    // Result.
    const auto* Recipe=TownRecipes::Match(Table->Board());
    const auto State=Crafting->Check(User,Table->Board());
    const bool bBusy=Crafting->IsWorking(User);
    const float RY=Y+418;
    UI.Box(BX-10,RY,324,112,30,Pale);
    UI.Box(BX+2,RY+12,88,88,24,Recipe ? Mint : Cream);
    if (Recipe)
    {
        UI.Icon(Icons.FindRef(Recipe->Result),BX+46,RY+56,76);
        if (Recipe->Yield>1)
        {
            UI.Box(BX+54,RY+74,38,24,12,Ink);
            UI.Text(FString::Printf(TEXT("×%d"),Recipe->Yield),BX+73,RY+86,16,Cream);
        }
    }
    else UI.Text(TEXT("?"),BX+46,RY+56,40,Teal);
    const FString Name=Recipe ? TownItems::Find(Recipe->Result)->Name.ToString() : FString(TEXT("무엇이 될까요?"));
    UI.Text(Name,BX+204,RY+26,22,Ink,200);
    if (bBusy || State==ETownCraftResult::Ok)
        UI.Button(TEXT("CraftMake"),bBusy ? TEXT("뚝딱뚝딱…") : TEXT("만들기"),BX+102,RY+50,142,46,bBusy ? Mint : Teal);
    else
    {
        UI.Box(BX+102,RY+50,142,46,22,Cream);
        UI.Text(State==ETownCraftResult::Missing ? TEXT("재료가 모자라요") : State==ETownCraftResult::NoSpace ? TEXT("가방이 꽉 찼어요") :
            TEXT("모양을 찾아요"),BX+173,RY+73,17,Teal,132);
    }
    UI.Button(TEXT("CraftClear"),TEXT("비우기"),BX+250,RY+50,58,46,Cream);

    // Recipe book. Unknown pages show nothing but their place.
    const auto Pages=TownRecipes::All();
    UI.Text(FString::Printf(TEXT("제작법   %d / %d"),Book->KnownCount(),Pages.Num()),X+766,Y+100,20,Ink);
    const int32 Start=Table->RecipePage()*Table->RecipesPerPage;
    for (int32 I=Start;I<FMath::Min(Pages.Num(),Start+Table->RecipesPerPage);++I)
    {
        const float L=X+649+((I-Start)%3)*83,T=Y+120+((I-Start)/3)*74;
        const bool bKnown=Book->Knows(Pages[I].Result),bHover=UI.Hover(L,T,70,69);
        UI.Box(L,T,70,69,20,bHover ? Honey : bKnown ? Mint : Pale);
        if (!bKnown) UI.Text(TEXT("?"),L+35,T+34,29,Teal);
        else
        {
            UI.Box(L+4,T+4,62,61,17,Cream);
            UI.Icon(Icons.FindRef(Pages[I].Result),L+35,T+34,55);
            UI.Hit(FName(TEXT("CraftRecipe"),I+1),L,T,70,69);
        }
        if (bHover) Tip=bKnown ? TownItems::Find(Pages[I].Result)->Name.ToString()+TEXT("   눌러서 모양대로 놓기") :
            FString(TEXT("직접 찾아내거나 가판대에서 배워요"));
    }
    UI.Button(TEXT("CraftPrev"),TEXT("이전"),X+647,Y+495,72,36,Mint);
    UI.Text(FString::Printf(TEXT("%d / %d"),Table->RecipePage()+1,Table->PageCount()),X+767,Y+513,19,Ink,77);
    UI.Button(TEXT("CraftNext"),TEXT("다음"),X+814,Y+495,72,36,Mint);
    if (Tip.IsEmpty()) return;
    const float TW=FMath::Clamp(Tip.Len()*15.f+40.f,150.f,420.f);
    UI.Pill(Tip,FMath::Clamp(UI.MX,TW*.5f+8,UI.Width-TW*.5f-8),FMath::Min(UI.MY+44,UI.Height-28),TW,17);
}
