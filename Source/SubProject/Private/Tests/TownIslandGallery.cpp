// Disposable offscreen look at islands grown from a seed. Run in -game -TownNoSave.
#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "HAL/FileManager.h"
#include "Misc/Paths.h"
#include "NPC/Schedule/TownRoutineSubsystem.h"
#include "Player/Character/TownPlayerCharacter.h"
#include "Player/Input/TownController.h"
#include "Player/UI/TownHUD.h"
#include "TimerManager.h"
#include "Town/Decoration/TownDecorationSubsystem.h"
#include "Town/Environment/TownGrid.h"
#include "Town/Environment/TownIslandSubsystem.h"
#include "Town/Harvest/TownForageSubsystem.h"
#include "UnrealClient.h"
#if WITH_EDITOR
#include "ShaderCompiler.h"
#endif

namespace TownIslandGallery
{
constexpr int32 Seeds[]={1,7,2027};

void Stage(UWorld* World,int32 Step)
{
    auto* PC=Cast<ATownController>(World->GetFirstPlayerController());
    auto* User=PC ? PC->GetPawn<ATownPlayerCharacter>() : nullptr;
    auto* HUD=PC ? Cast<ATownHUD>(PC->GetHUD()) : nullptr;
    if (!User || !HUD) { FPlatformMisc::RequestExit(false); return; }
    const auto Later=[World,Step](float Delay,bool Repeat=false)
    {
        FTimerHandle Handle;
        World->GetTimerManager().SetTimer(Handle,FTimerDelegate::CreateWeakLambda(World,[World,Step,Repeat]
            { Stage(World,Repeat ? Step : Step+1); }),Delay,false);
    };
#if WITH_EDITOR
    if (GShaderCompilingManager && GShaderCompilingManager->IsCompiling()) { Later(.4f,true); return; }
#endif
    if (HUD->IsLoadingVillage()) { Later(.3f,true); return; }
    const int32 Turn=Step/8;
    if (Turn>=UE_ARRAY_COUNT(Seeds))
    {
        UE_LOG(LogTemp,Display,TEXT("IslandGallery finished"));
        FPlatformMisc::RequestExit(false);
        return;
    }
    auto* Island=World->GetSubsystem<UTownIslandSubsystem>();
    const auto* Grid=World->GetSubsystem<UTownDecorationSubsystem>()->IslandGrid();
    const auto Snap=[&](const TCHAR* Name)
    {
        const auto Folder=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("IslandGallery"));
        IFileManager::Get().MakeDirectory(*Folder,true);
        FScreenshotRequest::RequestScreenshot(Folder/FString::Printf(TEXT("%d_%s.png"),Seeds[Turn],Name),false,false);
        Later(.5f);
    };
    const auto Stand=[&](FIntPoint Cell)
    {
        PC->SetViewTarget(User);
        auto Place=Grid->CellCenter(Cell);
        Place.Z=92;
        User->SetActorLocation(Place,false,nullptr,ETeleportType::TeleportPhysics);
        Later(1.2f);
    };
    const auto& River=Island->Plan().River;
    const auto AtRiver=[&](int32 Along,int32 Away)
    {
        const int32 Across=River.Line[Along/FTownRiverCourse::Reach]+Away;
        return River.bEastward ? FIntPoint(River.Start+Along,Across) : FIntPoint(Across,River.Start+Along);
    };
    switch (Step%8)
    {
    case 0:
    {
        auto* Routines=World->GetSubsystem<UTownRoutineSubsystem>();
        Routines->Stop();
        World->GetSubsystem<UTownForageSubsystem>()->Stop();
        Island->Restore(Seeds[Turn]);
        Routines->Start();
        auto* Above=World->SpawnActor<ACameraActor>(FVector(0,0,26000),FRotator(-90,0,0));
        Above->GetCameraComponent()->SetFieldOfView(28);
        PC->SetViewTarget(Above);
        Later(1.5f);
        break;
    }
    case 1: Snap(TEXT("Above")); break;
    case 2: Stand(Island->Plan().Square); break;
    case 3: Snap(TEXT("Square")); break;
    case 4: Stand(AtRiver(River.Bridges[0]*FTownRiverCourse::Reach+4,0)); break;
    case 5: Snap(TEXT("Bridge")); break;
    case 6: Stand(AtRiver((River.Line.Num()-1)*FTownRiverCourse::Reach-1,-3)); break;
    case 7: Snap(TEXT("Mouth")); break;
    }
}

FAutoConsoleCommandWithWorld Gallery(TEXT("Town.IslandGallery"),TEXT("Capture seeded islands in -game -TownNoSave."),
    FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* World)
    {
        if (GIsEditor || !World || World->WorldType!=EWorldType::Game || !World->GetMapName().EndsWith(TEXT("L_Orchard")) ||
            !FParse::Param(FCommandLine::Get(),TEXT("TownNoSave"))) return;
        Stage(World,0);
    }));
}
#endif
