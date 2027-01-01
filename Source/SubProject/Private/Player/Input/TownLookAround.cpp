#include "Player/Input/TownLookAround.h"
#include "GameFramework/SpringArmComponent.h"

void UTownLookAround::Begin(USpringArmComponent* CameraArm, FVector2D Pixel)
{
    if (!IsValid(CameraArm)) return;
    if (Arm.Get()!=CameraArm)
    {
        Reset();
        Arm=CameraArm;
        Home=Arm->TargetOffset;
    }
    Start=Arm->TargetOffset-Home;
    Anchor=Pixel;
    bDragging=true;
}

void UTownLookAround::Update(float Seconds, TOptional<FVector2D> Pixel, int32 Height)
{
    if (!Arm.IsValid()) return;
    if (!Pixel.IsSet() || Height<=0) Release();
    FVector Goal=Home;
    if (bDragging)
    {
        const FVector2D Delta=(Pixel.GetValue()-Anchor)*(1000.0/Height);
        Goal+=(Start+FVector(Delta.Y*1.6,-Delta.X,0)).GetClampedToMaxSize(520.);
    }
    Arm->TargetOffset=FMath::VInterpTo(Arm->TargetOffset,Goal,Seconds,bDragging ? 18.f : 10.f);
    if (!bDragging && Arm->TargetOffset.Equals(Home,.2)) Reset();
}

void UTownLookAround::Reset()
{
    if (Arm.IsValid()) Arm->TargetOffset=Home;
    Arm.Reset();
    Release();
}

void UTownLookAround::Deinitialize()
{
    Reset();
    Super::Deinitialize();
}
