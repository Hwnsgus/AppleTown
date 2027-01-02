#pragma once

#include "GameFramework/PlayerController.h"
#include "TownController.generated.h"

UCLASS()
class SUBPROJECT_API ATownController : public APlayerController
{
    GENERATED_BODY()
public:
    virtual void SetupInputComponent() override;
    virtual void BeginPlay() override;
    virtual void ClientWasKicked_Implementation(const FText& Reason) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    virtual void OnUnPossess() override;
    virtual void PlayerTick(float DeltaSeconds) override;
    virtual bool InputKey(const FInputKeyEventArgs& Params) override;
    virtual void FlushPressedKeys() override;

    class UTownDecorator* Decorator() const;
    bool IsDecorating() const;
    bool PointerPosition(FVector2D& Pixel) const;
#if WITH_DEV_AUTOMATION_TESTS
    // Offscreen input tests never move the OS cursor.
    TOptional<FVector2D> TestPointer;
#endif
    class UTownCatalogView* CatalogView() const;
    bool IsReadingCatalog() const;
    void ToggleCatalog();
    class UTownNameDesk* NameDesk() const;
    bool IsNaming() const;
    class UTownStyleDesk* StyleDesk() const;
    class UTownWardrobeDesk* WardrobeDesk() const;
    class UTownBoutiqueDesk* BoutiqueDesk() const;
    // Whichever of the three pages with a model is open.
    class UTownFittingDesk* Fitting() const;
    bool IsStyling() const { return Fitting()!=nullptr; }
    class UTownPhoneView* Phone() const;
    bool IsOnPhone() const;
    void TogglePhone();

    void ToggleRod();
    bool HasRod() const;
    bool bBagOpen = false;
    int32 SelectedSlot = 0;
    bool bMovingStack = false;
    void ToggleBag();
    void ClickBag(FName Button);
    // Steps away from the stall, the workbench, the cafe or the shop's papers. Returns false when at none.
    bool LeaveVisit();
    // Closes whatever covers the screen, for example because a door has opened.
    void PutAway();

private:
    bool bMovedThisFrame=false;
    UPROPERTY()
    TObjectPtr<class UInputMappingContext> TownMapping;
    void Move(FVector Direction);
    void Interact();
    void UseTool();
    void DecorationKey(FKey Key);
};
