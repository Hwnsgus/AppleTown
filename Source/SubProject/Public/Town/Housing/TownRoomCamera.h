#pragma once

#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "TownRoomCamera.generated.h"

// Preserve the framed floor area when the editor pane or game window changes aspect.
UCLASS()
class SUBPROJECT_API UTownRoomLens : public UCameraComponent
{
    GENERATED_BODY()
public:
    virtual void GetCameraView(float DeltaTime, FMinimalViewInfo& DesiredView) override;
};

UCLASS()
class SUBPROJECT_API ATownRoomCamera : public ACameraActor
{
    GENERATED_BODY()
public:
    explicit ATownRoomCamera(const FObjectInitializer& ObjectInitializer);
};
