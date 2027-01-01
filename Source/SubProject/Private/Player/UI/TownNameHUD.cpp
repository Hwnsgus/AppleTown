// The page for writing one's own name, and the names over the players' heads.
#include "Player/UI/TownHUD.h"
#include "Camera/PlayerCameraManager.h"
#include "Core/Character/TownCharacterBase.h"
#include "Core/Interaction/TownInteractionPoint.h"
#include "Core/Interaction/TownInteractionSubsystem.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Player/Profile/TownNameDesk.h"
#include "Player/UI/TownCanvas.h"
#include "Player/UI/TownNameField.h"
#include "Town/Housing/TownRoomSubsystem.h"
#include "Town/Session/TownNameSubsystem.h"

void ATownHUD::DrawNaming(ATownController* PC)
{
    using namespace TownUI;
    FBagCanvas UI(*this,Canvas,PC);
    const auto* Desk=PC->NameDesk();
    auto* Field=PC->GetLocalPlayer()->GetSubsystem<UTownNameField>();
    constexpr float W=640,H=348;
    const float X=(UI.Width-W)*.5f,Y=(UI.Height-H)*.5f;
    DrawRect(FLinearColor(.018f,.039f,.067f,.46f),0,0,Canvas->SizeX,Canvas->SizeY);
    UI.Box(X-3,Y+6,W+6,H+2,44,Ink);
    UI.Box(X,Y,W,H,42,Cream);
    UI.Text(Desk->IsFirst() ? TEXT("뭐라고 부르면 될까요?") : TEXT("이름 바꾸기"),X+W*.5f,Y+48,31,Ink);
    UI.Text(TEXT("친구와 함께 있을 때 머리 위에 보이는 이름이에요. 본명 대신 별명을 추천해요."),X+W*.5f,Y+88,17,Teal,W-60);
    const FString Typed=Field->Text().TrimStartAndEnd();
    const bool bLong=Typed.Len()>UTownNameSubsystem::Limit;
    const float L=X+50,T=Y+116,Wide=W-100;
    UI.Box(L,T,Wide,62,29,bLong ? Coral : Teal);
    UI.Box(L+4,T+4,Wide-8,54,25,FLinearColor::White);
    UI.Text(FString::Printf(TEXT("%d / %d"),Typed.Len(),UTownNameSubsystem::Limit),L+Wide-46,T+32,16,bLong ? Coral : Teal,70);
    UI.Hit(TEXT("NameFocus"),L,T,Wide,62);
    Field->Place(FBox2f(FVector2f((L+70)/UI.Width,(T+4)/UI.Height),FVector2f((L+Wide-82)/UI.Width,(T+58)/UI.Height)),28*UI.S*.66f);
    const auto Ideas=UTownNameDesk::Ideas();
    for (int32 I=0;I<Ideas.Num();++I)
        UI.Button(FName(TEXT("NameIdea"),I+1),Ideas[I],X+W*.5f+(I-.5f*Ideas.Num())*116+5,Y+198,106,38,Typed==Ideas[I] ? Mint : Pale);
    const FLinearColor Ready=bLong || Typed.IsEmpty() ? Mist : Teal;
    if (Desk->IsFirst()) UI.Button(TEXT("NameDone"),TEXT("이 이름으로 할게요"),X+W*.5f-155,Y+270,310,50,Ready);
    else
    {
        UI.Button(TEXT("NameCancel"),TEXT("그만두기"),X+W*.5f-232,Y+270,160,50,Pale);
        UI.Button(TEXT("NameDone"),TEXT("이 이름으로 할게요"),X+W*.5f-58,Y+270,290,50,Ready);
    }
}

TArray<FBox2D> ATownHUD::DrawNames(ATownController* PC,ATownCharacterBase* User)
{
    using namespace TownUI;
    FBagCanvas UI(*this,Canvas,PC);
    struct FTag
    {
        FString Name;
        FVector2D At;
        double Depth;
        bool bMine,bBehind;
    };
    TArray<FTag> Names;
    const FVector Eye=PC->PlayerCameraManager ? PC->PlayerCameraManager->GetCameraLocation() : FVector::ZeroVector;
    const auto* Active=GetWorld()->GetSubsystem<UTownInteractionSubsystem>()->ActivePoint(User);
    const bool bWords=Active && (Active->Action==ETownAction::Talk || Active->Action==ETownAction::Look || Active->Action==ETownAction::Sleep);
    const bool bOutside=GetWorld()->GetSubsystem<UTownRoomSubsystem>()->CurrentAddress().IsNone();
    int32 Players=0;
    for (TActorIterator<ATownCharacterBase> It(GetWorld());It;++It)
    {
        // Also true for the others on a guest's computer, where nobody else has a controller.
        if (!It->GetPlayerState()) continue;
        ++Players;
        const FVector Head=It->HeadSpot();
        FVector2D Screen;
        // Far away, or in another room.
        if (It->IsHidden() || FVector::Dist2D(Head,User->GetActorLocation())>1700. || !PC->ProjectWorldLocationToScreen(Head,Screen,true)) continue;
        // Not peeping out from behind the words at the bottom.
        if (bWords && Screen.Y/UI.S>UI.Height*.64f) continue;
        const FString Name=UTownNameSubsystem::NameOf(*It);
        if (Name.IsEmpty()) continue;
        FCollisionQueryParams Query(SCENE_QUERY_STAT(TownNameTag),false,*It);
        Query.AddIgnoredActor(User);
        Names.Add({Name,FVector2D(Screen.X/UI.S,Screen.Y/UI.S-14),FVector::DistSquared(Eye,Head),*It==User,
            // A room is open towards the camera, although its walls are still there for the feet.
            bOutside && GetWorld()->LineTraceTestByChannel(Eye,Head,ECC_Visibility,Query)});
    }
    TArray<FBox2D> Taken;
    if (Players<2) return Taken;
    // The ones in front stay at their heads, the ones behind make room.
    Names.Sort([](const FTag& A,const FTag& B){ return A.Depth<B.Depth; });
    for (auto& Tag : Names)
    {
        float Letters=0;
        for (const TCHAR Letter : Tag.Name) Letters+=Letter<0x1100 ? 9.5f : 16.f;
        const float Width=FMath::Max(44.f,Letters+22.f);
        const auto Room=[&]{ return FBox2D(Tag.At-FVector2D(Width*.5f+3,15),Tag.At+FVector2D(Width*.5f+3,15)); };
        for (int32 I=0;I<Taken.Num();++I)
            if (Taken[I].Intersect(Room())) { Tag.At.Y=Taken[I].Min.Y-16; I=-1; }
        Taken.Add(Room());
        // Somebody behind a house or a tree can still be found, but the name does not stand out in front of it.
        FLinearColor Back=Ink,Front=Tag.bMine ? Mint : Cream;
        Back.A=Tag.bBehind ? .28f : .78f;
        Front.A=Tag.bBehind ? .6f : 1.f;
        UI.Box(Tag.At.X-Width*.5f,Tag.At.Y-13,Width,26,12,Back);
        UI.Text(Tag.Name,Tag.At.X,Tag.At.Y,16,Front,Width-12);
    }
    return Taken;
}
