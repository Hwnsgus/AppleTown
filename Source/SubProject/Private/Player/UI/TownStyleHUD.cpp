// The page for choosing one's own look. Every tile and every color on it is a line of TownStyles::Options().
#include "Player/UI/TownHUD.h"
#include "Core/Audio/TownFeedback.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"
#include "Player/Customization/TownStyleCatalog.h"
#include "Player/Customization/TownStyleDesk.h"
#include "Player/UI/TownCanvas.h"

namespace TownStyleUI
{
using namespace TownUI;
// The name of the color beside each row.
FString RowName(ETownStyleKind Kind)
{
    switch (Kind)
    {
    case ETownStyleKind::Skin: return TEXT("피부색");
    case ETownStyleKind::TopColor: return TEXT("윗옷 색");
    case ETownStyleKind::BottomColor: return TEXT("아래옷 색");
    default: return TEXT("색");
    }
}

void Lock(const FBagCanvas& UI,float CX,float CY,float Size)
{
    UI.Box(CX-Size*.36f,CY-Size*.62f,Size*.72f,Size*.9f,Size*.34f,Ink);
    UI.Box(CX-Size*.2f,CY-Size*.44f,Size*.4f,Size*.5f,Size*.18f,Pale);
    UI.Box(CX-Size*.5f,CY-Size*.12f,Size,Size*.72f,Size*.16f,Ink);
    UI.Box(CX-Size*.09f,CY+Size*.08f,Size*.18f,Size*.3f,Size*.08f,Honey);
}
}

void ATownHUD::DrawStyling(ATownController* PC)
{
    using namespace TownStyleUI;
    FBagCanvas UI(*this,Canvas,PC);
    const auto* Desk=PC->StyleDesk();
    const auto List=TownStyles::Options();
    const auto& Tab=Desk->Tab();
    constexpr float W=UTownStyleDesk::Panel-20,H=676,In=600;
    const float X=UI.Width-W-14,Y=(UI.Height-H)*.5f,L=X+10;
    UI.Box(X-3,Y+5,W+6,H+2,40,Ink);
    UI.Box(X,Y,W,H,38,Cream);
    UI.Text(Desk->IsFirst() ? TEXT("어떤 모습으로 지낼까요?") : TEXT("내 모습"),L+(Desk->IsFirst() ? 156 : 72),Y+38,Desk->IsFirst() ? 27 : 31,Ink,300);
    UI.Button(TEXT("StyleRandom"),TEXT("무작위"),L+In-250,Y+19,108,38,Pale);
    UI.Button(TEXT("StylePlain"),TEXT("처음 모습으로"),L+In-136,Y+19,136,38,Pale);

    const auto Arrow=[&UI](FName Name,const TCHAR* Sign,float AX,float AY,float Size,const FLinearColor& Back)
    {
        UI.Button(Name,FString(),AX,AY,Size,Size,Back);
        UI.Text(Sign,AX+Size*.5f,AY+Size*.44f,Size*.95f,Ink);
    };
    const auto Tabs=UTownStyleDesk::Tabs();
    const float Wide=In/Tabs.Num();
    for (int32 I=0;I<Tabs.Num();++I)
        UI.Button(FName(TEXT("StyleTab"),I+1),Tabs[I].Name.ToString(),L+I*Wide,Y+72,Wide-5,38,I==Desk->TabIndex() ? Teal : Pale);

    // The shapes. A tile is the character with only this one thing changed.
    constexpr float TileW=145,TileH=103,StepX=151.6f,StepY=109;
    const float Top=Y+122;
    const auto Shown=Desk->Shown(Tab.Shape);
    for (int32 I=0;I<Shown.Num();++I)
    {
        const int32 Line=Shown[I];
        const auto& Option=List[Line];
        const float TX=L+(I%4)*StepX,TY=Top+(I/4)*StepY;
        const bool bWorn=Desk->IsWorn(Option),bLocked=Desk->IsLocked(Option),bHover=UI.Hover(TX,TY,TileW,TileH);
        UI.Box(TX,TY,TileW,TileH,18,bWorn ? Teal : bHover ? Honey : Pale);
        UI.Box(TX+4,TY+4,TileW-8,TileH-8,15,bLocked ? Mist : Cream);
        if (auto* Picture=Desk->Picture(Line))
        {
            FCanvasTileItem Item(FVector2D((TX+9)*UI.S,(TY+8)*UI.S),Picture->GetResource(),FVector2D((TileW-18)*UI.S,64*UI.S),
                bLocked ? FLinearColor(.34f,.36f,.36f) : FLinearColor::White);
            Item.BlendMode=SE_BLEND_Opaque;
            Canvas->DrawItem(Item);
        }
        if (bLocked)
        {
            Lock(UI,TX+TileW*.5f,TY+36,30);
            UI.Text(Option.Name.ToString(),TX+TileW*.5f,TY+79,14,Ink,TileW-14);
            UI.Text(TEXT("옷가게에서 살 수 있어요"),TX+TileW*.5f,TY+93,12,Coral,TileW-10);
        }
        else UI.Text(Option.Name.ToString(),TX+TileW*.5f,TY+85,16,bWorn ? Teal : Ink,TileW-14);
        if (bWorn)
        {
            UI.Box(TX+TileW-45,TY-2,48,22,11,Teal);
            UI.Text(TEXT("지금"),TX+TileW-21,TY+9,14,Cream,40);
        }
        UI.Hit(FName(TEXT("StylePick"),Line+1),TX,TY,TileW,TileH);
    }
    const auto Turner=[&](ETownStyleKind Kind,float PX,float PY,float NX,float Size)
    {
        Arrow(FName(TEXT("StylePrev"),int32(Kind)+1),TEXT("‹"),PX,PY,Size,Pale);
        Arrow(FName(TEXT("StyleNext"),int32(Kind)+1),TEXT("›"),NX,PY,Size,Pale);
    };
    if (Desk->Sheets(Tab.Shape)>1)
    {
        const float Middle=L+In*.5f;
        Turner(Tab.Shape,Middle-84,Top+3*StepY+1,Middle+48,36);
        UI.Text(FString::Printf(TEXT("%d / %d"),Desk->Sheet(Tab.Shape)+1,Desk->Sheets(Tab.Shape)),Middle,Top+3*StepY+19,18,Ink,90);
    }

    float Row=Y+492;
    for (const auto Kind : Tab.Colors)
    {
        const auto Colors=Desk->Shown(Kind);
        UI.Text(RowName(Kind),L+38,Row+21,16,Ink,74);
        const bool bPages=Desk->Sheets(Kind)>1;
        if (bPages) Turner(Kind,L+80,Row+6,L+In-30,30);
        for (int32 I=0;I<Colors.Num();++I)
        {
            const int32 Line=Colors[I];
            const auto& Option=List[Line];
            const float CX=L+116+I*45,CY=Row+1;
            const bool bHover=UI.Hover(CX,CY,41,41);
            UI.Box(CX,CY,41,41,20,Desk->IsWorn(Option) ? Teal : bHover ? Honey : Mist);
            UI.Box(CX+3.5f,CY+3.5f,34,34,17,Cream);
            UI.Box(CX+6,CY+6,29,29,14,FLinearColor(Option.Color));
            if (Desk->IsLocked(Option)) Lock(UI,CX+20.5f,CY+20,17);
            UI.Hit(FName(TEXT("StylePick"),Line+1),CX,CY,41,41);
        }
        Row+=48;
    }
    // What a circle is called, or what is worn while the pointer is elsewhere.
    FString Words;
    for (const auto Kind : Tab.Colors)
    {
        const auto Colors=Desk->Shown(Kind);
        const FTownStyleOption* Named=&TownStyles::Worn(Desk->Draft(),Kind);
        for (int32 I=0;I<Colors.Num();++I) if (UI.Hover(L+116+I*45,Y+493+48*Tab.Colors.IndexOfByKey(Kind),41,41)) Named=&List[Colors[I]];
        Words+=(Words.IsEmpty() ? TEXT("") : TEXT("   ·   "))+Named->Name.ToString()+(Desk->IsLocked(*Named) ? TEXT(" (옷가게에서 살 수 있어요)") : TEXT(""));
    }
    if (Tab.Shape==ETownStyleKind::Brows) Words=TEXT("눈썹 색은 머리 색을 따라가요");
    if (Tab.Shape==ETownStyleKind::Mouth) Words=TEXT("입 색은 피부색에 맞춰져요");
    if (!Words.IsEmpty()) UI.Text(Words,L+In*.5f,Tab.Colors.IsEmpty() ? Y+513 : Row+9,16,Teal,In-20);

    UI.Button(TEXT("StyleCancel"),Desk->IsFirst() ? TEXT("나중에 할게요") : TEXT("그만두기"),L+20,Y+H-62,190,46,Pale);
    UI.Button(TEXT("StyleSave"),TEXT("이 모습으로 할게요"),L+226,Y+H-62,In-246,46,Teal);

    // Beside the panel: the model, which is turned by dragging.
    const float Middle=(UI.Width-UTownStyleDesk::Panel)*.5f;
    Arrow(TEXT("StyleLeft"),TEXT("‹"),Middle-166,UI.Height-74,44,Cream);
    Arrow(TEXT("StyleRight"),TEXT("›"),Middle+122,UI.Height-74,44,Cream);
    UI.Pill(TEXT("끌어서 돌려 보기"),Middle,UI.Height-52,226,18);
    if (Desk->HasBareHair() && Tab.Shape==ETownStyleKind::Hair)
        UI.Button(TEXT("StyleHat"),Desk->IsHatOff() ? TEXT("모자를 잠깐 벗었어요  ·  쓰고 보기") : TEXT("모자를 쓴 모습이에요  ·  벗고 보기"),Middle-170,UI.Height-128,340,40,Mint);
    if (const FText Message=GetWorld()->GetSubsystem<UTownFeedback>()->Message(); !Message.IsEmpty())
        UI.Pill(Message.ToString(),Middle,52,FMath::Min(UI.Width-UTownStyleDesk::Panel-40,FMath::Max(260.f,Message.ToString().Len()*18.f+50)),20);
    else if (Desk->IsFirst()) UI.Pill(TEXT("나중에 폰의 내 모습에서도 바꿀 수 있어요"),Middle,52,460,18);
}
