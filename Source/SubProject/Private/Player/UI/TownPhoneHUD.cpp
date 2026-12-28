// The phone's home screen and its storage app.
#include "Player/UI/TownHUD.h"
#include "Core/Character/TownCharacterBase.h"
#include "Core/Inventory/TownInventoryComponent.h"
#include "Core/Inventory/TownStorageComponent.h"
#include "Core/Time/TownClockSubsystem.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "Player/Phone/TownPhoneView.h"
#include "Player/UI/TownCanvas.h"
#include "Town/Housing/TownStorageSubsystem.h"
#include "Town/Save/TownOrchardSave.h"

namespace TownPhoneUI
{
using namespace TownUI;
const FLinearColor Case=FLinearColor::FromSRGBColor(FColor(250,246,228));
const FLinearColor Hush=FLinearColor::FromSRGBColor(FColor(188,180,156));
const FLinearColor Bark=FLinearColor::FromSRGBColor(FColor(92,75,58));

FName KindButton(FName Item)
{
    return FName(TEXT("PhoneKind"),int32(TownItems::Find(Item)-TownItems::Catalog().GetData())+1);
}
}

void ATownHUD::DrawPhoneKey(ATownController* PC,float X,float Y)
{
    using namespace TownPhoneUI;
    FBagCanvas UI(*this,Canvas,PC);
    // A single small phone replaces the row of buttons.
    const bool bHover=UI.Hover(X,Y,50,64);
    UI.Box(X-2,Y+3,54,65,17,Ink);
    UI.Box(X,Y,50,64,16,bHover ? Honey : Case);
    for (int32 I=0;I<4;++I)
    {
        const FLinearColor Tint[]={Teal,Honey,Coral,Mint};
        UI.Box(X+10+16*(I%2),Y+10+16*(I/2),14,14,5,bHover && I==1 ? Cream : Tint[I]);
    }
    UI.Text(TEXT("P"),X+25,Y+52,18,Ink);
    if (GetWorld()->GetSubsystem<UTownOrchardSaveSubsystem>()->PendingGifts()>0) UI.Box(X+41,Y-5,15,15,7,Coral);
    UI.Hit(TEXT("Phone"),X,Y,50,64);
}

void ATownHUD::DrawPhone(ATownController* PC,ATownCharacterBase* User)
{
    using namespace TownPhoneUI;
    const auto* View=PC->GetLocalPlayer()->GetSubsystem<UTownPhoneView>();
    if (View->Page()==ETownPhonePage::Storage) { DrawStorage(PC,User); return; }
    FBagCanvas UI(*this,Canvas,PC);
    DrawRect(FLinearColor(.018f,.039f,.067f,.38f),0,0,Canvas->SizeX,Canvas->SizeY);
    const auto Apps=View->Apps();
    constexpr float Tile=92,Step=108,W=372;
    const int32 Rows=FMath::Max(3,FMath::DivideAndRoundUp(Apps.Num(),3));
    const float H=100+Rows*Step+78;
    const float X=(UI.Width-W)*.5f,Y=(UI.Height-H)*.5f;
    UI.Box(X-3,Y+6,W+6,H+2,68,Ink);
    UI.Box(X,Y,W,H,66,Case);
    UI.Text(GetWorld()->GetSubsystem<UTownClockSubsystem>()->Label().ToString(),X+W*.5f,Y+34,18,Hush,200);
    for (int32 I=0;I<3;++I) UI.Box(X+58+I*8,Y+38-I*4,5,5+I*4,2,Hush);
    UI.Box(X+W-78,Y+27,22,13,4,Hush);
    UI.Box(X+W-55,Y+31,3,5,1,Hush);

    FString Title=TEXT("내 폰");
    for (int32 I=0;I<Apps.Num();++I)
    {
        const auto App=Apps[I];
        const float CX=X+W*.5f+(I%3-1)*Step,CY=Y+90+Step*(I/3)+Tile*.5f;
        const bool bHover=UI.Hover(CX-Tile*.5f,CY-Tile*.5f,Tile,Tile);
        if (bHover) Title=View->AppName(App);
        UI.Icon(Icons.FindRef(View->AppArt(App)),CX,CY,bHover ? Tile+13 : Tile);
        if (!View->CanLaunch(App)) UI.Box(CX-Tile*.5f+2,CY-Tile*.5f+2,Tile-4,Tile-4,27,FLinearColor(Case.R,Case.G,Case.B,.62f));
        if (App==ETownPhoneApp::Gifts)
        {
            UI.Box(CX+24,CY-49,28,28,14,Coral);
            UI.Text(FString::FromInt(GetWorld()->GetSubsystem<UTownOrchardSaveSubsystem>()->PendingGifts()),CX+38,CY-35,18,Cream);
        }
        UI.Hit(FName(TEXT("PhoneApp"),int32(App)+1),CX-Tile*.5f,CY-Tile*.5f,Tile,Tile);
    }
    UI.Text(Title,X+W*.5f,Y+66,25,Bark,280);
    // One page of apps so far.
    UI.Box(X+W*.5f-5,Y+H-76,10,10,5,Bark);
    UI.Button(TEXT("PhoneClose"),TEXT("P   닫기"),X+W*.5f-54,Y+H-54,108,36,Pale);
    const auto Note=View->Notice();
    if (!Note.IsEmpty()) UI.Pill(Note,X+W*.5f,Y+H+44,FMath::Max(300.f,Note.Len()*18.f+50),19);
}

void ATownHUD::DrawStorage(ATownController* PC,ATownCharacterBase* User)
{
    using namespace TownPhoneUI;
    FBagCanvas UI(*this,Canvas,PC);
    const auto* View=PC->GetLocalPlayer()->GetSubsystem<UTownPhoneView>();
    const auto* Bag=User->Inventory.Get();
    const auto* Storage=User->FindComponentByClass<UTownStorageComponent>();
    if (!Storage) return;
    const bool bHome=GetWorld()->GetSubsystem<UTownStorageSubsystem>()->IsHome();
    constexpr float W=1060,H=620,Cell=84;
    const float X=(UI.Width-W)*.5f,Y=(UI.Height-H)*.5f;
    DrawRect(FLinearColor(.018f,.039f,.067f,.46f),0,0,Canvas->SizeX,Canvas->SizeY);
    UI.Box(X-3,Y+6,W+6,H+2,44,Ink);
    UI.Box(X,Y,W,H,42,Cream);
    UI.Icon(Icons.FindRef(View->AppArt(ETownPhoneApp::Storage)),X+58,Y+46,54);
    UI.Text(TEXT("창고"),X+130,Y+46,33,Ink);
    UI.Text(bHome ? TEXT("한 번 누르면 고르고, 한 번 더 누르면 묶음째 옮겨요") : TEXT("넣고 꺼내기는 우리 집에서 할 수 있어요"),
        X+430,Y+47,19,bHome ? Teal : Coral,460);
    UI.Button(TEXT("PhoneBack"),TEXT("이전"),X+W-246,Y+24,96,42,Pale);
    UI.Button(TEXT("PhoneClose"),TEXT("P   닫기"),X+W-140,Y+24,112,42,Teal);

    const auto Tile=[&](float L,float T,FName Item,int32 Quantity,bool bChosen,FName Button)
    {
        const bool bHover=UI.Hover(L,T,Cell-8,Cell-8);
        UI.Box(L,T,Cell-8,Cell-8,22,bHover ? Honey : bChosen ? Teal : Pale);
        if (bHover || bChosen) UI.Box(L+4,T+4,Cell-16,Cell-16,19,bChosen ? Mint : Cream);
        UI.Hit(Button,L,T,Cell-8,Cell-8);
        if (Item.IsNone()) return;
        UI.Icon(Icons.FindRef(Item),L+38,T+36,59);
        if (Quantity<=1) return;
        const float Wide=Quantity>99 ? 40.f : 32.f;
        UI.Box(L+72-Wide,T+50,Wide,23,11,Ink);
        UI.Text(FString::FromInt(Quantity),L+72-Wide*.5f,T+62,16,Cream);
    };

    const float BX=X+34,SX=X+520,Top=Y+134;
    UI.Text(TEXT("가방"),BX+30,Y+110,23,Ink);
    UI.Text(FString::Printf(TEXT("%d / %d"),Bag->OccupiedSlots(),Bag->Capacity),BX+100,Y+111,18,Teal);
    for (int32 I=0;I<Bag->Capacity;++I)
    {
        const auto Slot=Bag->GetSlot(I);
        Tile(BX+(I%5)*Cell,Top+(I/5)*Cell,Slot.Item,Slot.Quantity,View->BagSlot()==I,FName(TEXT("PhoneSlot"),I+1));
    }

    UI.Text(TEXT("창고"),SX+30,Y+110,23,Ink);
    UI.Text(FString::Printf(TEXT("%d / %d"),Storage->Total(),Storage->Capacity),SX+108,Y+111,18,Teal);
    const TCHAR* Names[]={TEXT("전체"),TEXT("가구"),TEXT("수집품")};
    for (int32 I=0;I<3;++I)
        UI.Button(FName(TEXT("PhoneFilter"),I+1),Names[I],SX+238+I*86,Y+92,80,34,int32(View->Filter())==I ? Mint : Pale);
    const auto Kinds=View->Kinds();
    const int32 First=View->ShelfPage()*View->PerPage;
    for (int32 I=0;I<View->PerPage;++I)
    {
        const float L=SX+(I%6)*Cell,T=Top+(I/6)*Cell;
        if (Kinds.IsValidIndex(First+I))
        {
            const FName Item=Kinds[First+I];
            Tile(L,T,Item,Storage->Count(Item),View->Kept()==Item,KindButton(Item));
        }
        else UI.Box(L,T,Cell-8,Cell-8,22,FLinearColor(Pale.R,Pale.G,Pale.B,.55f));
    }
    if (Kinds.IsEmpty()) UI.Text(TEXT("아직 넣어 둔 물건이 없어요"),SX+248,Top+164,22,Teal);

    const float Row=Top+4*Cell+4;
    if (bHome) UI.Button(TEXT("PhoneTidy"),TEXT("가방의 가구 모두 넣기"),BX+96,Row,220,38,Mint);
    if (View->ShelfPages()>1)
    {
        UI.Button(TEXT("PhonePrev"),TEXT("이전"),SX+136,Row,78,38,Pale);
        UI.Text(FString::Printf(TEXT("%d / %d"),View->ShelfPage()+1,View->ShelfPages()),SX+250,Row+19,20,Ink);
        UI.Button(TEXT("PhoneNext"),TEXT("다음"),SX+286,Row,78,38,Pale);
    }

    // What is chosen, and where it can go.
    const float SY=Row+52;
    UI.Box(X+28,SY,W-56,76,30,Pale);
    const bool bOut=!View->Kept().IsNone();
    const auto Slot=Bag->GetSlot(View->BagSlot());
    const FName Item=bOut ? View->Kept() : Slot.Item;
    const auto Note=View->Notice();
    if (!Note.IsEmpty()) UI.Pill(Note,UI.Width*.5f,Y-10,FMath::Max(320.f,Note.Len()*18.f+50),19);
    const auto* Spec=TownItems::Find(Item);
    if (!Spec)
    {
        UI.Text(TEXT("집 안을 꾸밀 때는 창고의 가구도 바로 꺼내 쓸 수 있어요. 팔 물건은 가방에 담아 가세요."),X+W*.5f,SY+38,19,Teal,920);
        return;
    }
    UI.Icon(Icons.FindRef(Item),X+76,SY+38,62);
    UI.Text(Spec->Name.ToString(),X+212,SY+25,23,Ink,200);
    UI.Text(FString::Printf(TEXT("가방 %d  ·  창고 %d"),Bag->Count(Item),Storage->Count(Item)),X+212,SY+53,17,Teal,200);
    if (!bHome) UI.Text(TEXT("집에 가면 옮길 수 있어요"),X+700,SY+38,20,Teal);
    else if (!UTownStorageComponent::Accepts(Item)) UI.Text(TEXT("늘 가지고 다니는 물건이에요"),X+700,SY+38,20,Teal);
    else
    {
        const int32 Many=bOut ? FMath::Min(Storage->Count(Item),Spec->StackLimit) : Slot.Quantity;
        UI.Button(TEXT("PhoneMoveOne"),bOut ? TEXT("한 개 꺼내기") : TEXT("한 개 넣기"),X+494,SY+16,220,44,Many>1 ? Cream : Teal);
        if (Many>1) UI.Button(TEXT("PhoneMoveAll"),FString::FromInt(Many)+(bOut ? TEXT("개 꺼내기") : TEXT("개 모두 넣기")),X+728,SY+16,276,44,Teal);
    }
}