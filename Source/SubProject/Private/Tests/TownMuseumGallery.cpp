// Disposable offscreen look at the museum hall and its three wings. Run in -game -TownNoSave.
#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "AbilitySystemComponent.h"
#include "Core/GAS/TownInteractAbility.h"
#include "Core/Interaction/TownInteractionSubsystem.h"
#include "Core/Inventory/TownInventoryComponent.h"
#include "Core/Time/TownClockSubsystem.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "HAL/FileManager.h"
#include "Misc/Paths.h"
#include "NPC/Personality/TownResidentData.h"
#include "NPC/Service/TownServiceNPC.h"
#include "Object/Building/TownDoor.h"
#include "Object/Collectible/TownPickup.h"
#include "Player/Catalog/TownCatalogView.h"
#include "Player/Character/TownPlayerCharacter.h"
#include "Player/Decoration/TownDecorator.h"
#include "Player/Input/TownController.h"
#include "Player/UI/TownHUD.h"
#include "TimerManager.h"
#include "Town/Decoration/TownDecorationSubsystem.h"
#include "Town/Environment/TownGrid.h"
#include "Town/Harvest/TownHarvestSubsystem.h"
#include "Town/Housing/TownRoomSubsystem.h"
#include "Town/Museum/TownExhibit.h"
#include "Town/Museum/TownMuseumSubsystem.h"
#include "UnrealClient.h"
#if WITH_EDITOR
#include "ShaderCompiler.h"
#endif

namespace TownMuseumGallery
{
void Stage(UWorld* World,int32 Step)
{
    using namespace TownItems;
    auto* PC=Cast<ATownController>(World->GetFirstPlayerController());
    auto* User=PC ? PC->GetPawn<ATownPlayerCharacter>() : nullptr;
    auto* HUD=PC ? Cast<ATownHUD>(PC->GetHUD()) : nullptr;
    const auto Later=[World,Step](float Delay,bool Repeat=false)
    {
        FTimerHandle Handle;
        World->GetTimerManager().SetTimer(Handle,FTimerDelegate::CreateWeakLambda(World,[World,Step,Repeat]
            { Stage(World,Repeat ? Step : Step+1); }),Delay,false);
    };
    if (!User || !HUD)
    {
        UE_LOG(LogTemp,Error,TEXT("MuseumGallery has no player"));
        FPlatformMisc::RequestExit(false);
        return;
    }
#if WITH_EDITOR
    if (GShaderCompilingManager && GShaderCompilingManager->IsCompiling()) { Later(.4f,true); return; }
#endif
    if (HUD->IsLoadingVillage()) { Later(.3f,true); return; }
    auto* Rooms=World->GetSubsystem<UTownRoomSubsystem>();
    auto* Layout=World->GetSubsystem<UTownDecorationSubsystem>();
    auto* Museum=World->GetSubsystem<UTownMuseumSubsystem>();
    const auto Click=[&](const TCHAR* Name,int32 Index=-1){ PC->ClickBag(Index<0 ? FName(Name) : FName(Name,Index+1)); };
    const auto Press=[&]{ User->GetAbilitySystemComponent()->TryActivateAbilityByClass(UTownInteractAbility::StaticClass()); };
    const auto Stand=[&](FVector Place,float Yaw=180)
    {
        Place.Z=92;
        User->SetActorLocationAndRotation(Place,FRotator(0,Yaw,0),false,nullptr,ETeleportType::TeleportPhysics);
    };
    const auto Local=[&](float X,float Y,float Yaw=180){ Stand(Rooms->CurrentGrid()->GetActorLocation()+FVector(X,Y,0),Yaw); };
    const auto Door=[&](FName Address,bool bPassage,float Back)
    {
        for (TActorIterator<ATownDoor> It(World);It;++It)
            if (!It->bExit && It->bPassage==bPassage && It->Address==Address) Stand(It->Landing()-It->GetActorForwardVector()*Back,It->GetActorRotation().Yaw+180);
    };
    const auto Put=[&](FName Item,FIntPoint Cell,uint8 Turns=0)
    {
        User->Inventory->TryAdd(Item);
        const auto Result=Layout->Place(User,User->Inventory->FindSlot(Item),{Item,Cell,Turns});
        if (Result!=ETownEditResult::Ok) UE_LOG(LogTemp,Error,TEXT("MuseumGallery cannot place %s: %s"),*Item.ToString(),*TownDecoration::Explain(Result).ToString());
    };
    const auto Snap=[&](const TCHAR* Name)
    {
        const auto Folder=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("MuseumGallery"));
        IFileManager::Get().MakeDirectory(*Folder,true);
        FScreenshotRequest::RequestScreenshot(Folder/(FString(Name)+TEXT(".png")),true,false);
        Later(.4f);
    };
    const auto At=[&](FName Address){ return !Rooms->IsChangingRooms() && Rooms->CurrentAddress()==Address; };
    const FName Hall=UTownMuseumSubsystem::Hall,Fruits=TEXT("MuseumFruit"),Fishes=TEXT("MuseumFish"),Fossils=TEXT("MuseumFossil");
    switch (Step)
    {
    case 0:
    {
        World->GetSubsystem<UTownClockSubsystem>()->SkipTo(ETownPhase::Afternoon);
        FVector Place=User->GetActorLocation()+FVector(150,-120,0);
        for (const FName Item : UTownMuseumSubsystem::Wanted(TEXT("Fossil")))
        {
            Place.Z=12;
            World->GetSubsystem<UTownHarvestSubsystem>()->SpawnItem(Item,Place,Place,0.f,true);
            Place.Y+=75;
        }
        Later(1.5f); break;
    }
    case 1: Snap(TEXT("Lawn")); break;
    case 2: World->GetSubsystem<UTownInteractionSubsystem>()->ToggleRod(User); Stand(FVector(3558,30,0),0); Later(1.4f); break;
    case 3: Press(); Press(); Later(1.1f); break;
    case 4: Snap(TEXT("SeaFishing")); break;
    case 5:
        World->GetSubsystem<UTownInteractionSubsystem>()->CancelFor(User);
        World->GetSubsystem<UTownInteractionSubsystem>()->ToggleRod(User); Later(.3f); break;
    case 6: Door(Hall,false,0); Press(); Later(2.f); break;
    case 7:
        if (!At(Hall)) { Later(.3f,true); return; }
        for (const FName Item : {Apple,Carp,Koi,Shell,FossilAmmonite,FossilTooth,FossilEgg}) User->Inventory->TryAdd(Item);
        Local(-150,0); Later(1.2f); break;
    case 8: Snap(TEXT("Hall")); break;
    case 9: for (TActorIterator<ATownServiceNPC> It(World);It;++It) if (It->Profile && It->Profile->Id==TEXT("Beodeul")) Stand(It->GetActorLocation()+It->GetActorForwardVector()*165+It->GetActorRightVector()*72,0);
        Press(); Later(.6f); break;
    case 10: Click(TEXT("SvcJob"),int32(ETownService::Museum)); Click(TEXT("SvcPart"),2); Click(TEXT("SvcGive"),UTownMuseumSubsystem::Wanted().Find(FossilEgg)); Later(2.8f); break;
    case 11: Snap(TEXT("Donate")); break;
    case 12: Click(TEXT("SvcPart"),1); Later(.3f); break;
    case 13: Snap(TEXT("DonateFish")); break;
    case 14: PC->LeaveVisit(); Museum->Restore(UTownMuseumSubsystem::Wanted()); Door(Fruits,true,0); Later(.8f); break;
    case 15: Snap(TEXT("PassageFruit")); break;
    case 16: Door(Fruits,true,0); Press(); Later(2.f); break;
    case 17: if (!At(Fruits)) { Later(.3f,true); return; } Snap(TEXT("FruitArrive")); break;
    case 18:
        Put(PlushApple,{9,16}); Put(AppleBasket,{10,16}); Put(AppleCart,{14,16}); Put(Bench,{11,18},2); Put(Planter,{8,16}); Put(PlushApple,{13,16});
        Local(-560,130); Later(1.6f); break;
    case 19: Snap(TEXT("FruitRoom")); break;
    case 20: Local(850,-800); Later(1.6f); break;
    case 21: Snap(TEXT("FruitCorner")); break;
    case 22: Door(Hall,true,0); Press(); Later(2.f); break;
    case 23: if (!At(Hall)) { Later(.3f,true); return; } Door(Fishes,true,0); Press(); Later(2.f); break;
    case 24: if (!At(Fishes)) { Later(.3f,true); return; } Snap(TEXT("FishArrive")); break;
    case 25:
        Put(PlushKoi,{9,16}); Put(PlushWhale,{10,16}); Put(FishBowl,{14,16}); Put(PlushKoi,{13,16},1); Put(ShellSeat,{8,17},0);
        Local(-560,130); Later(1.6f); break;
    case 26: Snap(TEXT("FishRoom")); break;
    case 27: for (TActorIterator<ATownExhibit> It(World);It;++It) if (It->Item==Koi && FMath::Abs(It->GetActorLocation().Y-Rooms->CurrentGrid()->GetActorLocation().Y)<1200) Stand(It->GetActorLocation()-FVector(110,0,0),0); Press(); Later(1.6f); break;
    case 28: Snap(TEXT("FishLook")); break;
    case 29: World->GetSubsystem<UTownInteractionSubsystem>()->CancelFor(User); Door(Hall,true,0); Later(.3f); break;
    case 30: Press(); Later(2.f); break;
    case 31: if (!At(Hall)) { Later(.3f,true); return; } Door(Fossils,true,0); Later(.8f); break;
    case 32: Snap(TEXT("PassageFossil")); break;
    case 33: Door(Fossils,true,0); Press(); Later(2.f); break;
    case 34: if (!At(Fossils)) { Later(.3f,true); return; } Snap(TEXT("FossilArrive")); break;
    case 35:
        Put(PlushRex,{9,17}); Put(PlushLongneck,{13,17}); Put(HornSkull,{6,16}); Put(PlushRex,{10,17},1);
        Local(-700,60); Later(1.6f); break;
    case 36: Snap(TEXT("FossilRoom")); break;
    case 37: Local(800,700); Later(1.6f); break;
    case 38: Snap(TEXT("FossilCorner")); break;
    case 39: Local(-300,60,0); Later(1.2f); break;
    case 40: Press(); Later(1.f); break;
    case 41: Snap(TEXT("FossilRead")); break;
    case 42: World->GetSubsystem<UTownInteractionSubsystem>()->CancelFor(User); Local(330,-330); Later(1.6f,false); break;
    case 43: Snap(TEXT("FossilGiant")); break;
    case 44: Local(-700,60); User->Inventory->TryAdd(PlushLongneck); Later(1.2f); break;
    case 45: PC->Decorator()->Begin(PC,User->Inventory->FindSlot(PlushLongneck)); Later(1.f); break;
    case 46: Snap(TEXT("Decorate")); break;
    case 47:
        PC->Decorator()->Finish();
        for (const FName Item : Furniture(ETownFurnitureGroup::Exhibit)) User->Inventory->TryAdd(Item);
        PC->ToggleCatalog(); Click(TEXT("CatalogGroup"),int32(ETownFurnitureGroup::Exhibit)); Later(.8f); break;
    case 48: Snap(TEXT("Catalog")); break;
    case 49: PC->ClickBag(FName(TEXT("CatalogChapter"),3)); Later(.4f); break;
    case 50: Snap(TEXT("BookFish")); break;
    case 51: PC->ClickBag(FName(TEXT("CatalogChapter"),4)); Later(.4f); break;
    case 52: Snap(TEXT("BookFossils")); break;
    case 53:
        PC->ToggleCatalog();
        for (int32 I=User->Inventory->Capacity-1;I>0;--I) while (!User->Inventory->GetSlot(I).IsEmpty() && User->Inventory->GetSlot(I).Item!=Rod) User->Inventory->RemoveAt(I);
        for (const FName Item : {FossilEgg,FossilSkullRex,FossilSkullPara,FossilAmber,Trout,Clown,Tang,Flounder,Eel,Puffer}) User->Inventory->TryAdd(Item,2);
        PC->ToggleBag(); Later(.4f); break;
    case 54: Snap(TEXT("BagFinds")); break;
    default:
        UE_LOG(LogTemp,Display,TEXT("MuseumGallery finished"));
        FPlatformMisc::RequestExit(false);
    }
}

FAutoConsoleCommandWithWorld Gallery(TEXT("Town.MuseumGallery"),TEXT("Capture the museum in -game -TownNoSave."),
    FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* World)
    {
        if (GIsEditor || !World || World->WorldType!=EWorldType::Game || !World->GetMapName().EndsWith(TEXT("L_Orchard")) ||
            !FParse::Param(FCommandLine::Get(),TEXT("TownNoSave"))) return;
        Stage(World,0);
    }));
}
#endif
