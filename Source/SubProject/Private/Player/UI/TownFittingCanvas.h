#pragma once

// What the three pages with a model beside the panel draw alike.
#include "Core/Audio/TownFeedback.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"
#include "Player/Customization/TownFittingDesk.h"
#include "Player/UI/TownCanvas.h"

namespace TownFittingUI
{
using namespace TownUI;
constexpr float PanelW=UTownFittingDesk::Panel-20,PanelH=676,Inside=600;

// Returns where the contents of the panel begin.
inline FVector2f Panel(const FBagCanvas& UI)
{
    const float X=UI.Width-PanelW-14,Y=(UI.Height-PanelH)*.5f;
    UI.Box(X-3,Y+5,PanelW+6,PanelH+2,40,Ink);
    UI.Box(X,Y,PanelW,PanelH,38,Cream);
    return {X+10,Y};
}

inline void Arrow(const FBagCanvas& UI,FName Name,const TCHAR* Sign,float X,float Y,float Size,const FLinearColor& Back)
{
    UI.Button(Name,FString(),X,Y,Size,Size,Back);
    UI.Text(Sign,X+Size*.5f,Y+Size*.44f,Size*.95f,Ink);
}

// The frame of a tile and the picture at its top. The rest of it is for words.
inline void Tile(const FBagCanvas& UI,FName Name,UTextureRenderTarget2D* Picture,float X,float Y,float W,float H,float High,bool bChosen,bool bDim=false)
{
    UI.Box(X,Y,W,H,18,bChosen ? Teal : UI.Hover(X,Y,W,H) ? Honey : Pale);
    UI.Box(X+4,Y+4,W-8,H-8,15,bDim ? Mist : Cream);
    if (Picture)
    {
        FCanvasTileItem Item(FVector2D((X+9)*UI.S,(Y+8)*UI.S),Picture->GetResource(),FVector2D((W-18)*UI.S,High*UI.S),
            bDim ? FLinearColor(.34f,.36f,.36f) : FLinearColor::White);
        Item.BlendMode=SE_BLEND_Opaque;
        UI.Surface->DrawItem(Item);
    }
    UI.Hit(Name,X,Y,W,H);
}

// Hangs over the upper right corner of a tile.
inline void Badge(const FBagCanvas& UI,const TCHAR* Words,float Right,float Y,float W,const FLinearColor& Color)
{
    UI.Box(Right-W+3,Y-2,W,22,11,Color);
    UI.Text(Words,Right-W*.5f+3,Y+9,14,Color==Teal ? Cream : Ink,W-8);
}

// Beside the panel: what turns the model, and the last notice.
inline float Beside(const FBagCanvas& UI,const UWorld& World)
{
    const float Middle=(UI.Width-UTownFittingDesk::Panel)*.5f;
    Arrow(UI,TEXT("StyleLeft"),TEXT("‹"),Middle-166,UI.Height-74,44,Cream);
    Arrow(UI,TEXT("StyleRight"),TEXT("›"),Middle+122,UI.Height-74,44,Cream);
    UI.Pill(TEXT("끌어서 돌려 보기"),Middle,UI.Height-52,226,18);
    if (const FText Message=World.GetSubsystem<UTownFeedback>()->Message(); !Message.IsEmpty())
        UI.Pill(Message.ToString(),Middle,52,FMath::Min(UI.Width-UTownFittingDesk::Panel-40,FMath::Max(260.f,Message.ToString().Len()*18.f+50)),20);
    return Middle;
}
}
