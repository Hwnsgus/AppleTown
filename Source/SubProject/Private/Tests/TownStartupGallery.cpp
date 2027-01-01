// Disposable offscreen look at founding, hiring and running a shop. Run in -game -TownNoSave.
#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "AbilitySystemComponent.h"
#include "Business/Startup/TownBusinessSubsystem.h"
#include "Core/GAS/TownInteractAbility.h"
#include "Core/Time/TownClockSubsystem.h"
#include "Core/Wallet/TownWalletComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "HAL/FileManager.h"
#include "Misc/Paths.h"
#include "NPC/Character/TownNPCCharacter.h"
#include "NPC/Schedule/TownRoutineSubsystem.h"
#include "NPC/TownNeighborSubsystem.h"
#include "Object/Building/TownDoor.h"
#include "Player/Character/TownPlayerCharacter.h"
#include "Player/Friendship/TownFriendshipComponent.h"
#include "Player/Input/TownController.h"
#include "Player/UI/TownHUD.h"
#include "TimerManager.h"
#include "UnrealClient.h"
#if WITH_EDITOR
#include "ShaderCompiler.h"
#endif

namespace TownStartupGallery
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
        UE_LOG(LogTemp,Error,TEXT("StartupGallery has no player"));
        FPlatformMisc::RequestExit(false);
        return;
    }
#if WITH_EDITOR
    if (GShaderCompilingManager && GShaderCompilingManager->IsCompiling()) { Later(.4f,true); return; }
#endif
    if (HUD->IsLoadingVillage()) { Later(.3f,true); return; }
    auto* Shop=World->GetSubsystem<UTownBusinessSubsystem>();
    auto* Routines=World->GetSubsystem<UTownRoutineSubsystem>();
    auto* Neighbors=World->GetSubsystem<UTownNeighborSubsystem>();
    const auto Who=[&](const TCHAR* Name){ return Neighbors->ResidentAt(Name); };
    const auto Click=[&](const TCHAR* Name,int32 Index=-1){ PC->ClickBag(Index<0 ? FName(Name) : FName(Name,Index+1)); };
    const auto Meet=[&](const TCHAR* Name){ Click(TEXT("BizStaff")); Click(TEXT("BizMeet"),Neighbors->Residents().IndexOfByKey(Who(Name))); };
    const auto Snap=[&](const TCHAR* Name)
    {
        const auto Folder=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("StartupGallery"));
        IFileManager::Get().MakeDirectory(*Folder,true);
        FScreenshotRequest::RequestScreenshot(Folder/(FString(Name)+TEXT(".png")),true,false);
        Later(.4f);
    };
    switch (Step)
    {
    case 0:
    {
        World->GetSubsystem<UTownClockSubsystem>()->SkipTo(ETownPhase::Afternoon);
        for (auto* Resident : Neighbors->Residents()) Routines->Send(*Resident,ETownErrand::Home,true);
        User->Wallet->Restore(2000);
        TArray<FTownFriendship> Friends;
        const TPair<const TCHAR*,int32> Known[]={{TEXT("Miso"),135},{TEXT("Toto"),40},{TEXT("Nari"),122},{TEXT("Lumi"),75}};
        for (const auto& Entry : Known) { auto& F=Friends.AddDefaulted_GetRef(); F.Resident=Entry.Key; F.Points=Entry.Value; }
        User->Friendship->Restore(Friends);
        for (TActorIterator<ATownDoor> It(World);It;++It)
            if (!It->bExit && It->Address==UTownBusinessSubsystem::Hall)
            {
                FVector Place=It->Landing();
                Place.Z=92;
                User->SetActorLocation(Place,false,nullptr,ETeleportType::TeleportPhysics);
            }
        User->GetAbilitySystemComponent()->TryActivateAbilityByClass(UTownInteractAbility::StaticClass());
        Later(2.5f); break;
    }
    case 1: if (!Shop->IsAtShop(User)) { Later(.3f,true); return; } Snap(TEXT("Empty")); break;
    case 2: Shop->Found(User,TEXT("Bakery"),TEXT("햇살 빵집")); Later(.3f); break;
    case 3: Click(TEXT("BizShop")); Later(.3f); break;
    case 4: Later(2.8f); break;
    case 5: Snap(TEXT("Shop")); break;
    case 6: Click(TEXT("BizStaff")); Later(.3f); break;
    case 7: Snap(TEXT("Staff")); break;
    case 8: Meet(TEXT("Toto")); Later(.5f); break;
    case 9: Snap(TEXT("Wage")); break;
    case 10: Click(TEXT("BizAccept")); Later(2.8f); break;
    case 11: Snap(TEXT("Signed")); break;
    case 12: Click(TEXT("BizBye")); Meet(TEXT("Miso")); Later(.5f); break;
    case 13: Snap(TEXT("Friend")); break;
    case 14: Click(TEXT("BizAccept")); Click(TEXT("BizBye")); Meet(TEXT("Miso")); Click(TEXT("BizEnd")); Later(.3f); break;
    case 15: Snap(TEXT("Ending")); break;
    case 16: Click(TEXT("BizBye")); Click(TEXT("Leave")); Later(2.6f); break;
    case 17: Snap(TEXT("Ready")); break;
    case 18: Click(TEXT("BizOpen")); Later(.3f); break;
    case 19:
        Shop->Seat(*Who(TEXT("Nari")),TEXT("Pie"));
        Shop->Seat(*Who(TEXT("Lumi")),TEXT("Donut"));
        Shop->Seat(*Who(TEXT("Bomi")),TEXT("Loaf"));
        Later(2.6f); break;
    case 20: Snap(TEXT("Open")); break;
    case 21: if (Shop->Sales().Num()) Click(TEXT("BizSale"),Shop->Sales()[0].Id); Later(.6f); break;
    case 22: Snap(TEXT("Serve")); break;
    case 23: Later(2.4f); break;
    case 24: Snap(TEXT("Sold")); break;
    case 25: Later(4.f); break;
    case 26: Click(TEXT("BizClose")); Later(.4f); break;
    case 27: Snap(TEXT("Settled")); break;
    case 28: Click(TEXT("Decorate")); Later(.8f); break;
    case 29: Snap(TEXT("Decorate")); break;
    default:
        UE_LOG(LogTemp,Display,TEXT("StartupGallery finished"));
        FPlatformMisc::RequestExit(false);
    }
}

FAutoConsoleCommandWithWorld Gallery(TEXT("Town.StartupGallery"),TEXT("Capture founding and running a shop in -game -TownNoSave."),
    FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* World)
    {
        if (GIsEditor || !World || World->WorldType!=EWorldType::Game || !World->GetMapName().EndsWith(TEXT("L_Orchard")) ||
            !FParse::Param(FCommandLine::Get(),TEXT("TownNoSave"))) return;
        Stage(World,0);
    }));
}
#endif
