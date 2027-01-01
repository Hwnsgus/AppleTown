#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "HAL/FileManager.h"
#include "Materials/MaterialInterface.h"
#include "Player/UI/TownHUD.h"
#include "TimerManager.h"
#include "Town/Decoration/TownDecorationSubsystem.h"
#include "Town/Environment/TownGrid.h"
#include "Town/Harvest/TownField.h"
#include "Town/Harvest/TownGardenSubsystem.h"
#include "UnrealClient.h"

namespace TownRoseGallery
{
void Shoot(UWorld* World,int32 Step)
{
    auto Later=[World](int32 Next,float Delay)
    {
        FTimerHandle Timer;
        World->GetTimerManager().SetTimer(Timer,FTimerDelegate::CreateWeakLambda(World,
            [World,Next]{ Shoot(World,Next); }),Delay,false);
    };
    auto* PC=World->GetFirstPlayerController();
    auto* HUD=PC ? Cast<ATownHUD>(PC->GetHUD()) : nullptr;
    if (!HUD || HUD->IsLoadingVillage()) { Later(Step,.3f); return; }
    if (Step==0)
    {
        auto* Layout=World->GetSubsystem<UTownDecorationSubsystem>();
        auto* Grid=Layout->IslandGrid();
        FIntPoint Center=FIntPoint::NoneValue;
        for (int32 Y=48;Y<72 && Center==FIntPoint::NoneValue;++Y)
            for (int32 X=52;X<78;++X)
            {
                bool Clear=true;
                for (int32 I=-2;I<=2 && Clear;++I)
                    for (int32 J=-2;J<=3 && Clear;++J)
                        Clear=Layout->FreeSoil({X+I,Y+J});
                if (Clear) { Center={X,Y}; break; }
            }
        if (!Grid || Center==FIntPoint::NoneValue)
        {
            UE_LOG(LogTemp,Error,TEXT("No clearing for roses"));
            FPlatformMisc::RequestExit(false);
            return;
        }
        World->GetSubsystem<UTownClockSubsystem>()->StartAt(FDateTime(2032,5,6,11));
        TArray<FTownPlant> Plants;
        for (int32 Age=0;Age<3;++Age)
        {
            Plants.Add({Center+FIntPoint(Age-1,0),TEXT("Rose"),TownField::Today(World)-Age});
            const FString Name=FString::Printf(TEXT("SM_Rose%d"),Age);
            auto* Mesh=LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/SubProject/Object/Collectible/%s.%s"),*Name,*Name));
            if (Mesh)
            {
                const auto Box=Mesh->GetBoundingBox();
                UE_LOG(LogTemp,Display,TEXT("%s size %s Z %.2f to %.2f material %s"),*Name,
                    *Box.GetSize().ToString(),Box.Min.Z,Box.Max.Z,*GetNameSafe(Mesh->GetMaterial(0)));
            }
        }
        World->GetSubsystem<UTownGardenSubsystem>()->Restore(Plants);
        const FVector Aim=Grid->CellCenter(Center)+FVector(0,0,21);
        const FRotator Angle(-36,0,0);
        auto* Camera=World->SpawnActor<ACameraActor>(Aim-Angle.Vector()*295,Angle);
        Camera->GetCameraComponent()->SetFieldOfView(58);
        PC->SetViewTarget(Camera);
        HUD->bShowHUD=false;
        Later(1,2.f);
    }
    else if (Step==1 || Step==3)
    {
        const auto Folder=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("RoseGallery"));
        IFileManager::Get().MakeDirectory(*Folder,true);
        FScreenshotRequest::RequestScreenshot(Folder/(Step==1 ? TEXT("RoseStages.png") : TEXT("RoseTop.png")),false,false);
        Later(Step+1,1.f);
    }
    else if (Step==2)
    {
        auto* Camera=PC->GetViewTarget();
        const FVector Aim=Camera->GetActorLocation()+Camera->GetActorForwardVector()*295;
        const FRotator Angle(-85,0,0);
        Camera->SetActorLocationAndRotation(Aim-Angle.Vector()*295,Angle);
        Later(3,.8f);
    }
    else
    {
        UE_LOG(LogTemp,Display,TEXT("RoseGallery finished"));
        FPlatformMisc::RequestExit(false);
    }
}

FAutoConsoleCommandWithWorld Gallery(TEXT("Town.RoseGallery"),TEXT("Compare three ages of a planted rose"),
    FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* World)
    {
        if (!GIsEditor && World && World->IsGameWorld() && World->GetMapName().EndsWith(TEXT("L_Orchard"))
            && FParse::Param(FCommandLine::Get(),TEXT("TownNoSave"))) Shoot(World,0);
    }));
}
#endif
