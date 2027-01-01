// Disposable offscreen look at the stall, the workbench and the new furniture. Run in -game -TownNoSave.
#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "AbilitySystemComponent.h"
#include "Core/Crafting/TownRecipeBookComponent.h"
#include "Core/GAS/TownInteractAbility.h"
#include "Core/Inventory/TownInventoryComponent.h"
#include "TownTestGround.h"
#include "Core/Inventory/TownItems.h"
#include "Core/Time/TownClockSubsystem.h"
#include "Core/Wallet/TownWalletComponent.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "HAL/FileManager.h"
#include "Misc/Paths.h"
#include "NPC/Character/TownNPCCharacter.h"
#include "NPC/Schedule/TownRoutineSubsystem.h"
#include "NPC/TownNeighborSubsystem.h"
#include "Object/Building/TownStall.h"
#include "Object/Collectible/TownPickup.h"
#include "Player/Character/TownPlayerCharacter.h"
#include "Player/Crafting/TownCraftTable.h"
#include "Player/Input/TownController.h"
#include "Player/UI/TownHUD.h"
#include "TimerManager.h"
#include "Town/Decoration/TownDecorationSubsystem.h"
#include "UnrealClient.h"
#if WITH_EDITOR
#include "ShaderCompiler.h"
#endif

namespace TownMarketGallery
{
void Stage(UWorld* World,int32 Step)
{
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
        UE_LOG(LogTemp,Error,TEXT("MarketGallery has no player"));
        FPlatformMisc::RequestExit(false);
        return;
    }
#if WITH_EDITOR
    if (GShaderCompilingManager && GShaderCompilingManager->IsCompiling()) { Later(.4f,true); return; }
#endif
    if (HUD->IsLoadingVillage()) { Later(.3f,true); return; }
    auto* Bag=User->Inventory.Get();
    auto* Layout=World->GetSubsystem<UTownDecorationSubsystem>();
    const auto Snap=[&](const TCHAR* Name)
    {
        const auto Folder=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("MarketGallery"));
        IFileManager::Get().MakeDirectory(*Folder,true);
        FScreenshotRequest::RequestScreenshot(Folder/(FString(Name)+TEXT(".png")),true,false);
        Later(.4f);
    };
    const auto Stand=[&](FVector Place,float Yaw=0)
    {
        Place.Z=92;
        User->SetActorLocationAndRotation(Place,FRotator(0,Yaw,0),false,nullptr,ETeleportType::TeleportPhysics);
    };
    const auto Press=[&]{ User->GetAbilitySystemComponent()->TryActivateAbilityByClass(UTownInteractAbility::StaticClass()); };
    const auto Put=[&](FName Item,FIntPoint Cell)
    {
        if (!Bag->Count(Item)) Bag->TryAdd(Item);
        const auto Result=Layout->Place(User,Bag->FindSlot(Item),{Item,Cell,0});
        if (Result!=ETownEditResult::Ok) UE_LOG(LogTemp,Error,TEXT("MarketGallery cannot place %s: %d"),*Item.ToString(),int32(Result));
    };
    TActorIterator<ATownStall> Stall(World);
    switch (Step)
    {
    case 0:
        for (const FName Item : {TownItems::Branch,TownItems::Stone,TownItems::Flower,TownItems::Shell})
        {
            FString Places;
            for (TActorIterator<ATownPickup> It(World);It;++It)
                if (It->ItemId()==Item) Places+=It->GetActorLocation().ToCompactString()+TEXT(" ");
            UE_LOG(LogTemp,Display,TEXT("MarketGallery %s at %s"),*Item.ToString(),*Places);
        }
        Stand(Stall->Landing()+FVector(-190,-40,0));
        World->GetSubsystem<UTownRoutineSubsystem>()->Send(*World->GetSubsystem<UTownNeighborSubsystem>()->ResidentAt(TEXT("Miso")),ETownErrand::Market,true);
        Later(1.6f); break;
    case 1: Snap(TEXT("Stall")); break;
    case 2: Stand(Stall->Landing()); Press(); Later(.8f); break;
    case 3: Snap(TEXT("Buy")); break;
    case 4: PC->ClickBag(TEXT("ShopOffer_5")); PC->ClickBag(TEXT("ShopOffer_6")); PC->ClickBag(TEXT("ShopOffer_8")); User->Wallet->Restore(45); Later(.5f); break;
    case 5: Snap(TEXT("Bought")); break;
    case 6:
        User->Wallet->Restore(1280);
        Bag->TryAdd(TownItems::Koi,2);
        Bag->TryAdd(TownItems::Apple,7);
        PC->ClickBag(TEXT("ShopSellTab"));
        PC->ClickBag(FName(TEXT("ShopSlot"),Bag->FindSlot(TownItems::Koi)+1));
        Later(3.f); break;
    case 7: Snap(TEXT("Sell")); break;
    case 8:
        PC->LeaveVisit();
        ClearMaterials(World);
        Put(TownItems::Workbench,{58,50});
        Put(TownItems::Table,{61,50});
        Put(TownItems::Stool,{60,50});
        Put(TownItems::Planter,{62,50});
        Put(TownItems::Shelf,{55,50});
        Put(TownItems::Campfire,{61,52});
        for (const FName Item : {TownItems::Branch,TownItems::Stone,TownItems::Flower,TownItems::Shell,TownItems::Plank}) Bag->TryAdd(Item,9);
        User->Recipes->Restore({TownItems::Lamp,TownItems::Planter,TownItems::Campfire});
        Stand(FVector(-480,-60,0));
        Later(1.2f); break;
    case 9: Snap(TEXT("Furniture")); break;
    case 10:
    {
        const auto Where=Layout->PieceTransform(NAME_None,Layout->At({58,50}));
        Stand(Where.GetLocation()+Where.GetUnitAxis(EAxis::X)*105.);
        Press();
        Later(.6f); break;
    }
    case 11: Snap(TEXT("Craft")); break;
    case 12: PC->ClickBag(FName(TEXT("CraftRecipe"),11)); Later(.3f); break;
    case 13: Snap(TEXT("CraftReady")); break;
    case 14:
        PC->ClickBag(TEXT("CraftClear"));
        for (int32 I=0;I<9;++I)
        {
            const FName Item=TownRecipes::Find(TownItems::Bench)->Shape[I];
            if (Item.IsNone()) continue;
            auto* Table=PC->GetLocalPlayer()->GetSubsystem<UTownCraftTable>();
            if (Table->Held()!=Item) Table->Hold(Item);
            Table->Touch(I);
        }
        PC->ClickBag(TEXT("CraftMake"));
        Later(1.f); break;
    case 15: Snap(TEXT("Discovered")); break;
    case 16: PC->LeaveVisit(); PC->ClickBag(TEXT("Decorate")); Later(.6f); break;
    case 17: PC->ClickBag(TEXT("MoreFurniture")); Later(.6f); break;
    case 18: Snap(TEXT("Tray")); break;
    case 19:
        PC->ClickBag(TEXT("Decorate"));
        World->GetSubsystem<UTownClockSubsystem>()->SkipTo(ETownPhase::Evening);
        Stand(FVector(-480,-60,0));
        Later(3.f); break;
    case 20: Snap(TEXT("Evening")); break;
    case 21:
        World->GetSubsystem<UTownClockSubsystem>()->SkipTo(ETownPhase::Morning);
        for (TActorIterator<ATownPickup> It(World);It;++It)
            if (It->ItemId()==TownItems::Shell) { Stand(It->GetActorLocation()+FVector(-60,60,0)); break; }
        Later(2.f); break;
    case 22: Snap(TEXT("Beach")); break;
    default:
        UE_LOG(LogTemp,Display,TEXT("MarketGallery finished"));
        FPlatformMisc::RequestExit(false);
    }
}

FAutoConsoleCommandWithWorld Gallery(TEXT("Town.MarketGallery"),TEXT("Capture the stall and the workbench in -game -TownNoSave."),
    FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* World)
    {
        if (GIsEditor || !World || World->WorldType!=EWorldType::Game || !World->GetMapName().EndsWith(TEXT("L_Orchard")) ||
            !FParse::Param(FCommandLine::Get(),TEXT("TownNoSave"))) return;
        Stage(World,0);
    }));
}
#endif
