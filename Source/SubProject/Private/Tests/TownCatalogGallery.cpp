// Real HUD hitboxes, projected placements and frame captures. Cannot run on an active profile.
#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "AbilitySystemComponent.h"
#include "Core/Crafting/TownRecipeBookComponent.h"
#include "Core/GAS/TownInteractAbility.h"
#include "Core/Inventory/TownInventoryComponent.h"
#include "Core/Wallet/TownWalletComponent.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/HUDHitBox.h"
#include "NPC/Schedule/TownRoutineSubsystem.h"
#include "Object/Building/TownDoor.h"
#include "Player/Catalog/TownCatalogView.h"
#include "Player/Catalog/TownFurnitureBookComponent.h"
#include "Player/Character/TownPlayerCharacter.h"
#include "Player/Crafting/TownCraftTable.h"
#include "Player/Decoration/TownDecorator.h"
#include "Player/Input/TownController.h"
#include "Player/UI/TownHUD.h"
#include "Town/Decoration/TownDecorationSubsystem.h"
#include "Town/Environment/TownGrid.h"
#include "Town/Housing/TownRoomSubsystem.h"
#include "TownTestGround.h"
#include "TimerManager.h"
#include "UnrealClient.h"
#if WITH_EDITOR
#include "ShaderCompiler.h"
#endif

namespace TownCatalogGallery
{
void Stage(UWorld* World,int32 Step)
{
    using namespace TownItems;
    using EGroup=ETownFurnitureGroup;
    const auto Check=[&](bool bOk,const FString& What)
    {
        if (!bOk) UE_LOG(LogTemp,Error,TEXT("CatalogGallery step %d: %s"),Step,*What);
        return bOk;
    };
    const auto Later=[&](float Delay=.28f,bool Repeat=false)
    {
        FTimerHandle Handle;
        World->GetTimerManager().SetTimer(Handle,FTimerDelegate::CreateWeakLambda(World,[World,Step,Repeat]
            { Stage(World,Repeat ? Step : Step+1); }),Delay,false);
    };
    auto* PC=Cast<ATownController>(World->GetFirstPlayerController());
    auto* User=PC ? PC->GetPawn<ATownPlayerCharacter>() : nullptr;
    auto* HUD=PC ? Cast<ATownHUD>(PC->GetHUD()) : nullptr;
    if (!Check(User && HUD,TEXT("Missing player or HUD"))) { FPlatformMisc::RequestExit(false); return; }
#if WITH_EDITOR
    if (GShaderCompilingManager && GShaderCompilingManager->IsCompiling()) { Later(.55f,true); return; }
#endif
    auto* Rooms=World->GetSubsystem<UTownRoomSubsystem>();
    if (HUD->IsLoadingVillage() || Rooms->IsChangingRooms()) { Later(.45f,true); return; }
    auto* Layout=World->GetSubsystem<UTownDecorationSubsystem>();
    auto* View=PC->CatalogView();
    auto* Book=User->FurnitureBook.Get();
    auto* Bag=User->Inventory.Get();
    auto* Mode=PC->Decorator();
    int32 Width,Height;
    PC->GetViewportSize(Width,Height);
    const float Scale=FMath::Min(Width/1280.f,Height/720.f);
    const float CX=.5f*Width/Scale,CY=.5f*Height/Scale;
    const float X=CX-580,Y=CY-313;
    const auto Key=[&](const FKey& K,EInputEvent Event)
    {
        PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),K,Event,FPlatformTime::Cycles64()));
    };
    const auto Click=[&](float A,float B,FName Id)
    {
        const FVector2D Point(A*Scale,B*Scale);
        const auto* Box=HUD->GetHitBoxAtCoordinates(Point);
        if (Check(Box && Box->GetName()==Id,TEXT("Expected ")+Id.ToString()+TEXT(", hit ")+(Box ? Box->GetName().ToString() : FString(TEXT("nothing")))))
            Check(HUD->UpdateAndDispatchHitBoxClickEvents(Point,IE_Pressed),Id.ToString());
    };
    const auto Group=[&](EGroup Id){ Click(X+102,Y+121+46*int32(Id),FName(TEXT("CatalogGroup"),int32(Id)+1)); };
    const auto CardButton=[](const TCHAR* Name,FName Id){ return FName(Name,Furniture().Find(Id)+1); };
    const auto Card=[&](FName Id)
    {
        const auto List=Furniture(View->Group());
        const int32 Local=List.Find(Id)%View->PerPage;
        const int32 Columns=List.Num()>6 ? 4 : 3;
        const float W=588.f/Columns,H=Columns==4 ? 156.f : 234.f;
        Click(X+252+(Local%Columns+.5f)*W,Y+102+(Local/Columns+.5f)*H,CardButton(TEXT("CatalogCard"),Id));
    };
    const auto Snap=[&](const TCHAR* Name)
    {
        const auto Folder=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("TownGallery"));
        IFileManager::Get().MakeDirectory(*Folder,true);
        FScreenshotRequest::RequestScreenshot(Folder/(FString(TEXT("Catalog"))+Name+TEXT(".png")),false,false);
        UE_LOG(LogTemp,Display,TEXT("CatalogGallery %s %d/%d"),Name,Book->Count(),Furniture().Num());
        Later(.4f);
    };
    const auto Put=[&](FName Id,FIntPoint Cell,uint8 Turns=0)
    {
        if (!Bag->Count(Id)) Check(Bag->TryAdd(Id),TEXT("Bag space for ")+Id.ToString());
        const auto Result=Layout->Place(User,Bag->FindSlot(Id),{Id,Cell,Turns});
        Check(Result==ETownEditResult::Ok,FString::Printf(TEXT("Place %s at %s failed (%d)"),*Id.ToString(),*Cell.ToString(),int32(Result)));
    };
    const auto Place=[&](FName Id,FIntPoint Cell)
    {
        FVector2D P;
        if (!Check(Mode->Active() && Mode->Item()==Id && PC->ProjectWorldLocationToScreen(
            Mode->OnScreenGround(Layout->ActiveGrid()->CellCenter(Cell)),P),TEXT("Placement camera"))) return;
        if (!Check(!HUD->GetHitBoxAtCoordinates(P) && P.X>=0 && P.Y>=0 && P.X<Width && P.Y<Height,
            TEXT("Clear drop target for ")+Id.ToString()+TEXT(" at ")+P.ToString())) return;
        PC->TestPointer=P;
        Key(EKeys::LeftMouseButton,IE_Pressed);
        Key(EKeys::LeftMouseButton,IE_Released);
        PC->TestPointer=FVector2D(-1,-1);
        Check(Layout->At(Cell).Item==Id && Book->Knows(Id),TEXT("Confirmed mouse placement of ")+Id.ToString());
    };
    auto* BenchView=PC->GetLocalPlayer()->GetSubsystem<UTownCraftTable>();
    const float BenchX=CX-460,BenchY=FMath::Max(112.f,CY-280);
    switch (Step)
    {
    case 0:
        World->GetSubsystem<UTownRoutineSubsystem>()->Stop();
        ClearMaterials(World);
        PC->TestPointer=FVector2D(-1,-1);
        Later(.55f); break;
    case 1: Key(EKeys::G,IE_Pressed); Later(); break;
    case 2:
        Key(EKeys::G,IE_Released);
        Check(View->IsOpen() && Book->Count()==0 && !HUD->GetHitBoxWithName(CardButton(TEXT("CatalogOrder"),Fence)),
            TEXT("Sealed first page without actions"));
        Snap(TEXT("Empty")); break;
    case 3: Click(X+721,Y+44,TEXT("CatalogGifts")); Later(.45f); break;
    case 4:
        Check(Book->Count()==9 && View->Selected()==Fence && Bag->Count(Fence)==30,TEXT("Parcel opens in place"));
        Snap(TEXT("Gifts")); break;
    case 5: Group(EGroup::Seat); Later(); break;
    case 6: Card(Deckchair); Later(); break;
    case 7:
        Check(View->Selected()==Deckchair && !Book->Knows(Deckchair),TEXT("Seat still hidden"));
        Snap(TEXT("Before")); break;
    case 8: Check(Bag->TryAdd(Deckchair),TEXT("Receive long chair")); Later(); break;
    case 9:
        Check(View->Selected()==Deckchair && Book->Knows(Deckchair) && View->Selection()==4,TEXT("Same slot unlocked"));
        Snap(TEXT("After")); break;
    case 10: Click(X+970,Y+534,CardButton(TEXT("CatalogOrder"),Deckchair)); Later(); break;
    case 11:
        Check(View->Confirming() && User->Wallet->Balance()==500,TEXT("Price before payment"));
        Snap(TEXT("Confirm")); break;
    case 12: Click(X+910,Y+538,TEXT("CatalogCancel")); Later(); break;
    case 13: Click(X+995,Y+480,CardButton(TEXT("CatalogPlace"),Deckchair)); Later(.75f); break;
    case 14:
        Place(Deckchair,{61,49});
        Check(!Bag->Count(Deckchair),TEXT("Placed last owned copy"));
        Later(.65f); break;
    case 15: Click(CX-596+74,Height/Scale-163,TEXT("Catalog")); Later(); break;
    case 16:
        Check(View->IsOpen() && Mode->Active() && !HUD->GetHitBoxWithName(CardButton(TEXT("CatalogPlace"),Deckchair)),
            TEXT("Still unlocked while installed"));
        Snap(TEXT("Placed")); break;
    case 17: Click(X+970,Y+534,CardButton(TEXT("CatalogOrder"),Deckchair)); Later(); break;
    case 18: Click(X+1040,Y+541,CardButton(TEXT("CatalogConfirm"),Deckchair)); Later(); break;
    case 19:
        Check(Bag->Count(Deckchair)==1 && Book->Count()==10 && User->Wallet->Balance()==300,TEXT("Order from edit mode"));
        Group(EGroup::All); Later(); break;
    case 20: Click(X+660,Y+586,TEXT("CatalogNext")); Later(); break;
    case 21: Click(X+660,Y+586,TEXT("CatalogNext")); Later(); break;
    case 22:
        Check(View->Page()==2 && Book->Count()==10,TEXT("Third sheet still sealed"));
        for (const auto Id : {Oven,Fridge,CoffeeCart,BakeryCase,TeaShelf,Gelato,Washstand,Washer})
            Check(Bag->TryAdd(Id),TEXT("Stock kitchen"));
        Card(CoffeeCart); Later(); break;
    case 23: Snap(TEXT("Pages")); break;
    case 24: Group(EGroup::Kitchen); Later(); break;
    case 25: Card(CoffeeCart); Later(); break;
    case 26: Snap(TEXT("Kitchen")); break;
    case 27:
        Click(X+990,Y+487,CardButton(TEXT("CatalogPlace"),CoffeeCart));
        // Pan the camera south so the patio is clear of the tool tray.
        Mode->Pan(FVector(-1,-.3,0));
        Mode->Update(.34f);
        Later(); break;
    case 28:
        Place(CoffeeCart,{58,50});
        Put(Gelato,{55,50});
        Put(Deckchair,{62,49});
        Put(Citrus,{57,50});
        Put(TulipLight,{60,50});
        Later(.8f); break;
    case 29: Snap(TEXT("GardenEdit")); break;
    case 30: Click(Width/Scale-83,51,TEXT("Decorate")); Later(.7f); break;
    case 31:
        Click(90,Height/Scale-50,TEXT("Bag"));
        Later(); break;
    case 32: Snap(TEXT("Bag")); break;
    case 33: Click(CX-82,CY-201,TEXT("Catalog")); Later(); break;
    case 34:
        Check(View->IsOpen() && PC->bBagOpen,TEXT("Reading from the bag"));
        Click(X+1065,Y+46,TEXT("CatalogClose")); Later(); break;
    case 35:
        Click(CX+330,CY-201,TEXT("Bag"));
        for (TActorIterator<ATownDoor> It(World);It;++It)
        {
            if (It->Address!=TEXT("Player") || It->bExit) continue;
            User->SetActorLocationAndRotation(It->Landing(),FRotator::ZeroRotator,false,nullptr,ETeleportType::TeleportPhysics);
            Check(User->GetAbilitySystemComponent()->TryActivateAbilityByClass(UTownInteractAbility::StaticClass()),TEXT("Open home"));
            break;
        }
        Later(1.3f); break;
    case 36:
        if (!Check(Rooms->CurrentAddress()==TEXT("Player") && Layout->IsIndoors(),TEXT("Home grid")))
        {
            FPlatformMisc::RequestExit(false);
            return;
        }
        // Exercise exactly the same acquisition event for the rest of this disposable showroom.
        for (FName Id : Furniture())
        {
            if (Book->Knows(Id)) continue;
            Check(Bag->TryAdd(Id) && Bag->RemoveAt(Bag->FindSlot(Id)),TEXT("Discover ")+Id.ToString());
        }
        Check(Book->Count()==Furniture().Num() && Bag->TryAdd(MoonBed),TEXT("Complete book"));
        Click(385,Height/Scale-50,TEXT("Catalog")); Later(); break;
    case 37: Group(EGroup::Hobby); Later(); break;
    case 38: Card(Keyboard); Later(); break;
    case 39: Snap(TEXT("Hobby")); break;
    case 40: Group(EGroup::Table); Later(); break;
    case 41: Card(MoonBed); Later(); break;
    case 42: Snap(TEXT("Bed")); break;
    case 43: Click(X+989,Y+488,CardButton(TEXT("CatalogPlace"),MoonBed)); Later(.65f); break;
    case 44:
        Place(MoonBed,{2,0});
        Put(Wardrobe,{0,0});
        Put(Nightstand,{4,0});
        Put(TulipLight,{5,0});
        Put(Gramophone,{0,2});
        Put(ShellSeat,{1,3},3);
        Put(Citrus,{5,2});
        Put(Easel,{5,3},1);
        Put(Table,{1,4});
        Put(StarLantern,{4,3});
        Later(.7f); break;
    case 45: Snap(TEXT("RoomEdit")); break;
    case 46: Click(Width/Scale-85,50,TEXT("Decorate")); Later(1.1f); break;
    case 47: Snap(TEXT("Home")); break;
    case 48:
        Check(!Mode->Active() && Layout->At({3,1}).Item==MoonBed && Layout->Snapshot().Furniture.Num()==6,
            TEXT("Independent indoor and outdoor layouts"));
        Key(EKeys::G,IE_Pressed); Later(); break;
    case 49: Key(EKeys::G,IE_Released); Group(EGroup::All); Later(); break;
    case 50:
        Click(X+658,Y+585,TEXT("CatalogNext")); Later(); break;
    case 51:
        Card(Sewing); Later(); break;
    case 52: Snap(TEXT("Complete")); break;
    case 53: Click(X+414,Y+585,TEXT("CatalogPrev")); Later(); break;
    case 54:
        Check(View->Page()==0 && Book->Count()==TownItems::Furniture().Num(),TEXT("First page again"));
        UE_LOG(LogTemp,Display,TEXT("CatalogGallery finished at %dx%d"),Width,Height);
        FPlatformMisc::RequestExit(false); break;
    // Separate journey without any starter gifts. Learn a pattern on the last page, then actually craft it.
    case 60:
    {
        World->GetSubsystem<UTownRoutineSubsystem>()->Stop();
        ClearMaterials(World);
        Put(Workbench,{58,50});
        const auto Where=Layout->PieceTransform(false,Layout->At({58,50}));
        FVector Front=Where.GetLocation()+Where.GetUnitAxis(EAxis::X)*105.;
        Front.Z=92;
        User->SetActorLocation(Front,false,nullptr,ETeleportType::TeleportPhysics);
        User->Recipes->Learn(Citrus);
        for (const auto& Cost : TownRecipes::Find(Citrus)->Cost()) Check(Bag->TryAdd(Cost.Item,Cost.Quantity),TEXT("Gather ingredients"));
        Later(.65f); break;
    }
    case 61:
        Check(Book->Count()==1 && !Book->Knows(Citrus),TEXT("Only the bench discovered before crafting"));
        Check(User->GetAbilitySystemComponent()->TryActivateAbilityByClass(UTownInteractAbility::StaticClass()),TEXT("Interact with bench"));
        Later(.45f); break;
    case 62:
        Check(BenchView->IsOpen() && BenchView->PageCount()==4,TEXT("Open recipe collection"));
        Click(BenchX+850,BenchY+513,TEXT("CraftNext")); Later(); break;
    case 63: case 64: Click(BenchX+850,BenchY+513,TEXT("CraftNext")); Later(); break;
    case 65:
        Check(BenchView->RecipePage()==3 && !Book->Knows(Citrus),TEXT("Find the fourth sheet"));
        Click(BenchX+684,BenchY+228,FName(TEXT("CraftRecipe"),49)); Later(); break;
    case 66:
        Check(TownRecipes::Match(BenchView->Board())==TownRecipes::Find(Citrus) && !Book->Knows(Citrus),TEXT("Pattern is not an acquisition"));
        Snap(TEXT("Recipe")); break;
    case 67:
        Click(BenchX+474,BenchY+491,TEXT("CraftMake"));
        Check(!Book->Knows(Citrus),TEXT("Still making the pot"));
        Later(1.3f); break;
    case 68:
        Check(Book->Count()==2 && Book->Knows(Citrus) && Bag->Count(Citrus)==1,TEXT("Crafted into the bag and book"));
        Click(BenchX+682,BenchY+513,TEXT("CraftPrev")); Later(); break;
    case 69:
        Check(BenchView->RecipePage()==2,TEXT("Go back one recipe sheet"));
        Click(BenchX+832,BenchY+48,TEXT("Leave")); Later(); break;
    case 70: Key(EKeys::G,IE_Pressed); Later(); break;
    case 71:
        Key(EKeys::G,IE_Released);
        Click(X+126,Y+587,CardButton(TEXT("CatalogRecent"),Citrus)); Later(); break;
    case 72:
        Check(View->Group()==EGroup::Garden && View->Selection()==5,TEXT("Latest jumps to the permanent slot"));
        Later(); break;
    case 73:
        Check(View->Selected()==Citrus && HUD->GetHitBoxWithName(CardButton(TEXT("CatalogPlace"),Citrus)),
            TEXT("Newly crafted plant can be placed"));
        Snap(TEXT("Crafted")); break;
    default:
        UE_LOG(LogTemp,Display,TEXT("CatalogGallery finished at %dx%d"),Width,Height);
        FPlatformMisc::RequestExit(false);
    }
}

FAutoConsoleCommandWithWorld Gallery(TEXT("Town.CatalogGallery"),TEXT("Capture the catalog with -game -TownNoSave."),
    FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* World)
    {
        if (GIsEditor || !World || World->WorldType!=EWorldType::Game ||
            !World->GetMapName().EndsWith(TEXT("L_Orchard")) || !FParse::Param(FCommandLine::Get(),TEXT("TownNoSave"))) return;
        Stage(World,FParse::Param(FCommandLine::Get(),TEXT("TownCraftCheck")) ? 60 : 0);
    }));
}
#endif
