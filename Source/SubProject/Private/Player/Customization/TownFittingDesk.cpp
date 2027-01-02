#include "Player/Customization/TownFittingDesk.h"
#include "Core/Audio/TownFeedback.h"
#include "Core/Character/TownCharacterBase.h"
#include "Core/Interaction/TownInteractionSubsystem.h"
#include "Engine/LocalPlayer.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Player/Customization/TownStyleStage.h"
#include "Player/Input/TownController.h"
#include "Town/Housing/TownRoomCamera.h"

void UTownFittingDesk::Deinitialize()
{
    Close();
    Super::Deinitialize();
}

bool UTownFittingDesk::IsFree(ATownController* PC) const
{
    auto* User=PC ? PC->GetPawn<ATownCharacterBase>() : nullptr;
    if (!User) return false;
    PC->LeaveVisit();
    if (!PC->GetWorld()->GetSubsystem<UTownInteractionSubsystem>()->ActivePoint(User)) return true;
    PC->GetWorld()->GetSubsystem<UTownFeedback>()->Notify(NSLOCTEXT("TownStyleDesk","Busy","하던 일을 마치고 열어 주세요."),TEXT("Full"));
    return false;
}

bool UTownFittingDesk::Enter(ATownController* PC)
{
    auto* User=PC ? PC->GetPawn<ATownCharacterBase>() : nullptr;
    if (IsOpen() || !User || PC->GetLocalPlayer()!=GetLocalPlayer()) return false;
    PC->PutAway();
    auto* Built=ATownStyleStage::Build(*User);
    if (!Built) return false;
    Holder=PC;
    Player=User;
    Platform=Built;
    ReturnView=PC->GetViewTarget();
    Turn=0;
    Held.Reset();
    bJump=true;
    User->ConsumeMovementInputVector();
    User->GetCharacterMovement()->StopMovementImmediately();
    PC->SetViewTarget(Built->Camera());
    PC->GetWorld()->GetSubsystem<UTownFeedback>()->Play(TEXT("Bag"),1.15f);
    return true;
}

void UTownFittingDesk::Close()
{
    if (auto* PC=Holder.Get(); PC && Platform.IsValid() && PC->GetViewTarget()==Platform->Camera())
        PC->SetViewTarget(ReturnView.IsValid() ? ReturnView.Get() : PC->GetPawn());
    if (Platform.IsValid()) Platform->Destroy();
    Holder.Reset();
    Player.Reset();
    Platform.Reset();
    ReturnView.Reset();
    Held.Reset();
    Film.Reset();
    Taken.Reset();
    Wanted.Reset();
    Waiting.Reset();
    bAgain=false;
}

void UTownFittingDesk::Click(FName Button)
{
    if (Button==TEXT("StyleLeft")) Turn-=45;
    else if (Button==TEXT("StyleRight")) Turn+=45;
}

UTextureRenderTarget2D* UTownFittingDesk::Picture(int32 Key) const
{
    const int32 Frame=Taken.Find(Key);
    return Film.IsValidIndex(Frame) ? Film[Frame].Get() : nullptr;
}

void UTownFittingDesk::Show(const FTownDress& Dress,const TArray<int32>& Keys)
{
    if (!Platform.IsValid()) return;
    Platform->Star()->Wear(Dress);
    // Pictures of the same tiles stay until there is a newer one.
    Wanted=Waiting=Keys;
    bAgain=true;
    Patience=1.f;
    for (int32& Key : Taken) if (!Wanted.Contains(Key)) Key=INDEX_NONE;
}

// One picture in each frame, so that opening a page never stops the game.
void UTownFittingDesk::Develop(float Seconds)
{
    if (!FApp::CanEverRender()) return;
    if (Waiting.IsEmpty())
    {
        if (!bAgain || (Patience-=Seconds)>0) return;
        bAgain=false;
        Waiting=Wanted;
        if (Waiting.IsEmpty()) return;
    }
    const int32 Key=Waiting[0];
    Waiting.RemoveAt(0);
    int32 Frame=Taken.Find(Key);
    if (Frame==INDEX_NONE) Frame=Taken.Find(INDEX_NONE);
    if (Frame==INDEX_NONE)
    {
        auto* Fresh=NewObject<UTextureRenderTarget2D>(this);
        Fresh->RenderTargetFormat=RTF_RGBA8;
        Fresh->InitAutoFormat(288,184);
        Frame=Film.Add(Fresh);
        Taken.Add(INDEX_NONE);
    }
    Platform->Photograph(DressFor(Key),IsFace(Key),Film[Frame]);
    Taken[Frame]=Key;
}

void UTownFittingDesk::Scroll(int32 Direction)
{
    if (!IsOpen()) return;
    FVector2D Pixel;
    int32 Width,Height;
    Holder->GetViewportSize(Width,Height);
    const float Unit=FMath::Min(Width/1280.f,Height/720.f);
    if (Holder->PointerPosition(Pixel) && Pixel.X>Width-Panel*Unit) Flip(Direction);
    else Turn+=20*Direction;
}

void UTownFittingDesk::Grab(const FVector2D& Pixel) { if (IsOpen()) Held=Pixel; }

void UTownFittingDesk::Update(float Seconds)
{
    if (!Holder.IsValid()) return;
    auto* User=Player.Get();
    if (!User || Holder->GetPawn()!=User || !Platform.IsValid() || !IsValid(Platform->Star()) || !IsValid(Platform->Camera()) || !MayStay())
    {
        Close();
        return;
    }
    int32 Width=0,Height=0;
    Holder->GetViewportSize(Width,Height);
    if (Width<=0 || Height<=0) { Width=1280; Height=720; }
    const float Unit=FMath::Min(Width/1280.f,Height/720.f);
    FVector2D Pixel;
    if (Held.IsSet() && Holder->PointerPosition(Pixel))
    {
        Turn-=(Pixel.X-Held->X)/Unit*.6f;
        Held=Pixel;
    }
    // In the middle of the room beside the panel.
    Platform->Frame(Near(),-Panel*Unit/Width,float(Width)/Height,Turn,Seconds,bJump);
    bJump=false;
    Look();
    Develop(Seconds);
}
