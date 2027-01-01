#include "Player/Decoration/TownDecorator.h"
#include "Player/Catalog/TownFurnitureBookComponent.h"
#include "AbilitySystemComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Core/Audio/TownFeedback.h"
#include "Core/Character/TownCharacterBase.h"
#include "Core/GAS/TownInteractAbility.h"
#include "Core/Interaction/TownInteractionSubsystem.h"
#include "Core/Inventory/TownInventoryComponent.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/HUD.h"
#include "Player/Decoration/TownDecorationCursor.h"
#include "Player/Input/TownController.h"
#include "Player/Phone/TownPhoneView.h"
#include "Player/UI/TownTray.h"
#include "Town/Decoration/TownDecorationSubsystem.h"
#include "Town/Decoration/TownGuestEditSubsystem.h"
#include "Town/Environment/TownGrid.h"
#include "Town/Housing/TownRoomCamera.h"

#define LOCTEXT_NAMESPACE "TownDecorator"

bool UTownDecorator::Begin(ATownController* PC,int32 FromSlot)
{
    if (Active() || !IsValid(PC) || PC->GetLocalPlayer()!=GetLocalPlayer()) return false;
    auto* User=PC->GetPawn<ATownCharacterBase>();
    auto* World=PC->GetWorld();
    auto* Layout=World->GetSubsystem<UTownDecorationSubsystem>();
    if (!User || !Layout->IsAvailable()) return false;
    if (!UTownEditPassComponent::Allows(User))
    {
        World->GetSubsystem<UTownFeedback>()->Notify(TownDecoration::Explain(ETownEditResult::NotAllowed),TEXT("Full"));
        return false;
    }
    auto* Actions=World->GetSubsystem<UTownInteractionSubsystem>();
    if (Actions->ActivePoint(User))
    {
        World->GetSubsystem<UTownFeedback>()->Notify(LOCTEXT("Busy","대화나 낚시를 마치고 꾸며 주세요."),TEXT("Full"));
        return false;
    }
    const FName ItemId=User->Inventory->GetSlot(FromSlot).Item;
    const auto* Spec=TownItems::Find(ItemId);
    if (FromSlot!=INDEX_NONE && (!Spec || !Spec->IsFurniture())) return false;
    auto* View=World->SpawnActor<ATownRoomCamera>();
    if (!View) return false;
    Preview=World->SpawnActor<ATownDecorationCursor>();
    if (!Preview.IsValid())
    {
        View->Destroy();
        return false;
    }
    View->GetCameraComponent()->bConstrainAspectRatio=false;
    View->GetCameraComponent()->SetFieldOfView(62);
    ReturnView=PC->GetViewTarget();
    if (Layout->IsIndoors())
    {
        if (auto* Previous=Cast<ACameraActor>(ReturnView.Get()))
            View->GetCameraComponent()->PostProcessSettings=Previous->GetCameraComponent()->PostProcessSettings;
    }
    Player=User;
    Decoration=Layout;
    Camera=View;
    Controller=PC;
    if (auto* Edits=Abroad())
    {
        PlacedHandle=Edits->OnPlaced.AddUObject(this,&ThisClass::OnPlaced);
        EditedHandle=Edits->OnEdited.AddUObject(this,&ThisClass::OnEdited);
    }
    PC->bBagOpen=false;
    Source=0;
    if (PC->IsOnPhone()) PC->Phone()->Close();
    PC->bMovingStack=false;
    User->ConsumeMovementInputVector();
    User->GetCharacterMovement()->StopMovementImmediately();
    User->GetAbilitySystemComponent()->AddLooseGameplayTag(TownTags::Decorating);
    Movement=FVector::ZeroVector;
    Distance=1220;
    LastSound=-1.;
    CenterView();
    PC->SetViewTarget(View);
    Paving=ETownPath::Earth;
    Choose(ItemId,FromSlot);
    World->GetSubsystem<UTownFeedback>()->Play(TEXT("Bag"),1.15f);
    return true;
}

void UTownDecorator::Finish()
{
    StopStroke();
    if (auto* Edits=Abroad())
    {
        Edits->OnPlaced.Remove(PlacedHandle);
        Edits->OnEdited.Remove(EditedHandle);
    }
    if (auto* User=Player.Get())
    {
        User->GetAbilitySystemComponent()->RemoveLooseGameplayTag(TownTags::Decorating);
        if (Controller.IsValid() && Controller->GetViewTarget()==Camera.Get())
            Controller->SetViewTarget(ReturnView.IsValid() ? ReturnView.Get() : User);
    }
    if (Preview.IsValid()) Preview->Destroy();
    if (Camera.IsValid()) Camera->Destroy();
    Player.Reset();
    Camera.Reset();
    Preview.Reset();
    ReturnView.Reset();
    Controller.Reset();
    Decoration.Reset();
    bPointed=false;
}

void UTownDecorator::Deinitialize()
{
    Finish();
    Super::Deinitialize();
}

UTownGuestEditSubsystem* UTownDecorator::Abroad() const
{
    return Player.IsValid() && Player->IsVisitor() ? Player->GetWorld()->GetSubsystem<UTownGuestEditSubsystem>() : nullptr;
}

bool UTownDecorator::HasShelf() const
{
    return Decoration.IsValid() && Decoration->IsIndoors() && !Abroad();
}

void UTownDecorator::CenterView()
{
    if (!Active()) return;
    Pivot=Player->GetActorLocation();
    const auto* Grid=Decoration->ActiveGrid();
    // A large hall is furnished piece by piece around the player, like the island.
    if (Decoration->IsIndoors() && Grid->Dimensions.GetMax()>LargeRoom) Distance=1700.f;
    else if (Decoration->IsIndoors())
    {
        // Frame the entire floor above the tool tray, including the front corners.
        const int32 ExtraWidth=FMath::Max(0,Grid->Dimensions.X-Grid->Dimensions.Y);
        Distance=Grid->TileCm*(4.7f+1.85f*Grid->Dimensions.Y+.5f*ExtraWidth);
        Pivot=Grid->GetActorLocation()-FVector(.085*Distance,0,0);
    }
    MoveCamera();
}

void UTownDecorator::Zoom(float Steps)
{
    if (!Active()) return;
    Distance=FMath::Clamp(Distance-Steps*115.f,760.f,Decoration->IsIndoors() ? 2240.f : 1580.f);
    MoveCamera();
}

void UTownDecorator::MoveCamera()
{
    const auto* Grid=Decoration->ActiveGrid();
    const auto Start=Grid->EditableStart();
    const FVector Corner=Grid->CellCenter(Start);
    const FVector Far=Grid->CellCenter(Start+Grid->Editable-FIntPoint(1,1));
    Pivot.X=FMath::Clamp(Pivot.X,Far.X,Corner.X);
    Pivot.Y=FMath::Clamp(Pivot.Y,Corner.Y,Far.Y);
    Pivot.Z=Corner.Z;
    const FRotator Angle(Decoration->IsIndoors() ? -54 : -62,0,0);
    Camera->SetActorLocationAndRotation(Pivot-Angle.Vector()*Distance,Angle);
}

void UTownDecorator::Update(float DeltaTime)
{
    if (!Active()) return;
    if (!Player.IsValid() || Controller->GetPawn()!=Player.Get() || !Decoration.IsValid() ||
        !Decoration->IsAvailable() || !UTownEditPassComponent::Allows(Player.Get()) || !Camera.IsValid() || !Preview.IsValid())
    {
        Finish();
        return;
    }
    if (!Movement.IsNearlyZero())
    {
        Pivot+=Movement.GetSafeNormal()*Distance*.74f*DeltaTime;
        MoveCamera();
        Movement=FVector::ZeroVector;
    }
    FVector2D Pixel;
    if (Controller->PointerPosition(Pixel)) Point(Pixel);
    else HidePointer();
}

void UTownDecorator::Choose(FName ItemId,int32 Slot)
{
    HidePointer();
    NoticeUntil=0;
    Tool=ItemId.IsNone() ? (Decoration->IsIndoors() ? ETownBrush::Turn : ETownBrush::Pave) : ETownBrush::Furnish;
    PreferredSlot=Slot;
    Selected=ItemId;
    Turns=0;
    const int32 Kind=Tray().Find(ItemId);
    if (Kind!=INDEX_NONE) Page=Kind/TownUI::FFurnitureTray::PerPage;
}

TArray<FName> UTownDecorator::Tray() const
{
    if (!Player.IsValid() || !Decoration.IsValid()) return {};
    return TownItems::Furniture().FilterByPredicate([this](FName Item)
    {
        return (Source!=2 && Player->Inventory->Count(Item)>0) || (Source!=1 && Decoration->Stored(Player.Get(),Item)>0);
    });
}

int32 UTownDecorator::TrayPages() const
{
    return FMath::Max(1,FMath::DivideAndRoundUp(Tray().Num(),TownUI::FFurnitureTray::PerPage));
}

bool UTownDecorator::UseFurniture(FName ItemId)
{
    if (!Active() || !Player.IsValid()) return false;
    const auto* Book=Player->FindComponentByClass<UTownFurnitureBookComponent>();
    if (!Book || !Book->Knows(ItemId)) return false;
    const int32 Slot=Player->Inventory->FindSlot(ItemId);
    if (!Decoration->Available(Player.Get(),ItemId))
    {
        Result(ETownEditResult::Missing,NAME_None);
        return false;
    }
    Choose(ItemId,Slot);
    return true;
}

void UTownDecorator::SelectButton(FName Button)
{
    if (!Active()) return;
    if (Button==TEXT("TurnPreview")) { Turn(); return; }
    if (Button==TEXT("CenterView")) { CenterView(); return; }
    if (Button==TEXT("MoreFurniture"))
    {
        Page=(TrayPage()+1)%TrayPages();
        return;
    }
    if (Button.GetComparisonIndex()==FName(TEXT("TraySource")).GetComparisonIndex())
    {
        Source=FMath::Clamp(Button.GetNumber()-1,0,HasShelf() ? 2 : 0);
        Page=0;
        return;
    }
    const auto Items=TownItems::Catalog();
    for (int32 I=0;I<Items.Num();++I)
    {
        if (!Items[I].IsFurniture() || Button!=FName(TEXT("BuildItem"),I+1)) continue;
        UseFurniture(Items[I].Id);
        return;
    }
    for (int32 I=0;I<=int32(ETownPath::Deck);++I)
        if (!Decoration->IsIndoors() && Button==FName(TEXT("BuildPath"),I+1))
        {
            Choose(NAME_None,INDEX_NONE);
            Paving=ETownPath(I);
            return;
        }
    if (Button==TEXT("RotateFurniture") || Button==TEXT("StoreFurniture"))
    {
        Choose(NAME_None,INDEX_NONE);
        Tool=Button==TEXT("RotateFurniture") ? ETownBrush::Turn : ETownBrush::Collect;
    }
}

FVector UTownDecorator::OnScreenGround(FVector Ground) const
{
    if (Decoration.IsValid() && Decoration->IsIndoors()) return Ground;
    // Match the curved horizon of M_Orchard on very wide zooms.
    const double CameraX=Controller->PlayerCameraManager->GetCameraLocation().X;
    Ground.Z-=.000105*FMath::Square(FMath::Max(0.,Ground.X-CameraX-1400.));
    return Ground;
}

void UTownDecorator::Point(FVector2D Pixel)
{
    if (!Active()) return;
    int32 Width,Height;
    Controller->GetViewportSize(Width,Height);
    auto* HUD=Controller->GetHUD();
    auto* Grid=Decoration->ActiveGrid();
    FVector Start,Ray;
    if (Pixel.X<0 || Pixel.Y<0 || Pixel.X>=Width || Pixel.Y>=Height ||
        (HUD && HUD->GetHitBoxAtCoordinates(Pixel)) ||
        !Controller->DeprojectScreenPositionToWorld(Pixel.X,Pixel.Y,Start,Ray) || Ray.Z>=-.01)
    {
        HidePointer();
        return;
    }
    const double HeightZ=Grid->GetActorLocation().Z;
    FVector Target=Start+Ray*((HeightZ-Start.Z)/Ray.Z);
    for (int32 I=0;I<4;++I)
    {
        const double Drop=OnScreenGround(Target).Z-Target.Z;
        if (FMath::IsNearlyZero(Drop)) break;
        Target=Start+Ray*((HeightZ+Drop-Start.Z)/Ray.Z);
    }
    const auto Previous=Cell;
    const bool bOnFloor=Grid->WorldToCell(Target,Cell);
    ObjectCell=Cell;
    if (!bPainting && Tool!=ETownBrush::Pave &&
        (Tool==ETownBrush::Turn || Tool==ETownBrush::Collect || !bOnFloor || Decoration->At(Cell).Item.IsNone()))
    {
        // A tall lamp at the back of a room can protrude beyond the floor projection.
        FHitResult Hit;
        if (GetWorld()->LineTraceSingleByChannel(Hit,Start,Target-FVector(0,0,2),ECC_Camera))
        {
            const auto Piece=Decoration->FromActor(Hit.GetActor());
            if (!Piece.Item.IsNone())
            {
                ObjectCell=Piece.Cell;
                if (!bOnFloor) Cell=ObjectCell;
            }
        }
    }
    if (Cell.X<0)
    {
        HidePointer();
        return;
    }
    if (Previous!=Cell) bShowResult=false;
    bPointed=true;
    if (bPainting && LastPainted!=Cell) PaintTo(Cell);
    Refresh();
}

void UTownDecorator::HidePointer()
{
    StopStroke();
    bPointed=false;
    bShowResult=false;
    if (Preview.IsValid()) Preview->SetActorHiddenInGame(true);
}

void UTownDecorator::Refresh()
{
    if (!bPointed) return;
    // Keep a just-placed object or newly cleared patch visible until the pointer changes tile.
    if (bShowResult)
    {
        Preview->SetActorHiddenInGame(true);
        return;
    }
    using E=ETownEditResult;
    UStaticMesh* Mesh=nullptr;
    FTransform Transform=FTransform::Identity;
    Focus={NAME_None,Cell,0};
    if (Tool==ETownBrush::Furnish)
    {
        Focus={Selected,Cell,Turns};
        Rule=Decoration->Available(Player.Get(),Selected) ? Decoration->CanPlace(Focus) : E::Missing;
        if (Rule==E::Ok)
        {
            Mesh=Decoration->FurnitureMesh(Selected);
            Transform=Decoration->Pose(Focus);
            Transform.AddToTranslation(FVector(0,0,5));
        }
    }
    else if (Tool==ETownBrush::Pave)
    {
        const auto Type=bRightStroke ? ETownPath::Grass : Paving;
        Rule=Decoration->CanPaint(Cell,Type);
        if (Rule==E::Ok && Decoration->PathAt(Cell)!=Type)
        {
            Mesh=Decoration->PathMesh(Cell,Type,Transform);
            Transform.AddToTranslation(FVector(0,0,4));
        }
    }
    else
    {
        const auto Existing=Decoration->At(ObjectCell);
        Rule=Existing.Item.IsNone() ? E::Empty : E::Ok;
        if (Rule==E::Ok)
        {
            if (Tool==ETownBrush::Turn)
                Rule=Decoration->PreviewRotation(ObjectCell,Focus);
            else
            {
                Focus=Existing;
                Rule=Decoration->CanTake(Player.Get(),Focus);
            }
        }
    }
    Preview->Show(*Decoration->ActiveGrid(),Focus.Cell,Focus.Size().ComponentMax(FIntPoint(1,1)),Mesh,Transform,Decoration->FurnitureFinish());
}

void UTownDecorator::Press(FVector2D Pixel,bool bRight)
{
    if (!Active() || bPainting) return;
    bShowResult=false;
    Point(Pixel);
    if (!bPointed) return;
    if (Tool==ETownBrush::Pave)
    {
        bPainting=true;
        bRightStroke=bRight;
        LastPainted=Cell;
        ApplyPath(Cell);
    }
    else if (bRight || Tool==ETownBrush::Collect) Collect();
    else if (Tool==ETownBrush::Turn) Turn();
    else
    {
        auto* Bag=Player->Inventory.Get();
        if (Bag->GetSlot(PreferredSlot).Item!=Selected) PreferredSlot=Bag->FindSlot(Selected);
        auto* Edits=Abroad();
        const auto Status=Edits ? Edits->Place(*Player,Focus) : Decoration->Place(Player.Get(),PreferredSlot,Focus);
        if (Status==ETownEditResult::Asked) bShowResult=true;
        else Report(Status,Selected);
    }
    Refresh();
}

void UTownDecorator::Report(ETownEditResult Status,FName ItemId)
{
    Result(Status,TEXT("Land"));
    bShowResult=Status==ETownEditResult::Ok;
    if (!bShowResult) return;
    const int32 Left=Decoration->Available(Player.Get(),ItemId);
    Show(FText::Format(LOCTEXT("Placed","{0} 배치 완료   ·   남은 수량 {1}"),TownItems::Find(ItemId)->Name,Left),false);
    if (!Left && ItemId==Selected && Tool==ETownBrush::Furnish) Tool=ETownBrush::Turn;
}

void UTownDecorator::OnPlaced(ETownEditResult Status,FName ItemId)
{
    if (!Active()) return;
    Report(Status,ItemId);
    Refresh();
}

void UTownDecorator::OnEdited(ETownEdit What,ETownEditResult Status,FName ItemId,bool bOwn)
{
    if (!Active()) return;
    Result(Status,What==ETownEdit::Take ? TEXT("Pickup") : TEXT("Sort"));
    bShowResult=Status==ETownEditResult::Ok;
    if (bShowResult && What==ETownEdit::Rotate) Show(LOCTEXT("Rotated","가구를 90° 돌렸어요."),false);
    if (const auto* Spec=TownItems::Find(ItemId); bShowResult && What==ETownEdit::Take && Spec)
        Show(FText::Format(bOwn ? LOCTEXT("Collected","가방에 담았어요   ·   {0}  +1") :
            LOCTEXT("Returned","친구 창고로 돌려보냈어요   ·   {0}"),Spec->Name),false);
    Refresh();
}

void UTownDecorator::Turn()
{
    if (!Active()) return;
    if (Tool==ETownBrush::Furnish)
    {
        Turns=(Turns+1)%4;
        Result(ETownEditResult::Ok,TEXT("Sort"));
    }
    else if (bPointed && !bPainting && Tool!=ETownBrush::Pave)
    {
        const auto Piece=Decoration->At(ObjectCell);
        if (auto* Edits=Abroad())
        {
            if (const auto Early=Edits->Rotate(*Player,ObjectCell); Early!=ETownEditResult::Asked) Result(Early,TEXT("Sort"));
            return;
        }
        const auto Status=Decoration->Rotate(ObjectCell);
        Result(Status,TEXT("Sort"));
        if (Status==ETownEditResult::Ok)
        {
            ObjectCell=Piece.Cell;
            bShowResult=true;
            Show(LOCTEXT("Rotated","가구를 90° 돌렸어요."),false);
        }
    }
    Refresh();
}

void UTownDecorator::Collect()
{
    if (!Active() || !bPointed || bPainting || Tool==ETownBrush::Pave) return;
    const auto Piece=Decoration->At(ObjectCell);
    if (auto* Edits=Abroad())
    {
        if (const auto Early=Piece.Item.IsNone() ? ETownEditResult::Empty : Edits->Take(*Player,ObjectCell); Early!=ETownEditResult::Asked)
            Result(Early,TEXT("Pickup"));
        return;
    }
    const int32 Held=Player->Inventory->Count(Piece.Item);
    const auto Status=Decoration->Take(Player.Get(),ObjectCell);
    Result(Status,TEXT("Pickup"));
    if (Status==ETownEditResult::Ok)
    {
        bShowResult=true;
        Show(FText::Format(Player->Inventory->Count(Piece.Item)>Held ? LOCTEXT("Collected","가방에 담았어요   ·   {0}  +1") :
            LOCTEXT("Shelved","가방이 꽉 차서 창고에 넣었어요   ·   {0}"),TownItems::Find(Piece.Item)->Name),false);
    }
    Refresh();
}

void UTownDecorator::Release(bool bRight)
{
    if (bPainting && bRight==bRightStroke)
    {
        bShowResult=bRight && Rule==ETownEditResult::Ok;
        StopStroke();
        Refresh();
    }
}

void UTownDecorator::StopStroke()
{
    bPainting=false;
    bRightStroke=false;
}

void UTownDecorator::PaintTo(FIntPoint To)
{
    // Visit the crossed edges in order so rapid strokes leave a four-connected path.
    const FIntPoint Delta=To-LastPainted;
    const int32 W=FMath::Abs(Delta.X),H=FMath::Abs(Delta.Y);
    int32 X=0,Y=0;
    while (X<W || Y<H)
    {
        // On an exact corner, reverse the tie break too. Retracing the stroke erases the same cells.
        const int32 Across=(2*X+1)*H,Down=(2*Y+1)*W;
        if (Across<Down || (Across==Down && Delta.X>0))
        {
            LastPainted.X+=FMath::Sign(Delta.X);
            ++X;
        }
        else
        {
            LastPainted.Y+=FMath::Sign(Delta.Y);
            ++Y;
        }
        ApplyPath(LastPainted);
    }
}

void UTownDecorator::ApplyPath(FIntPoint Tile)
{
    const auto Type=bRightStroke ? ETownPath::Grass : Paving;
    if (Decoration->PathAt(Tile)==Type) return;
    auto Status=Decoration->CanPaint(Tile,Type);
    if (auto* Edits=Abroad())
    {
        // Heard at once. Only a refusal comes back.
        if (Status==ETownEditResult::Ok && Edits->Paint(*Player,Tile,Type)!=ETownEditResult::Asked) Status=ETownEditResult::NotAllowed;
    }
    else Status=Decoration->Paint(Tile,Type);
    if (Status!=ETownEditResult::Ok || GetWorld()->GetTimeSeconds()-LastSound>.085)
        Result(Status,Type==ETownPath::Grass ? TEXT("Leaves") : TEXT("Step"));
}

void UTownDecorator::Result(ETownEditResult Status,FName Sound)
{
    auto* Feedback=GetWorld()->GetSubsystem<UTownFeedback>();
    if (Status==ETownEditResult::Ok)
    {
        NoticeUntil=0;
        Feedback->Play(Sound);
    }
    else
    {
        Show(TownDecoration::Explain(Status),true);
        if (GetWorld()->GetTimeSeconds()-LastSound>.18) Feedback->Play(TEXT("Full"));
    }
    LastSound=GetWorld()->GetTimeSeconds();
}

void UTownDecorator::Show(FText Message,bool bError)
{
    Notice=MoveTemp(Message);
    bWarning=bError;
    NoticeUntil=GetWorld()->GetTimeSeconds()+1.35;
}

FText UTownDecorator::Notification() const
{
    return NoticeUntil>GetWorld()->GetTimeSeconds() ? Notice : FText::GetEmpty();
}

#undef LOCTEXT_NAMESPACE
