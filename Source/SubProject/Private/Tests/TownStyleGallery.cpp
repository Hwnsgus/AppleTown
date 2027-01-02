// Everything a player can choose, next to the first line of everything. One picture for each kind. Town.StyleGallery in Tools/Dev/gallery.ps1.
#include "TownStyleSample.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Core/Time/TownClockSubsystem.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "HAL/FileManager.h"
#include "Player/Character/TownPlayerCharacter.h"
#include "Player/Customization/TownStyleComponent.h"
#include "Player/UI/TownHUD.h"
#include "TimerManager.h"
#include "UnrealClient.h"

namespace TownStyleGallery
{
// Two steps for each kind: line up, then the picture.
void Shoot(UWorld* World,int32 Step)
{
    const auto Later=[World](int32 Next,float Delay)
    {
        FTimerHandle Timer;
        World->GetTimerManager().SetTimer(Timer,FTimerDelegate::CreateWeakLambda(World,[World,Next]{ Shoot(World,Next); }),Delay,false);
    };
    auto* PC=World->GetFirstPlayerController();
    auto* HUD=PC ? Cast<ATownHUD>(PC->GetHUD()) : nullptr;
    APawn* Me=PC ? PC->GetPawn() : nullptr;
    if (!HUD || !Me || HUD->IsLoadingVillage()) { Later(Step,.3f); return; }
    if (!Step)
    {
        // While the list has nothing but the original, the one for tests shows that it works.
        if (TownStyles::Options().Num()==int32(ETownStyleKind::Count)) TownStyles::TestOptions()=TownStyleTest::Sample();
        World->GetSubsystem<UTownClockSubsystem>()->SkipTo(ETownPhase::Afternoon);
        HUD->bShowHUD=false;
        Me->SetActorHiddenInGame(true);
    }
    const auto Kind=ETownStyleKind(Step/2);
    if (Kind==ETownStyleKind::Count)
    {
        UE_LOG(LogTemp,Display,TEXT("StyleGallery finished"));
        FPlatformMisc::RequestExit(false);
        return;
    }
    if (Step%2)
    {
        const FString Folder=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("StyleGallery"));
        IFileManager::Get().MakeDirectory(*Folder,true);
        FScreenshotRequest::RequestScreenshot(Folder/FString::Printf(TEXT("Style%02d.png"),Step/2),false,false);
        Later(Step+1,.4f);
        return;
    }
    for (TActorIterator<ATownPlayerCharacter> It(World);It;++It) if (*It!=Me) It->Destroy();
    TArray<FTownStyle> Looks={{}};
    for (const auto& Option : TownStyles::Options())
        if (Option.Kind==Kind && &Option!=&TownStyles::Default(Kind)) Looks.AddDefaulted_GetRef().At(Kind)=Option.Id;
    if (Looks.Num()==1) { Later(Step+2,.01f); return; }
    const FVector Middle=Me->GetActorLocation();
    for (int32 I=0;I<Looks.Num();++I)
    {
        FActorSpawnParameters Params;
        Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
        // Turned a little, so that the side of the head is seen as well.
        auto* Person=World->SpawnActor<ATownPlayerCharacter>(Middle+FVector(0,(I-(Looks.Num()-1)*.5)*120,0),FRotator(0,160,0),Params);
        Person->Style->Show(Looks[I]);
    }
    const FRotator Angle(-12,0,0);
    const double Away=FMath::Max(340.,Looks.Num()*125.);
    auto* Camera=World->SpawnActor<ACameraActor>(Middle+FVector(0,0,5)-Angle.Vector()*Away,Angle);
    Camera->GetCameraComponent()->SetFieldOfView(60);
    PC->SetViewTarget(Camera);
    Later(Step+1,1.f);
}

FAutoConsoleCommandWithWorld Gallery(TEXT("Town.StyleGallery"),TEXT("Everything a player can choose"),
    FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* World)
    {
        if (!GIsEditor && World && World->IsGameWorld() && World->GetMapName().EndsWith(TEXT("L_Orchard"))
            && FParse::Param(FCommandLine::Get(),TEXT("TownNoSave"))) Shoot(World,0);
    }));
}
#endif
