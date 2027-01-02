#pragma once

#include "Player/Customization/TownStyle.h"
#include "Subsystems/LocalPlayerSubsystem.h"
#include "TownStyleDesk.generated.h"

class ATownCharacterBase;
class ATownController;
class ATownStyleStage;
class UTextureRenderTarget2D;
struct FTownDress;
struct FTownStyleOption;

// One tab: a kind of part and the colors that belong to it.
struct FTownStyleTab
{
    FText Name;
    ETownStyleKind Shape;
    TArray<ETownStyleKind> Colors;
    // How close the model is seen: 0 is from head to foot, 1 is the face.
    float Close;
};

// The page on which this player chooses what they look like. What its tabs offer is exactly TownStyles::Options().
// Until it is saved, only a model on this screen wears it.
UCLASS()
class SUBPROJECT_API UTownStyleDesk : public ULocalPlayerSubsystem
{
    GENERATED_BODY()
public:
    // In the units of the canvas. The model stands in what is left beside the panel.
    static constexpr float Panel=640.f;
    static constexpr int32 Shapes=12;
    static constexpr int32 Colors=10;

    virtual void Deinitialize() override;
    bool IsOpen() const { return Holder.IsValid(); }
    bool IsFirst() const { return bFirst; }
    bool Open(ATownController* PC,bool bWelcome=false);
    // Opens the page for somebody who has just moved to a new island and told their name.
    bool Welcome(ATownController* PC);
    bool IsDue(const ATownController& PC) const;
    // Everything that is not saved is forgotten.
    void Close();
    void Click(FName Button);
    void Update(float Seconds);
    // The wheel: other pages over the panel, otherwise a turn.
    void Scroll(int32 Direction);
    void Grab(const FVector2D& Pixel);
    void LetGo() { Held.Reset(); }

    // Hats and clothes have no tab. They come from the clothes shop, and this page leaves them alone.
    static TConstArrayView<FTownStyleTab> Tabs();
    static bool Offers(ETownStyleKind Kind);
    const FTownStyleTab& Tab() const { return Tabs()[Chapter]; }
    int32 TabIndex() const { return Chapter; }
    const FTownStyle& Draft() const { return Wish; }
    bool IsChanged() const;
    // Lines of the list, as indices. They stay the same while pages are turned.
    TArray<int32> Lines(ETownStyleKind Kind) const;
    TArray<int32> Shown(ETownStyleKind Kind) const;
    int32 Sheet(ETownStyleKind Kind) const;
    int32 Sheets(ETownStyleKind Kind) const;
    bool IsWorn(const FTownStyleOption& Option) const;
    bool IsLocked(const FTownStyleOption& Option) const;
    // Whether there is anything at all to decide between.
    bool HasChoice(const ATownCharacterBase& Player) const;
    // Hair is chosen without the hat in front of it. The hat stays chosen.
    bool IsHatOff() const;
    // There is a hat to take off, and hair under it.
    bool HasBareHair() const { return bBareHair; }
    // Null until the picture has been taken.
    UTextureRenderTarget2D* Picture(int32 Line) const;
    ATownStyleStage* Stage() const { return Platform.Get(); }

private:
    TWeakObjectPtr<ATownController> Holder;
    TWeakObjectPtr<ATownCharacterBase> Player;
    TWeakObjectPtr<ATownStyleStage> Platform;
    TWeakObjectPtr<AActor> ReturnView;
    // The island on which the page has already opened by itself.
    TWeakObjectPtr<UWorld> Greeted;
    FTownStyle Wish;
    bool bFirst=false;
    bool bHatOn=false;
    bool bJump=false;
    bool bBareHair=false;
    int32 Chapter=0;
    int32 Leaf[int32(ETownStyleKind::Count)]={};
    float Turn=0;
    TOptional<FVector2D> Held;

    UPROPERTY()
    TArray<TObjectPtr<UTextureRenderTarget2D>> Film;
    // Which line each picture shows, and the lines still to be photographed.
    TArray<int32> Taken;
    TArray<int32> Waiting;
    // Everything is photographed a second time. Something new may still have been loading for its first picture.
    bool bAgain=false;
    float Patience=0;

    FTownDress Dressed(const FTownStyle& Style) const;
    void Refresh();
    void Develop(float Seconds);
    void Reveal(ETownStyleKind Kind);
    void Select(int32 Index);
    void Pick(int32 Line);
    void Flip(ETownStyleKind Kind,int32 Direction);
    void Shuffle();
    void Save();
};
