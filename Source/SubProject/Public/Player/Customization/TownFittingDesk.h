#pragma once

#include "Core/Character/TownLook.h"
#include "Subsystems/LocalPlayerSubsystem.h"
#include "TownFittingDesk.generated.h"

class ATownCharacterBase;
class ATownController;
class ATownStyleStage;
class UTextureRenderTarget2D;

// What all pages with a model beside the panel have in common: the model tries things on, is turned by hand, and small
// pictures are taken for the tiles. What can be chosen there, and what becomes of it, is up to each page.
UCLASS(Abstract)
class SUBPROJECT_API UTownFittingDesk : public ULocalPlayerSubsystem
{
    GENERATED_BODY()
public:
    // In the units of the canvas. The model stands in what is left beside the panel.
    static constexpr float Panel=640.f;

    virtual void Deinitialize() override;
    bool IsOpen() const { return Holder.IsValid(); }
    // Everything that is not saved is forgotten.
    virtual void Close();
    // Escape.
    virtual void Back() { Close(); }
    // Turning is the same everywhere. Pages add their own buttons.
    virtual void Click(FName Button);
    void Update(float Seconds);
    // The wheel: other pages over the panel, otherwise a turn.
    void Scroll(int32 Direction);
    void Grab(const FVector2D& Pixel);
    void LetGo() { Held.Reset(); }
    // Null until the picture has been taken.
    UTextureRenderTarget2D* Picture(int32 Key) const;
    ATownStyleStage* Stage() const { return Platform.Get(); }

protected:
    TWeakObjectPtr<ATownController> Holder;
    TWeakObjectPtr<ATownCharacterBase> Player;
    float Turn=0;

    // Ends what the player was doing and says so if that is not possible.
    bool IsFree(ATownController* PC) const;
    bool Enter(ATownController* PC);
    // Dresses the model, and takes pictures for these tiles.
    void Show(const FTownDress& Dress,const TArray<int32>& Keys);
    // What somebody wears in the picture for a tile.
    virtual FTownDress DressFor(int32 Key) const { return {}; }
    // How close the model is seen: 0 is from head to foot, 1 is the face.
    virtual float Near() const { return 0; }
    virtual bool IsFace(int32 Key) const { return Near()>.5f; }
    virtual void Flip(int32 Direction) {}
    // Once in every frame.
    virtual void Look() {}
    // False closes the page.
    virtual bool MayStay() const { return true; }

private:
    TWeakObjectPtr<ATownStyleStage> Platform;
    TWeakObjectPtr<AActor> ReturnView;
    bool bJump=false;
    TOptional<FVector2D> Held;

    UPROPERTY()
    TArray<TObjectPtr<UTextureRenderTarget2D>> Film;
    // Which tile each picture shows, all that are wanted, and those still to be photographed.
    TArray<int32> Taken;
    TArray<int32> Wanted;
    TArray<int32> Waiting;
    // Everything is photographed a second time. Something new may still have been loading for its first picture.
    bool bAgain=false;
    float Patience=0;
    void Develop(float Seconds);
};
