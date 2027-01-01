#pragma once

#include "Subsystems/LocalPlayerSubsystem.h"
#include "TownLookAround.generated.h"

// Temporarily pans the outdoor camera, preserving the original boom settings.
UCLASS()
class SUBPROJECT_API UTownLookAround : public ULocalPlayerSubsystem
{
    GENERATED_BODY()
public:
    bool Active() const { return Arm.IsValid(); }
    void Begin(class USpringArmComponent* CameraArm, FVector2D Pixel);
    void Release() { bDragging=false; }
    void Update(float Seconds, TOptional<FVector2D> Pixel, int32 Height);
    void Reset();
    virtual void Deinitialize() override;
private:
    TWeakObjectPtr<USpringArmComponent> Arm;
    FVector Home=FVector::ZeroVector;
    FVector Start=FVector::ZeroVector;
    FVector2D Anchor=FVector2D::ZeroVector;
    bool bDragging=false;
};
