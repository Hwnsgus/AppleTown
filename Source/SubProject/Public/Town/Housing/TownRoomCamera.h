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
    virtual void Tick(float Seconds) override;

    // Large rooms do not fit on the screen. The placed view is kept and slides along with the visitor.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Room")
    bool bFollow = false;

    // How far the view may slide from the middle of the room, towards the back wall and to the sides.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Room", meta=(Units="cm",EditCondition="bFollow"))
    FVector2D Travel = FVector2D(700,700);

    void Follow(const AActor* Visitor,const FVector& RoomCenter);
    // Looks along a hall from behind the visitor instead of down on its floor plan. Needs tall walls around the room.
    void Exhibit(const FVector& RoomCenter);
    // The front floor extension and exit mat are projected for this exact eye position.
    void FrameRoom(const FVector& RoomCenter);

private:
    TWeakObjectPtr<const AActor> Target;
    FVector Center = FVector::ZeroVector;
    FVector Home = FVector::ZeroVector;
    FVector Offset() const;
};
