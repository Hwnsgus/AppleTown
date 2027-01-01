#include "Player/UI/TownHUD.h"
#include "Core/Character/TownCharacterBase.h"
#include "Player/Catalog/TownCatalogView.h"
#include "Player/UI/TownCanvas.h"
#include "Player/UI/TownTray.h"
#include "Town/Housing/TownRoomSubsystem.h"
#include "Core/Inventory/TownInventoryComponent.h"
#include "Engine/World.h"
#include "Player/Decoration/TownDecorator.h"
#include "Player/Input/TownController.h"
#include "Town/Decoration/TownDecorationSubsystem.h"
#include "Town/Environment/TownGrid.h"

namespace
{
using namespace TownUI;
const FLinearColor Jade=FLinearColor::FromSRGBColor(FColor(44,227,172));

struct FEditCanvas : FBagCanvas
{
    using FBagCanvas::FBagCanvas;

    void Stroke(FVector2D A,FVector2D B,FLinearColor Color,float Weight) const
    {
        Hud.DrawLine(A.X*S,A.Y*S,B.X*S,B.Y*S,Color,Weight*S);
    }

    void Tri(FVector2D A,FVector2D B,FVector2D C,FLinearColor Color) const
    {
        FCanvasUVTri T{};
        T.V0_Pos=A*S;
        T.V1_Pos=B*S;
        T.V2_Pos=C*S;
        T.V0_Color=T.V1_Color=T.V2_Color=Color;
        Surface->K2_DrawTriangle(nullptr,{T});
    }

    void TurnIcon(FVector2D C) const
    {
        FVector2D Prev=C+FVector2D(0,16);
        for (int32 I=1;I<=25;++I)
        {
            const double A=UE_HALF_PI+I*.19;
            const auto P=C+FVector2D(FMath::Cos(A),FMath::Sin(A))*16.;
            Stroke(Prev,P,Teal,6);
            Prev=P;
        }
        Tri(C+FVector2D(6,-3),C+FVector2D(25,-4),C+FVector2D(16,10),Teal);
        Box(C.X-5,C.Y-5,10,10,5,Honey);
    }

    void PackIcon(FVector2D C) const
    {
        Box(C.X-20,C.Y-3,40,23,5,Ink);
        Box(C.X-16,C.Y-3,32,18,3,Mint);
        Stroke(C+FVector2D(0,-23),C+FVector2D(0,-4),Teal,6);
        Tri(C+FVector2D(-11,-12),C+FVector2D(11,-12),C+FVector2D(0,0),Teal);
        Box(C.X-7,C.Y+5,14,5,2,Teal);
    }

    void EraseIcon(FVector2D C) const
    {
        Box(C.X-20,C.Y+13,42,5,2,Teal);
        const FVector2D A=C+FVector2D(-16,2),B=C+FVector2D(4,-19);
        Stroke(A,B,Coral,20);
        Stroke(A,C+FVector2D(-9,-5),Cream,18);
        Box(C.X+10,C.Y+5,7,5,2,Teal);
    }
};

void Guide(const FEditCanvas& UI,ATownController& PC,const UTownDecorator& Mode,const ATownGrid& Grid)
{
    if (!Mode.HasTarget()) return;
    const auto Piece=Mode.Target();
    const auto Size=Piece.Size().ComponentMax(FIntPoint(1,1));
    const FVector Origin=Grid.CellCenter(Piece.Cell);
    auto Screen=[&](double X,double Y)
    {
        FVector2D Out=FVector2D::ZeroVector;
        const FVector Point=Origin+FVector(.5-Y,X-.5,.04)*Grid.TileCm;
        PC.ProjectWorldLocationToScreen(Mode.OnScreenGround(Point),Out);
        return Out/UI.S;
    };
    // Only the active footprint stays visible through a tree canopy.
    const bool Ok=Mode.Validity()==ETownEditResult::Ok;
    const bool Empty=Mode.Validity()==ETownEditResult::Empty;
    const auto Tint=Empty ? Cream : Ok ? (Mode.Brush()==ETownBrush::Collect ? Honey : Jade) : Coral;
    const FVector2D V[]={Screen(0,0),Screen(Size.X,0),Screen(Size.X,Size.Y),Screen(0,Size.Y)};
    for (int32 I=0;I<4;++I) UI.Stroke(V[I],V[(I+1)%4],Ink,6);
    for (int32 I=0;I<4;++I) UI.Stroke(V[I],V[(I+1)%4],Tint,3.7f);
    if (!Ok && !Empty)
    {
        UI.Stroke(V[0],V[2],Coral,3);
        UI.Stroke(V[1],V[3],Coral,3);
    }
    else if (!Piece.Item.IsNone())
    {
        const int32 I=(2+Piece.Turns)%4;
        const auto A=V[I],B=V[(I+1)%4],Mid=(A+B)*.5;
        const auto Across=(B-A).GetSafeNormal();
        const FVector2D Down(Across.Y,-Across.X);
        UI.Tri(Mid+Across*10+Down*5,Mid-Across*10+Down*5,Mid+Down*16,Ink);
        UI.Tri(Mid+Across*7+Down*6,Mid-Across*7+Down*6,Mid+Down*13,Honey);
    }
}
}

void ATownHUD::DrawDecoration(ATownController* PC,UTownInventoryComponent* Bag)
{
    using namespace TownUI;
    FEditCanvas UI(*this,Canvas,PC);
    const auto* Mode=PC->Decorator();
    const auto* Layout=GetWorld()->GetSubsystem<UTownDecorationSubsystem>();
    const auto* Grid=Layout->ActiveGrid();
    const bool bRoom=Layout->IsIndoors();
    if (!Grid) return;
    const float W=UI.Width,H=UI.Height,CX=W*.5f;
    const bool bPlacing=Mode->Brush()==ETownBrush::Furnish;
    const bool bPaving=Mode->Brush()==ETownBrush::Pave;
    Guide(UI,*PC,*Mode,*Grid);

    const float Header=bRoom ? 304.f : 248.f;
    const FString Title=bRoom ? GetWorld()->GetSubsystem<UTownRoomSubsystem>()->RoomName().ToString()+TEXT(" 꾸미기")
        : TEXT("섬 꾸미기");
    UI.Box(26,26,Header,54,27,Ink);
    for (int32 I=0;I<4;++I) UI.Box(44+14*(I%2),40+14*(I/2),11,11,3,I==1 ? Honey : Mint);
    UI.Text(Title,Header*.5f+3,53,24,Cream,Header-148);
    UI.Box(Header-65,35,81,36,18,Mint);
    FString Position=FString::Printf(TEXT("%d × %d"),Grid->Editable.X,Grid->Editable.Y);
    if (Mode->HasTarget() && Grid->IsInEditableBounds(Mode->Target().Cell,{1,1}))
    {
        const auto P=Mode->Target().Cell-Grid->EditableStart()+FIntPoint(1,1);
        Position=FString::Printf(TEXT("%02d , %02d"),P.X,P.Y);
    }
    UI.Text(Position,Header-25,53,19,Ink,73);
    UI.Hit(TEXT("DecorationTitle"),26,26,Header,54);
    UI.Button(TEXT("CenterView"),bRoom && Grid->Dimensions.GetMax()<=UTownDecorator::LargeRoom ? TEXT("방 전체") : TEXT("내 위치"),W-375,28,109,46,Cream);
    UI.Button(TEXT("Bag"),TEXT("I   가방"),W-256,28,105,46,Cream);
    UI.Button(TEXT("Decorate"),TEXT("B   완료"),W-141,28,115,46,Teal);

    FText Notice=Mode->Notification();
    bool bWarning=Mode->IsError();
    if (Notice.IsEmpty() && Mode->HasTarget() && Mode->Validity()!=ETownEditResult::Ok &&
        Mode->Validity()!=ETownEditResult::Empty)
    {
        Notice=TownDecoration::Explain(Mode->Validity());
        bWarning=true;
    }
    if (!Notice.IsEmpty())
    {
        UI.Box(CX-198,30,396,46,23,Cream);
        UI.Text(Notice.ToString(),CX,53,20,bWarning ? Coral : Teal,370);
        if (!Mode->Notification().IsEmpty()) UI.Hit(TEXT("DecorationNotice"),CX-198,30,396,46);
    }

    const FFurnitureTray Tray(CX,H,bRoom);
    const float L=Tray.Left,T=Tray.Top,Width=Tray.Width;
    UI.Box(L-2,T+5,Width+4,110,31,Ink);
    UI.Box(L,T,Width,110,30,Cream);
    UI.Box(Tray.X(Tray.Furniture)-11,T+19,2,72,1,Pale);
    if (Tray.Paths) UI.Box(Tray.X(Tray.Furniture+Tray.Paths)-11,T+19,2,72,1,Pale);

    int32 Index=0;
    auto Tile=[&](FName Button,FName Icon,const FString& Text,bool Active,int32 Count=-1,int32 Kept=0)
    {
        const float X=Tray.X(Index++),Y=T+11,BW=Tray.ButtonWidth();
        const bool Hover=UI.Hover(X,Y,BW,88);
        UI.Box(X,Y,BW,88,19,Active ? Teal : Hover ? Honey : Pale);
        UI.Box(X+3,Y+3,BW-6,82,16,Active ? Mint : Hover ? Cream : Pale);
        const float MX=X+BW*.5f,MY=Y+32;
        if (!Icon.IsNone()) UI.Icon(Icons.FindRef(Icon),MX,MY,56);
        else if (Button==TEXT("RotateFurniture")) UI.TurnIcon({MX,MY});
        else if (Button==TEXT("StoreFurniture")) UI.PackIcon({MX,MY});
        else UI.EraseIcon({MX,MY});
        if (Count>0 || (!Count && !Kept))
        {
            UI.Box(X+BW-31,Y+36,26,22,11,Count==0 ? Coral : Ink);
            UI.Text(FString::FromInt(Count),X+BW-18,Y+47,16,Cream,23);
        }
        if (Kept>0)
        {
            UI.Box(X+5,Y+36,26,22,11,Teal);
            UI.Text(FString::FromInt(Kept),X+18,Y+47,16,Cream,23);
        }
        UI.Text(Text,MX,Y+70,17,Ink,BW-5);
        UI.Hit(Button,X,Y,BW,88);
    };
    const auto Specs=TownItems::Catalog();
    const auto* Holder=PC->GetPawn<ATownCharacterBase>();
    const auto Owned=Mode->Tray();
    const int32 First=Mode->TrayPage()*Tray.PerPage;
    for (int32 I=First;I<FMath::Min(Owned.Num(),First+Tray.PerPage);++I)
    {
        const auto* Spec=TownItems::Find(Owned[I]);
        Tile(FName(TEXT("BuildItem"),int32(Spec-Specs.GetData())+1),Spec->Id,Spec->Name.ToString(),bPlacing && Mode->Item()==Spec->Id,
            Bag->Count(Spec->Id),Layout->Stored(Holder,Spec->Id));
    }
    if (Owned.IsEmpty())
        UI.Text(!Mode->HasShelf() && bRoom ? TEXT("가방에 가구가 없어요. 친구 섬에는 내 가방의 가구만 놓을 수 있어요.") : bRoom ? TEXT("놓을 가구가 없어요. 가판대에서 사거나 작업대에서 만들어 보세요.") : TEXT("가방에 가구가 없어요. 집 창고에서 꺼내 오거나 새로 구해 보세요."),
            (Tray.X(0)+Tray.MoreX())*.5f,T+55,20,Teal,600);
    Index=Tray.Furniture;
    if (Mode->TrayPages()>1)
    {
        const float X=Tray.MoreX(),Y=T+11;
        const bool Hover=UI.Hover(X,Y,Tray.MoreWidth,88);
        UI.Box(X,Y,Tray.MoreWidth,88,18,Hover ? Honey : Mint);
        UI.Tri({X+14,Y+22},{X+28,Y+34},{X+14,Y+46},Teal);
        UI.Text(FString::Printf(TEXT("%d/%d"),Mode->TrayPage()+1,Mode->TrayPages()),X+Tray.MoreWidth*.5f,Y+67,16,Ink);
        UI.Hit(TEXT("MoreFurniture"),X,Y,Tray.MoreWidth,88);
    }
    if (!bRoom)
    {
        for (auto Type : {ETownPath::Earth,ETownPath::Stone,ETownPath::Deck,ETownPath::Grass})
            Tile(FName(TEXT("BuildPath"),int32(Type)+1),TownDecoration::PathArt(Type),
                TownDecoration::PathName(Type).ToString(),bPaving && Mode->Material()==Type);
    }
    Tile(TEXT("RotateFurniture"),NAME_None,TEXT("가구 회전"),Mode->Brush()==ETownBrush::Turn);
    Tile(TEXT("StoreFurniture"),NAME_None,TEXT("가구 회수"),Mode->Brush()==ETownBrush::Collect);
    AddHitBox({L*UI.S,T*UI.S},{Width*UI.S,110*UI.S},TEXT("Tray"),true,-1);

    const float GuideY=T-57;
    UI.Box(L,GuideY,Width,46,23,Ink);
    UI.Button(TEXT("Catalog"),TEXT("G   도감"),L+6,GuideY+5,136,36,Mint);
    if (PC->CatalogView()->CanClaim(PC)) UI.Button(TEXT("CatalogGifts"),TEXT("이사 선물 받기"),L+Width-170,GuideY-54,170,42,Honey);
    if (Mode->HasShelf())
    {
        // The numbers on the tiles use the same two colours.
        const TCHAR* Names[]={TEXT("전체"),TEXT("가방"),TEXT("창고")};
        const FLinearColor Dots[]={Honey,Ink,Teal};
        for (int32 I=0;I<3;++I)
        {
            const float X=L+I*98,Y=GuideY-44;
            const bool bOn=Mode->TraySource()==I;
            UI.Box(X,Y,92,36,18,UI.Hover(X,Y,92,36) ? Honey : bOn ? Mint : Cream);
            UI.Box(X+14,Y+11,14,14,7,Dots[I]);
            UI.Text(Names[I],X+55,Y+18,18,Ink);
            UI.Hit(FName(TEXT("TraySource"),I+1),X,Y,92,36);
        }
    }
    const auto Note=PC->CatalogView()->Notice();
    if (!Note.IsEmpty()) UI.Pill(Note,CX,GuideY-34,360,19);
    UI.Text(TEXT("WASD 이동  ·  휠 줌"),L+231,GuideY+23,18,Mint,156);
    UI.Box(L+326,GuideY+11,1,24,0,Teal);

    FString Label,Help;
    if (bPlacing)
    {
        const auto* Spec=TownItems::Find(Mode->Item());
        const auto Size=FTownFurnishing{Mode->Item(),{},Mode->Rotation()}.Size();
        Label=FString::Printf(TEXT("%s   %d × %d"),*Spec->Name.ToString(),Size.X,Size.Y);
        Help=TEXT("클릭   배치     ·     우클릭   회수");
        UI.Button(TEXT("TurnPreview"),TEXT("R   90° 돌리기"),L+Width-162,GuideY+5,155,36,Honey);
    }
    else if (bPaving)
    {
        Label=TownDecoration::PathName(Mode->Material()).ToString();
        Help=Mode->Material()==ETownPath::Grass ? TEXT("지울 길을 클릭하거나 드래그하세요")
            : TEXT("클릭 · 드래그   길 깔기     /     우클릭   길 지우기");
    }
    else
    {
        Label=Mode->Brush()==ETownBrush::Turn ? TEXT("가구 회전") : TEXT("가구 회수");
        if (Mode->HasTarget())
            if (const auto* Spec=TownItems::Find(Mode->Target().Item)) Label=Spec->Name.ToString();
        Help=Mode->Brush()==ETownBrush::Turn ? TEXT("클릭 또는 R   표시대로 회전     ·     우클릭   회수")
            : TEXT("클릭 또는 X   가방에 담기     ·     R   90° 돌리기");
    }
    UI.Text(Label,L+434,GuideY+23,20,Honey,188);
    const float HelpWidth=Width-(bPlacing ? 726 : 561);
    UI.Text(Help,L+544+HelpWidth*.5f,GuideY+23,19,Cream,HelpWidth);
    AddHitBox({L*UI.S,GuideY*UI.S},{Width*UI.S,46*UI.S},TEXT("DecorationGuide"),true,-1);
}
