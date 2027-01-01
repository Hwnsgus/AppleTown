#pragma once

#include "Subsystems/LocalPlayerSubsystem.h"
#include "Town/Decoration/TownDecorationTypes.h"
#include "TownDecorator.generated.h"

class ACameraActor;
class ATownCharacterBase;
class ATownController;
class ATownDecorationCursor;
class ATownGrid;
class UTownDecorationSubsystem;
class UTownGuestEditSubsystem;
enum class ETownEdit : uint8;

enum class ETownBrush : uint8
{
    Furnish, Pave, Turn, Collect
};

// Local editing session. The decoration subsystem alone changes ownership and tile contents.
UCLASS()
class SUBPROJECT_API UTownDecorator : public ULocalPlayerSubsystem
{
    GENERATED_BODY()
public:
    // A room longer than this many cells is not framed as a whole.
    static constexpr int32 LargeRoom=12;
    virtual void Deinitialize() override;

    bool Begin(ATownController* PC,int32 FromSlot=INDEX_NONE);
    void Finish();
    bool Active() const { return Controller.IsValid(); }
    void Pan(FVector Direction) { Movement+=Direction; }
    void CenterView();
    void Zoom(float Steps);
    void Update(float DeltaTime);
    void SelectButton(FName Button);
    bool UseFurniture(FName Item);
    void Turn();
    void Collect();
    void Point(FVector2D Pixel);
    void HidePointer();
    void Press(FVector2D Pixel,bool bRight);
    void Release(bool bRight);
    void StopStroke();

    ETownBrush Brush() const { return Tool; }
    ETownPath Material() const { return Paving; }
    FName Item() const { return Selected; }
    // Only what can be placed right now, in catalog order. Source 0 is everything, 1 the bag, 2 the storage.
    TArray<FName> Tray() const;
    int32 TrayPages() const;
    int32 TrayPage() const { return FMath::Min(Page,TrayPages()-1); }
    int32 TraySource() const { return Source; }
    uint8 Rotation() const { return Turns; }
    bool HasTarget() const { return bPointed && !bShowResult; }
    FTownFurnishing Target() const { return Focus; }
    ETownEditResult Validity() const { return Rule; }
    FText Notification() const;
    bool IsError() const { return bWarning; }
    // The storage is at home. A guest places only what they carry.
    bool HasShelf() const;
    FVector OnScreenGround(FVector Point) const;

private:
    int32 Page = 0;
    int32 Source = 0;
    TWeakObjectPtr<ATownController> Controller;
    TWeakObjectPtr<ATownCharacterBase> Player;
    TWeakObjectPtr<UTownDecorationSubsystem> Decoration;
    TWeakObjectPtr<AActor> ReturnView;
    TWeakObjectPtr<ACameraActor> Camera;
    TWeakObjectPtr<ATownDecorationCursor> Preview;
    FVector Pivot=FVector::ZeroVector;
    FVector Movement=FVector::ZeroVector;
    float Distance=1220.f;
    ETownBrush Tool=ETownBrush::Pave;
    ETownPath Paving=ETownPath::Earth;
    FName Selected;
    int32 PreferredSlot=INDEX_NONE;
    uint8 Turns=0;

    bool bPointed=false;
    bool bShowResult=false;
    FTownFurnishing Focus;
    FIntPoint Cell=FIntPoint::ZeroValue;
    FIntPoint ObjectCell=FIntPoint::ZeroValue;
    ETownEditResult Rule=ETownEditResult::Unavailable;
    bool bPainting=false;
    bool bRightStroke=false;
    FIntPoint LastPainted=FIntPoint::ZeroValue;
    double LastSound=-1;
    FText Notice;
    double NoticeUntil=0;
    bool bWarning=false;

    // A guest asks the host's computer, and hears from it a moment later.
    UTownGuestEditSubsystem* Abroad() const;
    FDelegateHandle PlacedHandle;
    FDelegateHandle EditedHandle;
    void OnPlaced(ETownEditResult Status,FName Item);
    void OnEdited(ETownEdit What,ETownEditResult Status,FName Item,bool bOwn);
    void Report(ETownEditResult Status,FName Item);

    void MoveCamera();
    void Refresh();
    void PaintTo(FIntPoint To);
    void ApplyPath(FIntPoint Tile);
    void Choose(FName Item,int32 Slot);
    void Result(ETownEditResult Status,FName Sound);
    void Show(FText Message,bool bError);
};
