#pragma once

#include "CanvasItem.h"
#include "Core/Wallet/TownWalletComponent.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Engine/Texture2D.h"
#include "GameFramework/HUD.h"
#include "Player/Input/TownController.h"

namespace TownUI
{
inline const FLinearColor Ink = FLinearColor::FromSRGBColor(FColor(45,66,65));
inline const FLinearColor Teal = FLinearColor::FromSRGBColor(FColor(31,125,111));
inline const FLinearColor Pale = FLinearColor::FromSRGBColor(FColor(246,234,203));
inline const FLinearColor Cream = FLinearColor::FromSRGBColor(FColor(255,250,232));
inline const FLinearColor Honey = FLinearColor::FromSRGBColor(FColor(255,197,76));
inline const FLinearColor Mint = FLinearColor::FromSRGBColor(FColor(192,231,203));
inline const FLinearColor Mist = FLinearColor::FromSRGBColor(FColor(223,217,196));
inline const FLinearColor Coral = FLinearColor::FromSRGBColor(FColor(222,83,57));

inline FString Money(int32 Amount) { return UTownWalletComponent::Format(Amount).ToString(); }

struct FBagText : FCanvasTextItem
{
    using FCanvasTextItem::FCanvasTextItem;
    using FCanvasTextItem::GetTextSize;
};

// Layout uses 1280 x 720 design units. Canvas and hit boxes share exactly the same transform.
struct FBagCanvas
{
    AHUD& Hud;
    UCanvas* Surface;
    float S;
    float Width;
    float Height;
    float MX = -1, MY = -1;

    FBagCanvas(AHUD& InHud, UCanvas* Canvas, ATownController* PC) : Hud(InHud), Surface(Canvas)
    {
        S = FMath::Min(Canvas->SizeX/1280.f,Canvas->SizeY/720.f);
        Width = Canvas->SizeX/S;
        Height = Canvas->SizeY/S;
        FVector2D Point;
        if (PC->PointerPosition(Point))
        {
            MX=Point.X/S;
            MY=Point.Y/S;
        }
    }

    bool Hover(float X, float Y, float W, float H) const
    {
        return MX>=X && MY>=Y && MX<X+W && MY<Y+H;
    }

    void Box(float X,float Y,float W,float H,float Radius,FLinearColor Color) const
    {
        const int32 R = FMath::RoundToInt(Radius*S);
        const float Left = FMath::RoundToFloat(X*S), Top = FMath::RoundToFloat(Y*S);
        const float SizeX = FMath::RoundToFloat(W*S), SizeY = FMath::RoundToFloat(H*S);
        Hud.DrawRect(Color,Left,Top+R,SizeX,SizeY-2*R);
        for (int32 i=0;i<R;++i)
        {
            const float Cut = FMath::RoundToFloat(R-FMath::Sqrt(float(R*R)-FMath::Square(R-i-.5f)));
            Hud.DrawRect(Color,Left+Cut,Top+i,SizeX-2*Cut,1);
            Hud.DrawRect(Color,Left+Cut,Top+SizeY-i-1,SizeX-2*Cut,1);
        }
    }

    void Text(const FString& Label,float CX,float CY,float FontSize,FLinearColor Color,float MaxWidth=650) const
    {
        // Rasterize Hangul at the actual viewport size to preserve the strokes.
        FSlateFontInfo Font = GEngine->GetMediumFont()->GetLegacySlateFontInfo();
        Font.Size = FMath::Max(7,FMath::RoundToInt(FontSize*S*.66f));
        FBagText Item(FVector2D(FMath::RoundToFloat(CX*S),FMath::RoundToFloat(CY*S)),FText::FromString(Label),Font,Color);
        const FVector2D Size = Item.GetTextSize(1.f);
        if (Size.X>MaxWidth*S) Item.Scale=FVector2D(MaxWidth*S/Size.X);
        Item.bCentreX = Item.bCentreY = true;
        Surface->DrawItem(Item);
    }

    void Hit(FName Name,float X,float Y,float W,float H) const
    {
        Hud.AddHitBox(FVector2D(X*S,Y*S),FVector2D(W*S,H*S),Name,true);
    }

    void Icon(UTexture2D* Texture,float CX,float CY,float Size) const
    {
        if (Texture) Hud.DrawTexture(Texture,(CX-Size*.5f)*S,(CY-Size*.5f)*S,Size*S,Size*S,0,0,1,1);
    }

    void Button(FName Name,const FString& Caption,float X,float Y,float W,float H,FLinearColor Bg) const
    {
        const bool bHover = Hover(X,Y,W,H);
        Box(X,Y,W,H,H*.48f,bHover ? Honey : Bg);
        Text(Caption,X+W*.5f,Y+H*.5f,H*.48f,(!bHover && Bg==Teal) ? Cream : Ink,W-20);
        Hit(Name,X,Y,W,H);
    }

    void Coins(const FString& Amount,float X,float Y,float W) const
    {
        Box(X,Y,W,38,19,Ink);
        Box(X+6,Y+5,28,28,14,Honey);
        Box(X+11,Y+10,18,18,9,Pale);
        Box(X+16,Y+15,8,8,4,Honey);
        Text(Amount,X+W*.5f+14,Y+19,20,Cream,W-54);
    }

    void Pill(const FString& Label,float CX,float CY,float W,float FontSize=24) const
    {
        Box(CX-W*.5f,CY-24,W,48,22,Ink);
        Text(Label,CX,CY,FontSize,Cream,W-28);
    }

    void Prompt(const TCHAR* Key,const FString& Label,float CX,float CY,float W) const
    {
        const float L=CX-W*.5f;
        Box(L,CY-24,W,50,24,Ink);
        Box(L+9,CY-16,35,34,12,Honey);
        Text(Key,L+26,CY+1,24,Ink);
        Text(Label,CX+18,CY+1,22,Cream,W-71);
    }
};
}
