// Disposable offscreen look at a shift in the cafe. Run in -game -TownNoSave.
#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "AbilitySystemComponent.h"
#include "Business/Cafe/TownBrewAbility.h"
#include "Business/Cafe/TownCafeStaffSubsystem.h"
#include "Business/Cafe/TownCafeStockComponent.h"
#include "Business/Cafe/TownCafeSubsystem.h"
#include "Core/GAS/TownInteractAbility.h"
#include "Core/Time/TownClockSubsystem.h"
#include "Engine/World.h"
#include "HAL/FileManager.h"
#include "Misc/Paths.h"
#include "NPC/Character/TownNPCCharacter.h"
#include "NPC/Schedule/TownRoutineSubsystem.h"
#include "NPC/TownNeighborSubsystem.h"
#include "Object/Building/TownCafe.h"
#include "Player/Character/TownPlayerCharacter.h"
#include "Player/Input/TownController.h"
#include "Player/UI/TownHUD.h"
#include "TimerManager.h"
#include "UnrealClient.h"
#if WITH_EDITOR
#include "ShaderCompiler.h"
#endif

namespace TownCafeGallery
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
    auto* Cafe=World->GetSubsystem<UTownCafeSubsystem>();
    if (!User || !HUD || !Cafe->Building())
    {
        UE_LOG(LogTemp,Error,TEXT("CafeGallery has no player or cafe"));
        FPlatformMisc::RequestExit(false);
        return;
    }
#if WITH_EDITOR
    if (GShaderCompilingManager && GShaderCompilingManager->IsCompiling()) { Later(.4f,true); return; }
#endif
    if (HUD->IsLoadingVillage()) { Later(.3f,true); return; }
    const auto* Building=Cafe->Building();
    auto* Routines=World->GetSubsystem<UTownRoutineSubsystem>();
    const auto Who=[&](const TCHAR* Name){ return World->GetSubsystem<UTownNeighborSubsystem>()->ResidentAt(Name); };
    const auto Snap=[&](const TCHAR* Name)
    {
        const auto Folder=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("CafeGallery"));
        IFileManager::Get().MakeDirectory(*Folder,true);
        FScreenshotRequest::RequestScreenshot(Folder/(FString(Name)+TEXT(".png")),true,false);
        Later(.4f);
    };
    const auto Stand=[&](FVector Place)
    {
        Place.Z=92;
        User->SetActorLocationAndRotation(Place,FRotator::ZeroRotator,false,nullptr,ETeleportType::TeleportPhysics);
    };
    const auto Press=[&]{ User->GetAbilitySystemComponent()->TryActivateAbilityByClass(UTownInteractAbility::StaticClass()); };
    switch (Step)
    {
    case 0:
        // The employee would take the counter in the afternoon. Their own shift comes last.
        World->GetSubsystem<UTownCafeStaffSubsystem>()->Stop();
        World->GetSubsystem<UTownClockSubsystem>()->SkipTo(ETownPhase::Afternoon);
        Stand(Building->CustomerSpot(1)+FVector(-330,40,0));
        Routines->Send(*Who(TEXT("Lumi")),ETownErrand::Cafe,true);
        Later(1.6f); break;
    case 1: Snap(TEXT("Cafe")); break;
    case 2:
        for (auto* Resident : World->GetSubsystem<UTownNeighborSubsystem>()->Residents()) Routines->Send(*Resident,ETownErrand::Home,true);
        Stand(Building->CustomerSpot(1));
        Press();
        Later(.3f); break;
    case 3: Snap(TEXT("Notice")); break;
    case 4:
        PC->ClickBag(TEXT("CafeBegin"));
        Cafe->Seat(*Who(TEXT("Miso")),TEXT("AppleAde"));
        Cafe->Seat(*Who(TEXT("Toto")),TEXT("Coffee"));
        Cafe->Seat(*Who(TEXT("Nari")),TEXT("Latte"));
        PC->ClickBag(FName(TEXT("CafeCup"),3));
        PC->ClickBag(FName(TEXT("CafeBase"),4));
        PC->ClickBag(FName(TEXT("CafeTop"),3));
        Later(.8f); break;
    case 5: Snap(TEXT("Order")); break;
    case 6: PC->ClickBag(TEXT("CafeMain")); Later(UTownBrewAbility::PourSeconds*.56f); break;
    case 7: Snap(TEXT("Pour")); break;
    case 8: PC->ClickBag(TEXT("CafeMain")); Later(.4f); break;
    case 9: Snap(TEXT("Ready")); break;
    case 10: PC->ClickBag(TEXT("CafeMain")); Later(.5f); break;
    case 11: Snap(TEXT("Paid")); break;
    case 12:
        // A surprise for the next customer.
        PC->ClickBag(FName(TEXT("CafeCup"),3));
        PC->ClickBag(FName(TEXT("CafeBase"),5));
        PC->ClickBag(FName(TEXT("CafeTop"),4));
        PC->ClickBag(TEXT("CafeMain"));
        Later(UTownBrewAbility::PourSeconds+.4f); break;
    case 13: Snap(TEXT("Surprise")); break;
    case 14: PC->ClickBag(TEXT("CafeMain")); Later(3.2f); break;
    case 15: Snap(TEXT("Wrong")); break;
    case 16: PC->LeaveVisit(); Later(.5f); break;
    case 17: Snap(TEXT("Done")); break;
    case 18:
    {
        auto* Staff=World->GetSubsystem<UTownCafeStaffSubsystem>();
        for (auto* Resident : World->GetSubsystem<UTownNeighborSubsystem>()->Residents()) Routines->Send(*Resident,ETownErrand::Home,true);
        Stand(Building->CustomerSpot(1)+FVector(-330,40,0));
        Staff->Restore(TEXT("Miso"),0);
        Staff->Start();
        Later(2.5f); break;
    }
    case 19: Snap(TEXT("Commute")); break;
    case 20:
        if (!World->GetSubsystem<UTownCafeStaffSubsystem>()->IsOnShift()) { Later(.3f,true); return; }
        Cafe->Seat(*Who(TEXT("Toto")),TEXT("Coffee"));
        Stand(Building->CustomerSpot(0));
        Press();
        Later(.3f); break;
    case 21: Snap(TEXT("StaffMenu")); break;
    case 22: PC->ClickBag(FName(TEXT("CafeBuy"),2)); Later(1.f); break;
    case 23:
        if (const auto* Mine=Cafe->OrderOf(User); Mine && Mine->Stage!=ETownOrderStage::Pouring) { Later(.3f,true); return; }
        Later(1.2f); break;
    case 24: Snap(TEXT("StaffPour")); break;
    case 25:
        if (Cafe->OrderOf(User)) { Later(.3f,true); return; }
        Later(.2f); break;
    case 26: Snap(TEXT("StaffServed")); break;
    default:
        UE_LOG(LogTemp,Display,TEXT("CafeGallery finished"));
        FPlatformMisc::RequestExit(false);
    }
}

FAutoConsoleCommandWithWorld Gallery(TEXT("Town.CafeGallery"),TEXT("Capture a shift at the cafe in -game -TownNoSave."),
    FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* World)
    {
        if (GIsEditor || !World || World->WorldType!=EWorldType::Game || !World->GetMapName().EndsWith(TEXT("L_Orchard")) ||
            !FParse::Param(FCommandLine::Get(),TEXT("TownNoSave"))) return;
        Stage(World,0);
    }));
}
#endif
