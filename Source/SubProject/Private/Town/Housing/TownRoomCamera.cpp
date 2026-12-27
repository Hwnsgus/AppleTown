#include "Town/Housing/TownRoomCamera.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "UnrealClient.h"

ATownRoomCamera::ATownRoomCamera(const FObjectInitializer& ObjectInitializer)
    : Super(ObjectInitializer.SetDefaultSubobjectClass<UTownRoomLens>(TEXT("CameraComponent")))
{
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
