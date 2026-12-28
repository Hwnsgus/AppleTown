// Disposable offscreen look at every kind of fruit tree and the fruit hall. Run in -game -TownNoSave.
#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "AbilitySystemComponent.h"
#include "Core/GAS/TownInteractAbility.h"
#include "Core/Inventory/TownInventoryComponent.h"
#include "Core/Time/TownClockSubsystem.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "HAL/FileManager.h"
#include "Misc/Paths.h"
#include "Object/Building/TownDoor.h"
#include "Object/Collectible/TownAppleTree.h"
#include "Player/Character/TownPlayerCharacter.h"
#include "Player/Input/TownController.h"
#include "Player/UI/TownHUD.h"
#include "TimerManager.h"
#include "Town/Environment/TownGrid.h"
#include "Town/Housing/TownRoomSubsystem.h"
#include "Town/Museum/TownMuseumSubsystem.h"
#include "UnrealClient.h"
#if WITH_EDITOR
#include "ShaderCompiler.h"
#endif

namespace TownFruitGallery
{
void Stage(UWorld* World,int32 Step)
{
    auto* PC=Cast<ATownController>(World->GetFirstPlayerController());
    auto* User=PC ? PC->GetPawn<ATownPlayerCharacter>() : nullptr;
    auto* HUD=PC ? Cast<ATownHUD>(PC->GetHUD()) : nullptr;
    if (!User || !HUD)
    {
        UE_LOG(LogTemp,Error,TEXT("FruitGallery has no player"));
        FPlatformMisc::RequestExit(false);
        return;
    }
    const auto Later=[World](float Delay,int32 Next)
    {
        FTimerHandle Handle;
        World->GetTimerManager().SetTimer(Handle,FTimerDelegate::CreateWeakLambda(World,[World,Next]{ Stage(World,Next); }),Delay,false);
    };
#if WITH_EDITOR
    if (GShaderCompilingManager && GShaderCompilingManager->IsCompiling()) { Later(.4f,Step); return; }
#endif
    if (HUD->IsLoadingVillage()) { Later(.3f,Step); return; }
    auto* Rooms=World->GetSubsystem<UTownRoomSubsystem>();
    const auto Press=[&]{ User->GetAbilitySystemComponent()->TryActivateAbilityByClass(UTownInteractAbility::StaticClass()); };
    const auto Stand=[&](FVector Place,float Yaw)
    {
        Place.Z=92;
        User->SetActorLocationAndRotation(Place,FRotator(0,Yaw,0),false,nullptr,ETeleportType::TeleportPhysics);
    };
    const auto Snap=[&](const FString& Name)
    {
        const auto Folder=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("FruitGallery"));
        IFileManager::Get().MakeDirectory(*Folder,true);
        FScreenshotRequest::RequestScreenshot(Folder/(Name+TEXT(".png")),true,false);
        Later(.4f,Step+1);
    };
    const auto Enter=[&](FName Address,bool bPassage)
    {
        for (TActorIterator<ATownDoor> It(World);It;++It)
            if (!It->bExit && It->bPassage==bPassage && It->Address==Address) Stand(It->Landing(),It->GetActorRotation().Yaw+180);
        Press();
        Later(2.f,Step+1);
    };

    // Four steps for each tree: arrive, look, shake, look at what fell.
    const auto Fruits=UTownMuseumSubsystem::Wanted(TEXT("Fruit"));
    if (const int32 Index=Step/4; Index<Fruits.Num())
    {
        ATownAppleTree* Tree=nullptr;
        for (TActorIterator<ATownAppleTree> It(World);It;++It)
            if (It->Kind==Fruits[Index] && (!Tree || It->GetActorLocation().SizeSquared2D()<Tree->GetActorLocation().SizeSquared2D())) Tree=*It;
        if (!Tree)
        {
            UE_LOG(LogTemp,Error,TEXT("FruitGallery has no tree for %s"),*Fruits[Index].ToString());
            Later(.1f,Step+4-Step%4);
            return;
        }
        const FString Name=TownItems::Find(Fruits[Index])->Art.ToString();
        switch (Step%4)
        {
        case 0:
            World->GetSubsystem<UTownClockSubsystem>()->SkipTo(ETownPhase::Afternoon);
            Stand(Tree->GetActorLocation()+FVector(-150,95,0),180);
            Later(1.6f,Step+1);
            break;
        case 1: Snap(Name+TEXT("Tree")); break;
        case 2: Press(); Later(1.7f,Step+1); break;
        default: Snap(Name+TEXT("Fallen"));
        }
        return;
    }
    switch (Step-Fruits.Num()*4)
    {
    case 0:
        World->GetSubsystem<UTownMuseumSubsystem>()->Restore(Fruits);
        Enter(UTownMuseumSubsystem::Hall,false);
        break;
    case 1: Enter(TEXT("MuseumFruit"),true); break;
    case 2:
        if (Rooms->IsChangingRooms() || Rooms->CurrentAddress()!=TEXT("MuseumFruit")) { Later(.3f,Step); return; }
        Stand(Rooms->CurrentGrid()->GetActorLocation()+FVector(420,0,0),0);
        Later(1.6f,Step+1);
        break;
    case 3: Snap(TEXT("Hall")); break;
    default:
        UE_LOG(LogTemp,Display,TEXT("FruitGallery finished"));
        FPlatformMisc::RequestExit(false);
    }
}

FAutoConsoleCommandWithWorld Gallery(TEXT("Town.FruitGallery"),TEXT("Capture the fruit trees in -game -TownNoSave."),
    FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* World)
    {
        if (GIsEditor || !World || World->WorldType!=EWorldType::Game || !World->GetMapName().EndsWith(TEXT("L_Orchard")) ||
            !FParse::Param(FCommandLine::Get(),TEXT("TownNoSave"))) return;
        Stage(World,0);
    }));
}
#endif
