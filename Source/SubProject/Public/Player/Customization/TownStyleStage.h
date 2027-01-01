#pragma once

#include "Core/Character/TownCharacterBase.h"
#include "TownStyleStage.generated.h"

class ATownRoomCamera;
class UStaticMeshComponent;
class USceneCaptureComponent2D;
class UTextureRenderTarget2D;

// Somebody who only tries things on. It belongs to nobody and nobody else can see it.
UCLASS(NotPlaceable, NotBlueprintable, Transient)
class SUBPROJECT_API ATownMannequin : public ATownCharacterBase
{
    GENERATED_BODY()
public:
    ATownMannequin();
};

// A place high above the village with a camera of its own, only on this computer. The player waits where they were and
// keeps their clothes, so nothing has to be taken back when the page closes for whatever reason.
UCLASS(NotPlaceable, NotBlueprintable, Transient)
class SUBPROJECT_API ATownStyleStage : public AActor
{
    GENERATED_BODY()
public:
    ATownStyleStage();
    // Null when something is missing. Destroying the stage takes everything on it along.
    static ATownStyleStage* Build(const ATownCharacterBase& Player);
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;

    ATownMannequin* Star() const { return Model; }
    ATownRoomCamera* Camera() const { return View; }

    // Side is where the model stands on the screen, from -1 at the left edge to 1. Near 0 shows all of it, near 1 the face.
    void Frame(float Near,float Side,float Aspect,float Turn,float Seconds,bool bAtOnce);
    // A small picture of somebody dressed like this.
    void Photograph(const FTownDress& Dress,bool bFace,UTextureRenderTarget2D* Picture);

private:
    UPROPERTY()
    TObjectPtr<ATownMannequin> Model;
    // The second one stands behind the camera and has its picture taken.
    UPROPERTY()
    TObjectPtr<ATownMannequin> Sitter;
    UPROPERTY()
    TObjectPtr<ATownRoomCamera> View;
    UPROPERTY()
    TObjectPtr<UStaticMeshComponent> Sky;
    UPROPERTY()
    TObjectPtr<USceneCaptureComponent2D> Lens;
    float Close = 0;
};
