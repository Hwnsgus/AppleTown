// Disposable offscreen game route. All selections use the HUD's rendered hit boxes.
#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "AbilitySystemComponent.h"
#include "Core/GAS/TownInteractAbility.h"
#include "Object/Building/TownDoor.h"
#include "Town/Housing/TownRoomSubsystem.h"
#include "Core/Character/TownCharacterBase.h"
#include "Core/Inventory/TownInventoryComponent.h"
#include "Town/Save/TownOrchardSave.h"
#include "TownTestGround.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Player/Decoration/TownDecorationCursor.h"
#include "Player/Decoration/TownDecorator.h"
#include "Player/Input/TownController.h"
#include "Player/UI/TownHUD.h"
#include "Player/UI/TownTray.h"
#include "Town/Decoration/TownDecorationSubsystem.h"
#include "Town/Environment/TownGrid.h"
#include "NPC/Schedule/TownRoutineSubsystem.h"
#include "NPC/TownNeighborSubsystem.h"
#include "TimerManager.h"
#include "UnrealClient.h"
#if WITH_EDITOR
#include "ShaderCompiler.h"
#endif

namespace DecorGallery
{
void Stage(UWorld* World,int32 Step)
{
    auto* PC=Cast<ATownController>(World->GetFirstPlayerController());
    auto* User=PC ? PC->GetPawn<ATownCharacterBase>() : nullptr;
    auto* Layout=World->GetSubsystem<UTownDecorationSubsystem>();
    auto* Grid=Layout->ActiveGrid();
    auto* Rooms=World->GetSubsystem<UTownRoomSubsystem>();
    auto* HUD=PC ? Cast<ATownHUD>(PC->GetHUD()) : nullptr;
    auto* Mode=PC ? PC->Decorator() : nullptr;
    auto Check=[](bool bPassed,const TCHAR* Reason)
    {
        if (!bPassed) UE_LOG(LogTemp,Error,TEXT("DecorGallery %s"),Reason);
        return bPassed;
    };
    auto Later=[World,Step](float Delay,bool Repeat=false)
    {
        FTimerHandle Handle;
        World->GetTimerManager().SetTimer(Handle,FTimerDelegate::CreateWeakLambda(World,[World,Step,Repeat]
            { Stage(World,Repeat ? Step : Step+1); }),Delay,false);
    };
    if (!Check(User && Grid && HUD && Mode,TEXT("Missing player, grid or HUD")))
    {
        FPlatformMisc::RequestExit(false);
        return;
    }
#if WITH_EDITOR
    if (GShaderCompilingManager && GShaderCompilingManager->IsCompiling()) { Later(.4f,true); return; }
#endif
    if (HUD->IsLoadingVillage()) { Later(.4f,true); return; }
    auto* Bag=User->Inventory.Get();
    int32 Width,Height;
    PC->GetViewportSize(Width,Height);
    const float Scale=FMath::Min(Width/1280.f,Height/720.f);
    const float CX=Width*.5f/Scale,CY=Height*.5f/Scale,H=Height/Scale;
    auto Click=[&](float X,float Y)
    {
        if (!HUD->UpdateAndDispatchHitBoxClickEvents({X*Scale,Y*Scale},IE_Pressed))
            UE_LOG(LogTemp,Error,TEXT("DecorGallery HUD miss %f,%f"),X,Y);
    };
    const TownUI::FFurnitureTray Tray(CX,H,Layout->IsIndoors());
    auto Tool=[&](int32 I)
    {
        Click(Tray.X(I)+Tray.ButtonWidth()*.5f,H-74);
    };
    auto Pixel=[&](FIntPoint Cell)
    {
        FVector2D P=FVector2D::ZeroVector;
        Check(PC->ProjectWorldLocationToScreen(Mode->OnScreenGround(Grid->CellCenter(Cell)),P),TEXT("Projection"));
        return P;
    };
    auto Mouse=[&](FIntPoint Cell,bool Right,EInputEvent Event)
    {
        PC->TestPointer=Pixel(Cell);
        PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),
            Right ? EKeys::RightMouseButton : EKeys::LeftMouseButton,Event,FPlatformTime::Cycles64()));
    };
    auto Tap=[&](FIntPoint Cell,bool Right=false)
    {
        Mouse(Cell,Right,IE_Pressed);
        Mouse(Cell,Right,IE_Released);
    };
    auto Place=[&](FIntPoint Cell)
    {
        const auto Item=Mode->Item();
        const auto Rotation=Mode->Rotation();
        Tap(Cell);
        if (Layout->At(Cell)!=FTownFurnishing{Item,Cell,Rotation})
            UE_LOG(LogTemp,Error,TEXT("DecorGallery cannot place %s at %s [%d]"),*Item.ToString(),*Cell.ToString(),int32(Mode->Validity()));
    };
    auto Drag=[&](FIntPoint From,FIntPoint To,bool Right=false)
    {
        Mouse(From,Right,IE_Pressed);
        Mouse(To,Right,IE_Released);
    };
    auto Snap=[&](const TCHAR* Name)
    {
        const auto Folder=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("TownGallery"));
        IFileManager::Get().MakeDirectory(*Folder,true);
        FScreenshotRequest::RequestScreenshot(Folder/(FString(Name)+TEXT(".png")),false,false);
        const auto Scene=Layout->Snapshot();
        UE_LOG(LogTemp,Display,TEXT("DecorGallery %s (%d pieces, %d paths)"),Name,Scene.Furniture.Num(),Scene.Paths.Num());
    };
    // This route uses the rendered tray, inventory buttons and projected floor tiles.
    if (Step>=100)
    {
        if (Rooms->IsChangingRooms()) { Later(.18f,true); return; }
        auto UseDoor=[&](FName Address)
        {
            for (TActorIterator<ATownDoor> It(World);It;++It)
            {
                if (It->Address!=Address || It->bExit!=Address.IsNone()) continue;
                const FVector Where=It->bExit ? It->GetActorLocation()+FVector(74,0,92) : It->Landing();
                User->SetActorLocationAndRotation(Where,FRotator(0,It->bExit ? 180 : 0,0),false,nullptr,ETeleportType::TeleportPhysics);
                Check(User->GetAbilitySystemComponent()->TryActivateAbilityByClass(UTownInteractAbility::StaticClass()),
                    TEXT("Activate door"));
                return;
            }
            Check(false,TEXT("Missing door"));
        };
        auto Done=[&]()
        {
            PC->TestPointer=FVector2D(-1,-1);
            Click(Width/Scale-83,51);
            Check(!Mode->Active() && PC->GetViewTarget()!=User,TEXT("Return to room camera"));
        };
        if (Step>=109 && Step<=112 && !Check(Mode->Active(),TEXT("Expected indoor furniture toolbar")))
        {
            FPlatformMisc::RequestExit(false);
            return;
        }
        switch (Step)
        {
        case 100:
            World->GetSubsystem<UTownOrchardSaveSubsystem>()->OfferFurniture(User);
            PC->TestPointer=FVector2D(-1,-1);
            PC->ClickBag(TEXT("Decorate"));
            Later(.4f); break;
        case 101:
        {
            const FVector Delta(-250,-300,0);
            Mode->Pan(Delta);
            Mode->Update(Delta.Size()/(.74f*1220.f));
            Later(.45f); break;
        }
        case 102:
            Tool(5); Place({55,50});
            Tool(6); Place({57,50});
            Tool(7); Place({59,50});
            PC->TestPointer=FVector2D(-1,-1);
            Later(1.48f); break;
        case 103:
            Snap(TEXT("GardenFurniture"));
            Later(.24f); break;
        case 104:
            Click(Width/Scale-83,51);
            UseDoor(TEXT("Player"));
            Later(1.15f); break;
        case 105:
            Check(Rooms->CurrentAddress()==TEXT("Player") && Layout->IsIndoors(),TEXT("Enter home"));
            PC->ClickBag(TEXT("Bag"));
            Later(.23f); break;
        case 106:
        {
            const int32 Slot=Bag->FindSlot(TownItems::Bed);
            Click(CX-347+(Slot%5)*90,CY-115+(Slot/5)*90);
            Later(.25f); break;
        }
        case 107:
            Check(Bag->GetSlot(PC->SelectedSlot).Item==TownItems::Bed,TEXT("Select bed from room bag"));
            Snap(TEXT("RoomBag"));
            Later(.26f); break;
        case 108:
            Click(CX+233,CY+136);
            Later(.47f); break;
        case 109:
        {
            Check(Mode->Item()==TownItems::Bed && Bag->Count(TownItems::Bed)==7,TEXT("Preview is free"));
            for (int32 Y=0;Y<Grid->Editable.Y;++Y)
                for (int32 X=0;X<Grid->Editable.X;++X)
                {
                    Mode->Point(Pixel({X,Y}));
                    Check(Mode->HasTarget() && Mode->Target().Cell==FIntPoint(X,Y),TEXT("Room floor covered by UI"));
                }
            Place({0,0});
            Tool(Tray.Furniture);
            Mode->Point(Pixel({0,1}));
            Check(Mode->Target()==FTownFurnishing{TownItems::Bed,{0,0},1} &&
                Layout->At({0,0}).Turns==0,TEXT("Rotation preview does not change the original bed"));
            Tap({0,1});
            Check(Layout->At({1,0}).Turns==1,TEXT("Rotate by clicking second bed tile"));
            Tool(Tray.Furniture+1);
            Tap({1,0});
            Check(Layout->At({0,0}).Item.IsNone() && Bag->Count(TownItems::Bed)==7,TEXT("Retrieve rotated bed"));
            Tool(5); Place({1,1});
            Tool(6); Place({3,0});
            Tool(1); Mode->Turn(); Mode->Turn(); Place({4,1});
            Tool(2); Place({0,0});
            Tool(0); Place({0,3});
            Tap({0,3},true);
            Check(Bag->Count(TownItems::Fence)==30,TEXT("Right click indoor fence"));
            Tool(7);
            PC->TestPointer=Pixel({2,5});
            Later(.45f); break;
        }
        case 110:
            Check(Mode->Validity()==ETownEditResult::Reserved,TEXT("Front step remains accessible"));
            Snap(TEXT("RoomBlocked"));
            PC->TestPointer=Pixel({4,3});
            Later(.45f); break;
        case 111:
            Check(Mode->Validity()==ETownEditResult::Ok && Mode->Target()==FTownFurnishing{TownItems::Sofa,{4,3},0},
                TEXT("Projected sofa and tooltip"));
            Snap(TEXT("RoomDecorate"));
            Later(.26f); break;
        case 112:
            Place({4,3});
            Done();
            Later(.8f); break;
        case 113:
            Snap(TEXT("RoomHome"));
            Later(.25f); break;
        case 114:
            UseDoor(NAME_None);
            Later(1.1f); break;
        case 115:
            Check(Layout->At({55,50}).Item==TownItems::Bed && Layout->At({60,50}).Item==TownItems::Sofa &&
                Layout->At({58,50}).Item==TownItems::Desk,TEXT("New furniture still outdoors"));
            UseDoor(TEXT("Miso"));
            Later(1.15f); break;
        case 116:
            Check(Rooms->CurrentAddress()==TEXT("Miso") && Layout->At({0,0}).Item.IsNone(),TEXT("Empty resident room"));
            PC->ClickBag(TEXT("Decorate"));
            Later(.45f); break;
        case 117:
            Tool(0); Place({0,0}); Place({1,0}); Place({2,0});
            Tool(2); Place({3,0});
            Tool(3); Place({0,1});
            Tool(4); Place({2,1});
            Tool(5); Place({6,0});
            Tool(7); Place({5,4});
            Tool(6);
            PC->TestPointer=Pixel({1,4});
            Later(.55f); break;
        case 118:
            Snap(TEXT("RoomResident"));
            Later(.22f); break;
        case 119:
            Done();
            UseDoor(NAME_None);
            Later(1.05f); break;
        case 120:
            UseDoor(TEXT("Business"));
            Later(1.15f); break;
        case 121:
            Check(Rooms->CurrentAddress()==TEXT("Business"),TEXT("Enter hall"));
            PC->ClickBag(TEXT("Decorate"));
            Later(.4f); break;
        case 122:
            Tool(6); Place({1,1}); Place({4,1}); Place({7,1});
            Tool(1); Mode->Turn(); Mode->Turn(); Place({2,2}); Place({5,2}); Place({8,2});
            Tool(7); Place({1,4}); Place({7,4});
            Tool(2); Place({0,0}); Place({9,0});
            Tool(3);
            PC->TestPointer=Pixel({4,0});
            Later(.6f); break;
        case 123:
            Snap(TEXT("RoomHall"));
            Later(.22f); break;
        case 124:
            Done(); UseDoor(NAME_None); Later(1.05f); break;
        case 125:
            UseDoor(TEXT("Player")); Later(1.15f); break;
        case 126:
            Check(Layout->At({1,1}).Item==TownItems::Bed && Layout->At({4,1}).Turns==2 &&
                Layout->At({5,3}).Item==TownItems::Sofa && Layout->Snapshot().Rooms.Num()==3,
                TEXT("Home layout after resident and hall"));
            Snap(TEXT("RoomReturn"));
            Later(.35f); break;
        default:
            UE_LOG(LogTemp,Display,TEXT("RoomGallery complete"));
            FPlatformMisc::RequestExit(false);
        }
        return;
    }
    if (Step>=5 && Step<=14 && !Check(Mode->Active(),TEXT("Edit session closed early")))
    {
        FPlatformMisc::RequestExit(false);
        return;
    }
    switch (Step)
    {
    case 0:
        World->GetSubsystem<UTownOrchardSaveSubsystem>()->OfferFurniture(User);
        ClearMaterials(World); PC->TestPointer=FVector2D(-1,-1); Later(.65f); break;
    case 1: PC->ClickBag(TEXT("Bag")); Later(.25f); break;
    case 2:
    {
        const int32 Slot=Bag->FindSlot(TownItems::Chair);
        Click(CX-347+(Slot%5)*90,CY-115+(Slot/5)*90);
        Later(.25f); break;
    }
    case 3:
        Check(Bag->GetSlot(PC->SelectedSlot).Item==TownItems::Chair,TEXT("Inventory slot"));
        Snap(TEXT("DecorBag")); Later(.26f); break;
    case 4: Click(CX+233,CY+136); Later(.45f); break;
    case 5:
    {
        Check(Mode->Item()==TownItems::Chair && Layout->Snapshot().Furniture.IsEmpty(),TEXT("Preview consumed stock"));
        PC->TestPointer=Pixel({61,48});
        Mode->Update(0);
        Check(Mode->HasTarget() && Mode->Target().Cell==FIntPoint(61,48),TEXT("Mouse target"));
        Snap(TEXT("DecorPreview"));
        Later(.28f); break;
    }
    case 6:
    {
        Click(Tray.Left+Tray.Width-84,H-163);
        Check(Mode->Rotation()==1,TEXT("Rotate preview button"));
        Place({61,48});
        Tap({61,48});
        Check(Bag->Count(TownItems::Chair)==5,TEXT("Duplicate click consumed two chairs"));
        Tool(Tray.Furniture+4);
        Tap({61,48});
        Check(Layout->At({61,48}).Turns==2,TEXT("Rotate after placement"));
        Tool(Tray.Furniture+5);
        Tap({61,48});
        Check(Bag->Count(TownItems::Chair)==6 && Layout->At({61,48}).Item.IsNone(),TEXT("Retrieve"));
        Tool(Tray.Furniture);
        Drag({56,48},{61,48});
        Check(Layout->Snapshot().Paths.Num()==6,TEXT("A fast six-tile stroke left gaps"));
        Drag({61,48},{56,48},true);
        Check(Layout->Snapshot().Paths.IsEmpty(),TEXT("Right-drag erase"));
        Drag({58,46},{61,49});
        Check(Layout->Snapshot().Paths.Num()==7,TEXT("Diagonal path is not continuous"));
        Drag({61,49},{58,46},true);
        Check(Layout->Snapshot().Paths.IsEmpty(),TEXT("Reverse diagonal erase left corner tiles"));
        Mouse({58,48},false,IE_Pressed);
        PC->FlushPressedKeys();
        Mode->Point(Pixel({61,48}));
        Check(Layout->Snapshot().Paths.Num()==1,TEXT("Lost focus must stop a stroke"));
        Tap({58,48},true);
        Mode->Press({CX*Scale,(H-74)*Scale},false);
        Mode->Point(Pixel({60,48}));
        Mode->Release(false);
        Check(Layout->Snapshot().Paths.IsEmpty(),TEXT("Painting leaked through HUD"));
        Mode->Zoom(-2);
        Mode->Pan(-FVector::ForwardVector);
        Mode->Update(255.f/(.74f*1450.f));
        Later(.45f); break;
    }
    case 7:
        Tool(Tray.Furniture);
        Drag({53,46},{53,47});
        Drag({53,47},{61,47});
        Drag({61,46},{61,50});
        Tool(Tray.Furniture+1);
        Drag({61,50},{61,52});
        Drag({62,50},{62,52});
        Drag({59,52},{62,52});
        Tap({60,51});
        Tool(Tray.Furniture+3);
        Tap({60,51});
        Check(Layout->PathAt({60,51})==ETownPath::Grass,TEXT("Eraser button"));
        Tool(Tray.Furniture+2);
        for (int32 Row=50;Row<=52;++Row) Drag({56,Row},{58,Row});
        Check(Layout->PathAt({56,50})==ETownPath::Deck && Layout->PathAt({61,52})==ETownPath::Stone &&
            Layout->PathAt({53,47})==ETownPath::Earth,TEXT("All path materials"));
        Later(.5f); break;
    case 8:
        PC->TestPointer=Pixel({59,50});
        Mode->Update(0);
        Snap(TEXT("DecorPaths")); Later(.22f); break;
    case 9:
        Tool(0);
        Place({57,49}); Place({58,49});
        Mode->Turn();
        Place({63,49}); Place({63,50}); Place({63,51}); Place({63,52});
        Tool(3);
        Place({56,50}); Place({62,48});
        Tool(2);
        Place({58,50}); Place({64,47}); Place({55,48});
        Tool(4); Place({60,49});
        Tool(1); Mode->Turn(); Place({58,51});
        PC->TestPointer=Pixel({58,50});
        Later(1.55f); break;
    case 10:
        Check(Mode->Validity()==ETownEditResult::Occupied,TEXT("Occupied tile preview"));
        Snap(TEXT("DecorBlocked")); Later(.3f); break;
    case 11:
        Tool(1); Mode->Turn(); Mode->Turn(); Mode->Turn();
        PC->TestPointer=Pixel({56,51});
        Later(.4f); break;
    case 12:
    {
        TActorIterator<ATownDecorationCursor> Cursor(World);
        Check(bool(Cursor) && !Cursor->IsHidden() && Mode->HasTarget() && Mode->Target().Cell==FIntPoint(56,51) &&
            Mode->Validity()==ETownEditResult::Ok,TEXT("Full-size sample at the stable pointer"));
        Snap(TEXT("Decorate")); Later(.25f); break;
    }
    case 13:
        Place({56,51});
        PC->TestPointer=FVector2D(-1,-1);
        Mode->HidePointer();
        Later(.35f); break;
    case 14:
        Click(Width/Scale-83,51);
        Check(!Mode->Active() && PC->GetViewTarget()==User,TEXT("Done button and gameplay camera"));
        Later(.65f); break;
    case 15:
        Snap(TEXT("DecorVillage"));
        User->SetActorLocationAndRotation(FVector(-466,-10,92),FRotator(0,180,0),false,nullptr,ETeleportType::TeleportPhysics);
        Later(.7f); break;
    case 16:
        Snap(TEXT("DecorGarden"));
        Later(.45f); break;
    default:
        UE_LOG(LogTemp,Display,TEXT("DecorGallery complete"));
        FPlatformMisc::RequestExit(false);
    }
}
FAutoConsoleCommandWithWorld RoomsGallery(TEXT("Town.RoomGallery"),TEXT("Check indoor editing in -game -TownNoSave."),
    FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* World)
    {
        if (GIsEditor || !World || World->WorldType!=EWorldType::Game ||
            !World->GetMapName().EndsWith(TEXT("L_Orchard")) ||
            !FParse::Param(FCommandLine::Get(),TEXT("TownNoSave"))) return;
        World->GetSubsystem<UTownRoutineSubsystem>()->Stop();
        if (auto* PC=World->GetFirstPlayerController())
            for (const FName Home : {TEXT("Miso"),TEXT("Nari")})
                World->GetSubsystem<UTownNeighborSubsystem>()->OpenHome(PC->GetPawn<ATownCharacterBase>(),Home);
        Stage(World,100);
    }));
FAutoConsoleCommandWithWorld Gallery(TEXT("Town.DecorGallery"),TEXT("Check outdoor editing in -game -TownNoSave."),
    FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* World)
    {
        if (GIsEditor || !World || World->WorldType!=EWorldType::Game ||
            !World->GetMapName().EndsWith(TEXT("L_Orchard")) ||
            !FParse::Param(FCommandLine::Get(),TEXT("TownNoSave"))) return;
        World->GetSubsystem<UTownRoutineSubsystem>()->Stop();
        if (auto* PC=World->GetFirstPlayerController())
            for (const FName Home : {TEXT("Miso"),TEXT("Nari")})
                World->GetSubsystem<UTownNeighborSubsystem>()->OpenHome(PC->GetPawn<ATownCharacterBase>(),Home);
        Stage(World,0);
    }));
}
#endif
