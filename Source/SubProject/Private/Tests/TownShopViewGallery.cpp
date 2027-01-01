#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "AbilitySystemComponent.h"
#include "Core/GAS/TownInteractAbility.h"
#include "Core/Time/TownClockSubsystem.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "HAL/FileManager.h"
#include "Object/Building/TownDoor.h"
#include "Player/Character/TownPlayerCharacter.h"
#include "Player/UI/TownHUD.h"
#include "TimerManager.h"
#include "Town/Environment/TownGrid.h"
#include "Town/Housing/TownRoomCamera.h"
#include "Town/Housing/TownRoomSubsystem.h"
#include "UnrealClient.h"

namespace TownShopViewGallery
{
// Same walkable corners as the shop and hub reference pictures, in Unreal coordinates.
struct FSpot { const TCHAR* Name; FVector2D Boutique,Hub; };
const FSpot Spots[]={
    {TEXT("View"),{-65,0},{-65,0}},
    {TEXT("FrontLeft"),{-260,-370},{-150,-460}},
    {TEXT("FrontRight"),{-260,360},{-260,380}},
    {TEXT("BackLeft"),{260,-460},{260,-460}},
    {TEXT("BackRight"),{130,460},{260,460}},
    {TEXT("BehindRack"),{75,310},{0,0}},
};

void Visit(UWorld* World,int32 Trip,int32 Step,double Deadline)
{
    const auto Fail=[&](const TCHAR* Why)
    {
        UE_LOG(LogTemp,Error,TEXT("ShopViewGallery trip %d step %d: %s"),Trip,Step,Why);
        FPlatformMisc::RequestExit(false);
    };
    if (FPlatformTime::Seconds()>Deadline) return Fail(TEXT("timeout"));
    const auto Later=[&](int32 Next,float Delay)
    {
        FTimerHandle Timer;
        World->GetTimerManager().SetTimer(Timer,FTimerDelegate::CreateWeakLambda(World,
            [World,Trip,Next,Deadline]{ Visit(World,Trip+(Next<0),FMath::Max(0,Next),Deadline); }),Delay,false);
    };
    auto* PC=World->GetFirstPlayerController();
    auto* Player=PC ? PC->GetPawn<ATownPlayerCharacter>() : nullptr;
    auto* HUD=PC ? Cast<ATownHUD>(PC->GetHUD()) : nullptr;
    auto* Rooms=World->GetSubsystem<UTownRoomSubsystem>();
    if (!Player || !HUD || HUD->IsLoadingVillage() || Rooms->IsChangingRooms()) return Later(Step,.2f);
    if (Trip==4)
    {
        UE_LOG(LogTemp,Display,TEXT("ShopViewGallery finished"));
        FPlatformMisc::RequestExit(false);
        return;
    }
    const bool Boutique=Trip%2==0;
    const FName Address=Boutique ? TEXT("Boutique") : TEXT("Museum");
    const auto Through=[&](bool Exit)
    {
        for (TActorIterator<ATownDoor> It(World);It;++It)
        {
            if (It->bPassage || It->bExit!=Exit || (!Exit && It->Address!=Address)) continue;
            FVector At=It->Landing()-It->GetActorForwardVector()*(Exit ? 60. : 0.);
            At.Z=92.;
            Player->SetActorLocation(At,false,nullptr,ETeleportType::TeleportPhysics);
            Player->GetAbilitySystemComponent()->TryActivateAbilityByClass(UTownInteractAbility::StaticClass());
            return Rooms->IsChangingRooms();
        }
        return false;
    };
    if (!Step)
    {
        if (!Trip) World->GetSubsystem<UTownClockSubsystem>()->SkipTo(ETownPhase::Afternoon);
        if (!Rooms->CurrentAddress().IsNone() || !Through(false)) return Fail(TEXT("entry"));
        return Later(1,.7f);
    }
    if (Rooms->CurrentAddress()!=Address) return Fail(TEXT("wrong room"));
    const auto Center=Rooms->CurrentGrid()->GetActorLocation();
    const auto* Camera=Cast<ATownRoomCamera>(PC->GetViewTarget());
    if (!Camera || Camera->bFollow || !Camera->GetActorLocation().Equals(Center+FVector(-1240,0,775),.1))
        return Fail(TEXT("camera"));
    const int32 Index=(Step-1)/2;
    if (Trip>=2 || Index>=int32(UE_ARRAY_COUNT(Spots))-int32(!Boutique))
    {
        if (!Through(true)) return Fail(TEXT("exit"));
        return Later(-1,.7f);
    }
    const auto& Spot=Spots[Index];
    if (Step%2)
    {
        const auto Position=Center+FVector(Boutique ? Spot.Boutique : Spot.Hub,92);
        Player->SetActorLocationAndRotation(Position,FRotator(0,180,0),false,nullptr,ETeleportType::TeleportPhysics);
        return Later(Step+1,Index==0 ? 1.5f : .5f);
    }
    const auto Folder=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("ShopViewGallery"));
    IFileManager::Get().MakeDirectory(*Folder,true);
    const FString Name=FString(Boutique ? TEXT("Boutique") : TEXT("Hub"))+Spot.Name;
    FScreenshotRequest::RequestScreenshot(Folder/(Name+TEXT(".png")),true,false);
    Later(Step+1,.35f);
}

FAutoConsoleCommandWithWorld Gallery(TEXT("Town.ShopViewGallery"),TEXT("Visit the boutique and museum in -game -TownNoSave."),
    FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* World)
    {
        if (!GIsEditor && World && World->WorldType==EWorldType::Game && World->GetMapName().EndsWith(TEXT("L_Orchard")) &&
            FParse::Param(FCommandLine::Get(),TEXT("TownNoSave"))) Visit(World,0,0,FPlatformTime::Seconds()+120);
    }));
}
#endif
