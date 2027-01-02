#include "Player/Input/TownController.h"
#include "Player/Input/TownLookAround.h"
#include "Player/Character/TownPlayerCharacter.h"
#include "Core/GAS/TownRunAbility.h"
#include "Core/GAS/TownFieldAbility.h"
#include "Town/Harvest/TownGardenSubsystem.h"
#include "Player/UI/TownHUD.h"
#include "Player/Crafting/TownCraftTable.h"
#include "Player/Customization/TownStyleDesk.h"
#include "Player/Customization/TownWardrobeDesk.h"
#include "Player/Decoration/TownDecorator.h"
#include "Player/Owning/TownOwnerDesk.h"
#include "Player/Phone/TownPhoneView.h"
#include "Player/Profile/TownNameDesk.h"
#include "Player/Shopping/TownBoutiqueDesk.h"
#include "Player/Shopping/TownShopVisit.h"
#include "Player/UI/TownNameField.h"
#include "Player/Visiting/TownServiceVisit.h"
#include "Player/Working/TownCafeShift.h"
#include "AbilitySystemComponent.h"
#include "Core/Audio/TownFeedback.h"
#include "Core/Inventory/TownInventoryComponent.h"
#include "Town/Decoration/TownGuestEditSubsystem.h"
#include "Town/Harvest/TownHarvestSubsystem.h"
#include "Town/Housing/TownRoomSubsystem.h"
#include "Town/Rest/TownRestSubsystem.h"
#include "Town/Session/TownSessionSubsystem.h"
#include "Town/Session/TownVisitSubsystem.h"
#include "Core/Time/TownClockSubsystem.h"
#include "Player/Catalog/TownCatalogView.h"
#include "Core/Character/TownCharacterBase.h"
#include "Core/GAS/TownInteractAbility.h"
#include "Core/Interaction/TownInteractionPoint.h"
#include "Core/Interaction/TownInteractionSubsystem.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputMappingContext.h"
#include "InputAction.h"
#include "Engine/GameInstance.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"

namespace
{
bool IsArriving(const ATownController& PC)
{
    const auto* Hud=Cast<ATownHUD>(PC.GetHUD());
    return (Hud && Hud->IsLoadingVillage()) || PC.GetWorld()->GetSubsystem<UTownRoomSubsystem>()->IsChangingRooms() ||
        PC.GetWorld()->GetSubsystem<UTownRestSubsystem>()->IsAsleep() ||
        PC.GetWorld()->GetSubsystem<UTownVisitSubsystem>()->IsArriving() || PC.IsNaming() || PC.IsStyling();
}

// Guests leave things behind only where the host lets them. Say so instead of ignoring the key.
bool IsSightseeing(const ATownCharacterBase& User)
{
    if (UTownEditPassComponent::Allows(&User)) return false;
    User.GetWorld()->GetSubsystem<UTownFeedback>()->Notify(
        NSLOCTEXT("TownVisit","KeepIt","섬 주인이 편집 권한을 주면 물건을 내려놓을 수 있어요."),TEXT("Full"));
    return true;
}

bool CanPanOutside(const ATownController& PC)
{
    auto* Player=Cast<ATownPlayerCharacter>(PC.GetPawn());
    return Player && PC.GetViewTarget()==Player && !PC.bBagOpen && !PC.IsDecorating() &&
        !PC.IsOnPhone() && !PC.IsReadingCatalog() && !IsArriving(PC) &&
        PC.GetWorld()->GetSubsystem<UTownRoomSubsystem>()->CurrentAddress().IsNone() &&
        !PC.GetWorld()->GetSubsystem<UTownInteractionSubsystem>()->ActivePoint(Player);
}

void StopTool(APawn* Pawn)
{
    if (auto* User=Cast<ATownCharacterBase>(Pawn))
        if (auto* Actions=UWorld::GetSubsystem<UTownInteractionSubsystem>(User->GetWorld())) Actions->StopTool(User);
}

void SetRunning(APawn* Pawn, bool bRun)
{
    auto* User=Cast<ATownCharacterBase>(Pawn);
    if (!User) return;
    auto* ASC=User->GetAbilitySystemComponent();
    if (ASC->HasMatchingGameplayTag(TownTags::Running)==bRun) return;
    if (bRun) ASC->TryActivateAbilityByClass(UTownRunAbility::StaticClass());
    else if (auto* Spec=ASC->FindAbilitySpecFromClass(UTownRunAbility::StaticClass()))
        ASC->CancelAbilityHandle(Spec->Handle);
}
}

void ATownController::SetupInputComponent()
{
    Super::SetupInputComponent();
    auto* Input = CastChecked<UEnhancedInputComponent>(InputComponent);
    TownMapping = NewObject<UInputMappingContext>(this);
    auto Map = [this](FKey Key)
    {
        auto* Action = NewObject<UInputAction>(TownMapping);
        Action->ValueType = EInputActionValueType::Boolean;
        TownMapping->MapKey(Action, Key);
        return Action;
    };
    for (const FKey& Key : { EKeys::W, EKeys::A, EKeys::S, EKeys::D })
    {
        const FVector Direction = Key == EKeys::W ? FVector::ForwardVector :
            Key == EKeys::S ? -FVector::ForwardVector :
            Key == EKeys::D ? FVector::RightVector : -FVector::RightVector;
        Input->BindAction(Map(Key), ETriggerEvent::Triggered, this, &ATownController::Move, Direction);
    }
    Input->BindAction(Map(EKeys::E), ETriggerEvent::Started, this, &ATownController::UseTool);
    Input->BindAction(Map(EKeys::F), ETriggerEvent::Started, this, &ATownController::Interact);
    Input->BindAction(Map(EKeys::I), ETriggerEvent::Started, this, &ATownController::ToggleBag);
    Input->BindAction(Map(EKeys::P), ETriggerEvent::Started, this, &ATownController::TogglePhone);
    Input->BindAction(Map(EKeys::G), ETriggerEvent::Started, this, &ATownController::ToggleCatalog);
    for (const FKey& Key : {EKeys::B,EKeys::R,EKeys::X,EKeys::Home,EKeys::Escape,EKeys::MouseScrollUp,EKeys::MouseScrollDown})
        Input->BindAction(Map(Key),ETriggerEvent::Started,this,&ATownController::DecorationKey,Key);
    if (auto* Enhanced = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
        Enhanced->AddMappingContext(TownMapping, 0);
}

void ATownController::BeginPlay()
{
    Super::BeginPlay();
    if (!IsLocalController()) return;
    bShowMouseCursor = true;
    bEnableClickEvents = true;
    SetInputMode(FInputModeGameAndUI().SetHideCursorDuringCapture(false));
    GetWorld()->GetSubsystem<UTownRoomSubsystem>()->OnSetOut.AddUObject(this,&ThisClass::PutAway);
    // Nothing stays lit over the night.
    GetWorld()->GetSubsystem<UTownRestSubsystem>()->OnNight.AddUObject(this,&ThisClass::PutAway);
}

void ATownController::ClientWasKicked_Implementation(const FText& Reason)
{
    GetGameInstance()->GetSubsystem<UTownSessionSubsystem>()->Leave(Reason);
}

void ATownController::PutAway()
{
    // Keeps what has been typed so far.
    if (auto* Field=ULocalPlayer::GetSubsystem<UTownNameField>(GetLocalPlayer())) Field->Finish();
    if (IsNaming()) NameDesk()->Close();
    if (IsStyling()) Fitting()->Close();
    if (IsReadingCatalog()) CatalogView()->Close();
    if (IsOnPhone()) Phone()->Close();
    if (IsDecorating()) Decorator()->Finish();
    bBagOpen=false;
    bMovingStack=false;
}

void ATownController::EndPlay(const EEndPlayReason::Type Reason)
{
    SetRunning(GetPawn(),false);
    if (auto* View=ULocalPlayer::GetSubsystem<UTownLookAround>(GetLocalPlayer())) View->Reset();
    if (IsReadingCatalog()) CatalogView()->Close();
    if (IsOnPhone()) Phone()->Close();
    if (IsDecorating()) Decorator()->Finish();
    if (IsNaming()) NameDesk()->Close();
    if (IsStyling()) Fitting()->Close();
    if (auto* Field=ULocalPlayer::GetSubsystem<UTownNameField>(GetLocalPlayer())) Field->Finish();
    if (auto* Enhanced = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
        Enhanced->RemoveMappingContext(TownMapping);
    Super::EndPlay(Reason);
}

void ATownController::OnUnPossess()
{
    StopTool(GetPawn());
    SetRunning(GetPawn(),false);
    if (auto* View=ULocalPlayer::GetSubsystem<UTownLookAround>(GetLocalPlayer())) View->Reset();
    if (IsReadingCatalog()) CatalogView()->Close();
    if (IsOnPhone()) Phone()->Close();
    if (IsDecorating()) Decorator()->Finish();
    if (IsStyling()) Fitting()->Close();
    if (auto* Manager = UWorld::GetSubsystem<UTownInteractionSubsystem>(GetWorld()))
        Manager->CancelFor(Cast<ATownCharacterBase>(GetPawn()));
    Super::OnUnPossess();
}

UTownCatalogView* ATownController::CatalogView() const
{
    return ULocalPlayer::GetSubsystem<UTownCatalogView>(GetLocalPlayer());
}

bool ATownController::IsReadingCatalog() const
{
    auto* View=CatalogView();
    return View && View->IsOpen();
}

void ATownController::ToggleCatalog()
{
    StopTool(GetPawn());
    if (auto* View=CatalogView())
    {
        if (View->IsOpen()) View->Close();
        else if (!IsArriving(*this)) View->Open(this);
    }
}

UTownNameDesk* ATownController::NameDesk() const
{
    return ULocalPlayer::GetSubsystem<UTownNameDesk>(GetLocalPlayer());
}

bool ATownController::IsNaming() const
{
    auto* Desk=NameDesk();
    return Desk && Desk->IsOpen();
}

UTownStyleDesk* ATownController::StyleDesk() const
{
    return ULocalPlayer::GetSubsystem<UTownStyleDesk>(GetLocalPlayer());
}

UTownWardrobeDesk* ATownController::WardrobeDesk() const
{
    return ULocalPlayer::GetSubsystem<UTownWardrobeDesk>(GetLocalPlayer());
}

UTownBoutiqueDesk* ATownController::BoutiqueDesk() const
{
    return ULocalPlayer::GetSubsystem<UTownBoutiqueDesk>(GetLocalPlayer());
}

UTownFittingDesk* ATownController::Fitting() const
{
    for (UTownFittingDesk* Desk : {static_cast<UTownFittingDesk*>(StyleDesk()),static_cast<UTownFittingDesk*>(WardrobeDesk()),static_cast<UTownFittingDesk*>(BoutiqueDesk())})
        if (Desk && Desk->IsOpen()) return Desk;
    return nullptr;
}

UTownPhoneView* ATownController::Phone() const
{
    return ULocalPlayer::GetSubsystem<UTownPhoneView>(GetLocalPlayer());
}

bool ATownController::IsOnPhone() const
{
    auto* View=Phone();
    return View && View->IsOpen();
}

void ATownController::TogglePhone()
{
    StopTool(GetPawn());
    auto* View=Phone();
    if (!View || IsArriving(*this)) return;
    if (IsReadingCatalog()) CatalogView()->Close();
    if (View->IsOpen()) View->Close();
    else View->Open(this);
}

UTownDecorator* ATownController::Decorator() const
{
    return ULocalPlayer::GetSubsystem<UTownDecorator>(GetLocalPlayer());
}

bool ATownController::IsDecorating() const
{
    auto* Mode=Decorator();
    return Mode && Mode->Active();
}

void ATownController::PlayerTick(float DeltaSeconds)
{
    Super::PlayerTick(DeltaSeconds);
    if (!bMovedThisFrame) SetRunning(GetPawn(),false);
    bMovedThisFrame=false;
    if (!IsArriving(*this)) NameDesk()->AskOnce(this);
    // Tests are not interrupted.
    if (!GIsAutomationTesting && !IsArriving(*this)) StyleDesk()->Welcome(this);
    if (IsStyling()) Fitting()->Update(DeltaSeconds);
    if (auto* View=ULocalPlayer::GetSubsystem<UTownLookAround>(GetLocalPlayer()); View && View->Active())
    {
        if (!CanPanOutside(*this)) View->Reset();
        else
        {
            int32 Width,Height;
            GetViewportSize(Width,Height);
            FVector2D Point;
            TOptional<FVector2D> Pointer;
            if (PointerPosition(Point)) Pointer=Point;
            View->Update(DeltaSeconds,Pointer,Height);
        }
    }
    if (IsDecorating() && !IsReadingCatalog()) Decorator()->Update(DeltaSeconds);
}

void ATownController::FlushPressedKeys()
{
    StopTool(GetPawn());
    SetRunning(GetPawn(),false);
    if (auto* View=ULocalPlayer::GetSubsystem<UTownLookAround>(GetLocalPlayer())) View->Reset();
    if (IsDecorating()) Decorator()->StopStroke();
    if (IsStyling()) Fitting()->LetGo();
    Super::FlushPressedKeys();
}

bool ATownController::PointerPosition(FVector2D& Pixel) const
{
#if WITH_DEV_AUTOMATION_TESTS
    if (TestPointer.IsSet())
    {
        Pixel=TestPointer.GetValue();
        return Pixel.X>=0 && Pixel.Y>=0;
    }
#endif
    float X,Y;
    if (!GetMousePosition(X,Y)) return false;
    Pixel={X,Y};
    return true;
}

bool ATownController::InputKey(const FInputKeyEventArgs& Params)
{
    // While a name is being typed, keys pressed after clicking elsewhere belong to the text, not to the village.
    if (auto* Field=ULocalPlayer::GetSubsystem<UTownNameField>(GetLocalPlayer()); Field && Field->IsOpen() &&
        !Params.Key.IsMouseButton() && !Params.Key.IsGamepadKey() && Params.Key!=EKeys::Escape && Params.Event==IE_Pressed)
    {
        Field->Focus();
        return true;
    }
    const bool bRight=Params.Key==EKeys::RightMouseButton;
    if (bRight && !IsDecorating())
    {
        if (auto* View=ULocalPlayer::GetSubsystem<UTownLookAround>(GetLocalPlayer()))
        {
            if (Params.Event==IE_Released) View->Release();
            else if (Params.Event==IE_Pressed && CanPanOutside(*this))
            {
                FVector2D Pixel;
                if (PointerPosition(Pixel) && (!GetHUD() || !GetHUD()->GetHitBoxAtCoordinates(Pixel)))
                    View->Begin(CastChecked<ATownPlayerCharacter>(GetPawn())->Boom,Pixel);
            }
        }
    }
    if ((bRight || Params.Key==EKeys::LeftMouseButton) && IsStyling())
    {
        FVector2D Pixel;
        if (Params.Event==IE_Released) Fitting()->LetGo();
        else if ((Params.Event==IE_Pressed || Params.Event==IE_DoubleClick) && PointerPosition(Pixel) &&
            (!GetHUD() || !GetHUD()->GetHitBoxAtCoordinates(Pixel))) Fitting()->Grab(Pixel);
    }
    if ((bRight || Params.Key==EKeys::LeftMouseButton) && IsDecorating() && !IsReadingCatalog())
    {
        if (Params.Event==IE_Released)
        {
            // The final mouse movement and release can arrive between two player ticks.
            FVector2D Pixel;
            if (PointerPosition(Pixel)) Decorator()->Point(Pixel);
            Decorator()->Release(bRight);
        }
        if (Params.Event==IE_Pressed || Params.Event==IE_DoubleClick)
        {
            FVector2D Pixel;
            if (PointerPosition(Pixel) && (!GetHUD() || !GetHUD()->GetHitBoxAtCoordinates(Pixel)))
            {
                Decorator()->Press(Pixel,bRight);
                return true;
            }
        }
    }
    // Only HUD clicks reach the stock HUD dispatcher during editing.
    return Super::InputKey(Params);
}

void ATownController::DecorationKey(FKey Key)
{
    if (IsNaming())
    {
        if (Key==EKeys::Escape) NameDesk()->Cancel();
        return;
    }
    if (IsStyling())
    {
        if (Key==EKeys::Escape) Fitting()->Back();
        else if (Key==EKeys::MouseScrollUp) Fitting()->Scroll(-1);
        else if (Key==EKeys::MouseScrollDown) Fitting()->Scroll(1);
        return;
    }
    if (IsReadingCatalog())
    {
        if (Key==EKeys::Escape || Key==EKeys::B) CatalogView()->Close();
        else if (Key==EKeys::MouseScrollUp) CatalogView()->Next(-1);
        else if (Key==EKeys::MouseScrollDown) CatalogView()->Next(1);
        return;
    }
    if (IsOnPhone())
    {
        if (Key==EKeys::Escape) Phone()->Back();
        else if (Key==EKeys::MouseScrollUp) Phone()->Next(-1);
        else if (Key==EKeys::MouseScrollDown) Phone()->Next(1);
        if (Key!=EKeys::B) return;
        Phone()->Close();
    }
    auto* Mode=Decorator();
    if (!Mode || IsArriving(*this)) return;
    if (!Mode->Active())
    {
        if (Key==EKeys::Escape || Key==EKeys::B) StopTool(GetPawn());
        auto* User=Cast<ATownCharacterBase>(GetPawn());
        if (Key==EKeys::R && User && !bBagOpen &&
            GetWorld()->GetSubsystem<UTownRoomSubsystem>()->CurrentAddress().IsNone() &&
            !GetWorld()->GetSubsystem<UTownInteractionSubsystem>()->ActivePoint(User) &&
            TownFieldTools::Equipped(*User->GetAbilitySystemComponent())==1 &&
            !User->GetAbilitySystemComponent()->HasMatchingGameplayTag(TownTags::UsingTool))
            GetWorld()->GetSubsystem<UTownGardenSubsystem>()->Cycle();
        if (Key==EKeys::Escape) LeaveVisit();
        if (Key==EKeys::B)
        {
            GetLocalPlayer()->GetSubsystem<UTownOwnerDesk>()->Close();
            Mode->Begin(this);
        }
        return;
    }
    if (Key==EKeys::B || Key==EKeys::Escape) Mode->Finish();
    else if (Key==EKeys::R) Mode->Turn();
    else if (Key==EKeys::X) Mode->Collect();
    else if (Key==EKeys::Home) Mode->CenterView();
    else if (Key==EKeys::MouseScrollUp) Mode->Zoom(1);
    else if (Key==EKeys::MouseScrollDown) Mode->Zoom(-1);
}

void ATownController::Move(FVector Direction)
{
    if (IsReadingCatalog() || IsOnPhone()) return;
    if (IsDecorating())
    {
        Decorator()->Pan(Direction);
        return;
    }
    auto* User = Cast<ATownCharacterBase>(GetPawn());
    if (!User || bBagOpen || IsArriving(*this)) return;
    GetLocalPlayer()->GetSubsystem<UTownOwnerDesk>()->Close();
    GetWorld()->GetSubsystem<UTownInteractionSubsystem>()->CancelFor(User);
    StopTool(User);
    SetRunning(User,IsInputKeyDown(EKeys::LeftShift) || IsInputKeyDown(EKeys::RightShift));
    bMovedThisFrame=true;
    User->AddMovementInput(Direction);
}

void ATownController::UseTool()
{
    auto* User=Cast<ATownCharacterBase>(GetPawn());
    if (!User || bBagOpen || IsReadingCatalog() || IsOnPhone() || IsDecorating() || IsArriving(*this) ||
        GetLocalPlayer()->GetSubsystem<UTownCafeShift>()->IsOpen() ||
        !GetWorld()->GetSubsystem<UTownRoomSubsystem>()->CurrentAddress().IsNone()) return;
    GetWorld()->GetSubsystem<UTownInteractionSubsystem>()->SwingTool(User);
}

void ATownController::Interact()
{
    SetRunning(GetPawn(),false);
    // The same key that ends every other talk.
    if (BoutiqueDesk() && BoutiqueDesk()->IsOpen()) { BoutiqueDesk()->Leave(); return; }
    auto* User = Cast<ATownCharacterBase>(GetPawn());
    if (!User || bBagOpen || IsReadingCatalog() || IsOnPhone() || IsDecorating() || IsArriving(*this)) return;
    if (GetLocalPlayer()->GetSubsystem<UTownOwnerDesk>()->Close()) return;
    if (auto* Shift=GetLocalPlayer()->GetSubsystem<UTownCafeShift>(); Shift->IsOpen()) Shift->Primary();
    else User->GetAbilitySystemComponent()->TryActivateAbilityByClass(UTownInteractAbility::StaticClass());
}

void ATownController::ToggleBag()
{
    StopTool(GetPawn());
    if (IsArriving(*this)) return;
    if (IsReadingCatalog())
    {
        CatalogView()->Close();
        if (bBagOpen) return;
    }
    if (IsOnPhone()) Phone()->Close();
    if (IsDecorating()) Decorator()->Finish();
    LeaveVisit();
    bBagOpen = !bBagOpen;
    bMovingStack = false;
    GetWorld()->GetSubsystem<UTownFeedback>()->Play(TEXT("Bag"),bBagOpen ? 1.f : .85f);
}

bool ATownController::LeaveVisit()
{
    if (GetLocalPlayer()->GetSubsystem<UTownOwnerDesk>()->Close()) return true;
    auto* User = Cast<ATownCharacterBase>(GetPawn());
    auto* Actions = GetWorld()->GetSubsystem<UTownInteractionSubsystem>();
    const auto* Point = User ? Actions->ActivePoint(User) : nullptr;
    return Point && (GetLocalPlayer()->GetSubsystem<UTownServiceVisit>()->Host() || Point->Action==ETownAction::Shop || Point->Action==ETownAction::Craft ||
        Point->Action==ETownAction::Counter || Point->Action==ETownAction::Work) && Actions->CancelFor(User);
}

bool ATownController::HasRod() const
{
    auto* User = Cast<ATownCharacterBase>(GetPawn());
    return User && User->GetAbilitySystemComponent()->HasMatchingGameplayTag(TownTags::Rod);
}

void ATownController::ToggleRod()
{
    auto* User = Cast<ATownCharacterBase>(GetPawn());
    if (!User || !bBagOpen) return;
    if (GetWorld()->GetSubsystem<UTownInteractionSubsystem>()->ToggleRod(User)) bBagOpen = false;
}

void ATownController::ClickBag(FName Button)
{
    auto* User = Cast<ATownCharacterBase>(GetPawn());
    if (!User || GetWorld()->GetSubsystem<UTownRestSubsystem>()->IsAsleep()) return;
    if (IsNaming()) { NameDesk()->Click(Button); return; }
    if (IsStyling()) { Fitting()->Click(Button); return; }
    if (IsReadingCatalog()) { CatalogView()->Click(Button); return; }
    if (Button==TEXT("Phone")) { TogglePhone(); return; }
    if (IsOnPhone()) { Phone()->Click(Button); return; }
    if (Button==TEXT("Catalog")) { ToggleCatalog(); return; }
    if (Button==TEXT("CatalogGifts"))
    {
        if (auto* View=CatalogView()) View->Claim(this);
        return;
    }
    if (Button.GetComparisonIndex()==FName(TEXT("Wake")).GetComparisonIndex())
    {
        GetWorld()->GetSubsystem<UTownRestSubsystem>()->SleepUntil(User,ETownPhase(Button.GetNumber()-1));
        return;
    }
    if (Button == TEXT("Leave"))
    {
        LeaveVisit();
        return;
    }
    if (Button.ToString().StartsWith(TEXT("Shop")) || Button.ToString().StartsWith(TEXT("GuestBuy")))
    {
        GetLocalPlayer()->GetSubsystem<UTownShopVisit>()->Click(Button);
        return;
    }
    if (Button.ToString().StartsWith(TEXT("Svc")))
    {
        GetLocalPlayer()->GetSubsystem<UTownServiceVisit>()->Click(Button);
        return;
    }
    if (Button.ToString().StartsWith(TEXT("Craft")))
    {
        GetLocalPlayer()->GetSubsystem<UTownCraftTable>()->Click(Button);
        return;
    }
    if (Button.ToString().StartsWith(TEXT("Biz")))
    {
        GetLocalPlayer()->GetSubsystem<UTownOwnerDesk>()->Click(Button);
        return;
    }
    if (Button.ToString().StartsWith(TEXT("Cafe")))
    {
        GetLocalPlayer()->GetSubsystem<UTownCafeShift>()->Click(Button);
        return;
    }
    if (Button == TEXT("Bag"))
    {
        ToggleBag();
        return;
    }
    if (Button==TEXT("Decorate"))
    {
        DecorationKey(EKeys::B);
        return;
    }
    if (IsDecorating())
    {
        Decorator()->SelectButton(Button);
        return;
    }
    if (!bBagOpen) return;
    auto* Inventory = User->Inventory.Get();
    auto* Feedback = GetWorld()->GetSubsystem<UTownFeedback>();
    if (Button == TEXT("Sort"))
    {
        Inventory->Organize();
        SelectedSlot = 0;
        bMovingStack = false;
        Feedback->Play(TEXT("Sort"));
        return;
    }
    if (Button == TEXT("Move"))
    {
        bMovingStack = !bMovingStack && !Inventory->GetSlot(SelectedSlot).IsEmpty();
        return;
    }
    if (Button == TEXT("Action"))
    {
        const FName Item = Inventory->GetSlot(SelectedSlot).Item;
        bMovingStack = false;
        if (Item == TownItems::Rod) ToggleRod();
        else if (const auto* Spec=TownItems::Find(Item); Spec && Spec->IsFurniture())
        {
            if (auto* Mode=Decorator()) Mode->Begin(this,SelectedSlot);
        }
        else if (!Item.IsNone() && !IsSightseeing(*User))
        {
            if (User->IsVisitor()) GetWorld()->GetSubsystem<UTownGuestEditSubsystem>()->PutDown(*User,SelectedSlot);
            else GetWorld()->GetSubsystem<UTownHarvestSubsystem>()->PutDown(User,SelectedSlot);
        }
        return;
    }
    for (int32 Index=0; Index<UTownInventoryComponent::Capacity; ++Index)
    {
        if (Button != FName(TEXT("Slot"),Index+1)) continue;
        if (bMovingStack)
        {
            if (Inventory->MoveStack(SelectedSlot,Index)) Feedback->Play(TEXT("Sort"));
            bMovingStack = false;
        }
        else if (SelectedSlot==Index)
        {
            const FName Item=Inventory->GetSlot(Index).Item;
            const auto* Spec=TownItems::Find(Item);
            if (Item==TownItems::Rod || (Spec && Spec->IsFurniture())) ClickBag(TEXT("Action"));
            return;
        }
        SelectedSlot = Index;
        return;
    }
}
