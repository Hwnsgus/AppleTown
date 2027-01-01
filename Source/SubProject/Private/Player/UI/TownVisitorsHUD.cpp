// The phone's visitors app: one row for each friend who is here, with what the host lets them do.
#include "Player/UI/TownHUD.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "Player/Phone/TownPhoneView.h"
#include "Player/UI/TownCanvas.h"
#include "Town/Session/TownVisitorSubsystem.h"

void ATownHUD::DrawVisitors(ATownController* PC)
{
    using namespace TownUI;
    FBagCanvas UI(*this,Canvas,PC);
    const auto* View=PC->GetLocalPlayer()->GetSubsystem<UTownPhoneView>();
    const auto Guests=GetWorld()->GetSubsystem<UTownVisitorSubsystem>()->List();
    constexpr float W=820,Row=92,Gap=14;
    const int32 Rows=FMath::Max(1,Guests.Num());
    const float H=132+Rows*(Row+Gap)+22;
    const float X=(UI.Width-W)*.5f,Y=(UI.Height-H)*.5f;
    DrawRect(FLinearColor(.018f,.039f,.067f,.46f),0,0,Canvas->SizeX,Canvas->SizeY);
    UI.Box(X-3,Y+6,W+6,H+2,44,Ink);
    UI.Box(X,Y,W,H,42,Cream);
    UI.Text(TEXT("놀러 온 친구"),X+134,Y+48,31,Ink,210);
    UI.Box(X+244,Y+32,58,32,16,Mint);
    UI.Text(FString::Printf(TEXT("%d명"),Guests.Num()),X+273,Y+48,19,Ink,50);
    UI.Button(TEXT("PhoneBack"),TEXT("이전"),X+W-246,Y+27,96,42,Pale);
    UI.Button(TEXT("PhoneClose"),TEXT("P   닫기"),X+W-140,Y+27,112,42,Teal);
    UI.Text(TEXT("편집 권한을 켜면 꾸미고, 물건을 놓고, 심고 뽑을 수 있어요"),X+W*.5f,Y+96,18,Teal,W-80);

    if (Guests.IsEmpty())
    {
        UI.Box(X+28,Y+128,W-56,Row,30,Pale);
        UI.Text(TEXT("지금 놀러 온 친구가 없어요"),X+W*.5f,Y+128+Row*.5f,22,Teal);
    }
    for (int32 I=0;I<Guests.Num();++I)
    {
        const auto& Guest=Guests[I];
        const float L=X+28,T=Y+128+I*(Row+Gap),Wide=W-56,Mid=T+Row*.5f;
        const bool bAsked=View->Doubt()==Guest.Id && !Guest.bLeaving;
        const auto Named=[&](const TCHAR* Name){ return FName(Name,Guest.Id+1); };
        UI.Box(L,T,Wide,Row,30,Pale);
        const FLinearColor Tint[]={Coral,Honey,Teal};
        UI.Box(L+29,Mid-22,22,22,11,Tint[I%3]);
        UI.Box(L+22,Mid+2,36,22,11,Tint[I%3]);
        UI.Text(Guest.Name,L+128,Mid,25,Ink,130);
        if (Guest.bLeaving) UI.Text(TEXT("돌아가는 중…"),L+Wide-150,Mid,21,Teal,220);
        else if (bAsked)
        {
            UI.Text(TEXT("정말 내보낼까요?"),L+360,Mid,20,Coral,190);
            UI.Button(Named(TEXT("PhoneKickYes")),TEXT("내보내기"),L+Wide-288,T+22,140,48,Coral);
            UI.Button(Named(TEXT("PhoneKickNo")),TEXT("취소"),L+Wide-136,T+22,114,48,Cream);
        }
        else
        {
            UI.Button(Named(TEXT("PhoneAllow")),Guest.bMayEdit ? TEXT("편집 권한   켜짐") : TEXT("편집 권한   꺼짐"),
                L+Wide-368,T+22,220,48,Guest.bMayEdit ? Teal : Mist);
            UI.Button(Named(TEXT("PhoneKick")),TEXT("강퇴"),L+Wide-136,T+22,114,48,Cream);
        }
    }
    const auto Note=View->Notice();
    if (!Note.IsEmpty()) UI.Pill(Note,UI.Width*.5f,Y+H+42,FMath::Max(320.f,Note.Len()*18.f+50),19);
}
