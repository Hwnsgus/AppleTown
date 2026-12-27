#include "Town/Housing/TownRoomCamera.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "UnrealClient.h"

ATownRoomCamera::ATownRoomCamera(const FObjectInitializer& ObjectInitializer)
    : Super(ObjectInitializer.SetDefaultSubobjectClass<UTownRoomLens>(TEXT("CameraComponent")))
{
    PrimaryActorTick.bCanEverTick=true;
    PrimaryActorTick.bStartWithTickEnabled=false;
    PrimaryActorTick.TickGroup=TG_PostPhysics;
}

void ATownRoomCamera::Follow(const AActor* Visitor,const FVector& RoomCenter)
{
    if (!bFollow || !IsValid(Visitor)) return;
    if (!Target.IsValid()) Home=GetActorLocation();
    Target=Visitor;
    Center=RoomCenter;
    SetActorLocation(Home+Offset());
    SetActorTickEnabled(true);
}

FVector ATownRoomCamera::Offset() const
{
    const FVector Away=Target->GetActorLocation()-Center;
    return FVector(FMath::Clamp(Away.X,-Travel.X,Travel.X),FMath::Clamp(Away.Y,-Travel.Y,Travel.Y),0);
}

void ATownRoomCamera::Tick(float Seconds)
{
    Super::Tick(Seconds);
    if (Target.IsValid()) SetActorLocation(FMath::VInterpTo(GetActorLocation(),Home+Offset(),Seconds,7.f));
}

void UTownRoomLens::GetCameraView(float DeltaTime, FMinimalViewInfo& DesiredView)
{
    Super::GetCameraView(DeltaTime,DesiredView);
    const auto* Client = GetWorld() ? GetWorld()->GetGameViewport() : nullptr;
    if (!Client || !Client->Viewport) return;
    const FIntPoint Size = Client->Viewport->GetSizeXY();
    if (Size.X>0 && Size.Y>0)
        DesiredView.AspectRatioAxisConstraint = Size.X < Size.Y * DesiredView.AspectRatio
            ? AspectRatio_MaintainXFOV : AspectRatio_MaintainYFOV;
}
