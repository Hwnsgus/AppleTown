// Standalone visual regression route, restricted to a disposable development game process.
#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "AbilitySystemComponent.h"
#include "Core/Character/TownCharacterBase.h"
#include "Core/GAS/TownInteractAbility.h"
#include "Core/Interaction/TownInteractionSubsystem.h"
#include "Core/Inventory/TownInventoryComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Object/Building/TownDoor.h"
#include "Object/Collectible/TownPond.h"
#include "Core/Interaction/TownInteractionPoint.h"
#include "Town/Housing/TownRoomSubsystem.h"
#include "Town/Environment/TownGrid.h"
#include "Player/UI/TownHUD.h"
#include "Player/Input/TownController.h"
#if WITH_EDITOR
#include "ShaderCompiler.h"
#endif
#include "NPC/Schedule/TownRoutineSubsystem.h"
#include "NPC/TownNeighborSubsystem.h"
#include "TimerManager.h"
#include "UnrealClient.h"

namespace TownGallery
{
void Stage(UWorld* World, int32 Step)
{
    auto* PC = Cast<ATownController>(World->GetFirstPlayerController());
    auto* Player = PC ? PC->GetPawn<ATownCharacterBase>() : nullptr;
    if (!Player)
    {
        UE_LOG(LogTemp,Error,TEXT("TownGallery could not find the player"));
        FPlatformMisc::RequestExit(false);
        return;
    }
    auto Wait = [World,Step](float Seconds, bool bRepeat = false)
    {
        FTimerHandle Handle;
        World->GetTimerManager().SetTimer(Handle,FTimerDelegate::CreateWeakLambda(World,[World,Step,bRepeat]
        {
            Stage(World,bRepeat ? Step : Step+1);
        }),Seconds,false);
    };
#if WITH_EDITOR
    if (GShaderCompilingManager && GShaderCompilingManager->IsCompiling())
    {
        Wait(.5f,true);
        return;
    }
#endif
    auto Capture = [World,Player](const TCHAR* Image)
    {
        const auto Folder = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("TownGallery"));
        IFileManager::Get().MakeDirectory(*Folder,true);
        FScreenshotRequest::RequestScreenshot(Folder/(FString(Image)+TEXT(".png")),false,false);
        UE_LOG(LogTemp,Display,TEXT("TownGallery %s -> %s, occupied=%d, %s"),Image,
            *World->GetSubsystem<UTownInteractionSubsystem>()->GetPrompt(Player).ToString(),
            Player->Inventory->OccupiedSlots(),*Player->GetActorLocation().ToString());
    };
    auto Press = [Player]()
    {
        Player->GetAbilitySystemComponent()->TryActivateAbilityByClass(UTownInteractAbility::StaticClass());
    };
    auto Stand = [Player](float X,float Y,float Yaw)
    {
        Player->SetActorLocationAndRotation(FVector(X,Y,92),FRotator(0,Yaw,0),false,nullptr,ETeleportType::TeleportPhysics);
    };
    // Use the rendered hit regions. This never moves the desktop cursor.
    int32 Width, Height;
    PC->GetViewportSize(Width,Height);
    const float Scale = FMath::Min(Width/1280.f,Height/720.f);
    auto Click = [PC](double X,double Y)
    {
        if (!PC->GetHUD() || !PC->GetHUD()->UpdateAndDispatchHitBoxClickEvents(FVector2D(X,Y),IE_Pressed))
            UE_LOG(LogTemp,Error,TEXT("TownGallery missed the HUD at %.1f %.1f"),X,Y);
    };
    auto BagButton = [&]() { Click(89*Scale,Height-51*Scale); };
    auto Panel = [&](float X,float Y) { Click(Width*.5+X*Scale,Height*.5+Y*Scale); };
    auto* Rooms=World->GetSubsystem<UTownRoomSubsystem>();
    if (Step>=36 && Step<60)
    {
        if (Rooms->IsChangingRooms())
        {
            Wait(.25f,true);
            return;
        }
        const int32 Index=(Step-36)/8;
        const FName Address[]={TEXT("Player"),TEXT("Nari"),TEXT("Business")};
        const TCHAR* Labels[]={TEXT("Home"),TEXT("Resident"),TEXT("Hall")};
        const FString Label(Labels[Index]);
        const int32 Phase=(Step-36)%8;
        if (Phase>=3 && Phase<=6 && Rooms->CurrentAddress()!=Address[Index])
        {
            UE_LOG(LogTemp,Error,TEXT("TownGallery could not enter %s"),*Label);
            FPlatformMisc::RequestExit(false);
            return;
        }
        switch (Phase)
        {
        case 0:
            for (TActorIterator<ATownDoor> It(World); It; ++It)
                if (It->Address==Address[Index]) Stand(It->Landing().X,It->Landing().Y,0);
            Wait(.55f);
            break;
        case 1: Capture(*(Label+TEXT("Door"))); Wait(.12f); break;
        case 2: Press(); Wait(.86f); break;
        case 3: Capture(*Label); Wait(.24f); break;
        case 4:
            for (TActorIterator<ATownDoor> It(World); It; ++It)
                if (It->bExit) Stand(It->GetActorLocation().X+74,It->GetActorLocation().Y,180);
            Wait(.38f);
            break;
        case 5: Capture(*(Label+TEXT("Exit"))); Wait(.12f); break;
        case 6: Press(); Wait(.78f); break;
        case 7:
            if (!Rooms->CurrentAddress().IsNone() || PC->GetViewTarget()!=Player)
                UE_LOG(LogTemp,Error,TEXT("TownGallery wrong exterior after %s"),*Label);
            Capture(*(Label+TEXT("Return"))); Wait(.18f); break;
        }
        return;
    }
    if (Step==100)
    {
        if (auto* Hud=Cast<ATownHUD>(PC->GetHUD()); Hud && Hud->IsLoadingVillage())
            Wait(.35f,true);
        else Wait(.8f);
        return;
    }
    switch (Step)
    {
    case 0:
        if (auto* Hud=Cast<ATownHUD>(PC->GetHUD()); Hud && Hud->IsLoadingVillage())
        {
            Wait(.25f,true);
            break;
        }
        if (FParse::Param(FCommandLine::Get(),TEXT("RoomsOnly"))) Stage(World,28);
        else Wait(1.f);
        break;
    case 1: Capture(TEXT("Orchard")); Wait(.3f); break;
    case 2: Press(); Wait(.45f); break;
    case 3: Capture(TEXT("Talk")); Wait(.2f); break;
    case 4: Press(); Stand(15,-248,-30); Wait(.7f); break;
    case 5: Press(); Wait(.59f); break;
    case 6: Capture(TEXT("Shake")); Wait(1.0f); break;
    case 7: Capture(TEXT("Apples")); Wait(.2f); break;
    case 8: case 9: case 10: Press(); Wait(.22f); break;
    case 11: Capture(TEXT("Harvest")); Wait(.25f); break;
    case 12:
        for (TActorIterator<ATownPond> It(World); It; ++It)
            Stand(It->GetActorLocation().X-85,It->GetActorLocation().Y-303,100);
        Wait(2.f); break;
    case 13: Capture(TEXT("Shore")); Wait(.2f); break;
    case 14: BagButton(); Wait(.3f); break;
    case 15: Panel(233,135); Wait(.55f); break;
    case 16: Press(); Wait(.28f); break;
    case 17: Press(); Wait(2.1f); break;
    case 18: Capture(TEXT("Fishing")); Wait(.22f); break;
    case 19: Press(); Wait(.36f); break;
    case 20: Capture(TEXT("Catch")); Wait(.25f); break;
    case 21: Press(); BagButton(); Wait(.3f); break;
    case 22: Panel(-167,-115); Wait(.24f); break;
    case 23:
        if (!PC->bBagOpen || !PC->HasRod() || PC->SelectedSlot!=2 ||
            Player->Inventory->Count(TownItems::Apple)!=3 ||
            !Player->Inventory->GetSlot(2).Item.ToString().StartsWith(TEXT("Fish.")))
            UE_LOG(LogTemp,Error,TEXT("TownGallery harvest, catch or clicked slot mismatch"));
        Capture(TEXT("Bag")); Wait(.35f); break;
    case 24: Panel(334,-201); Stand(486,63,180); Wait(1.1f); break;
    case 25: Capture(TEXT("Clearing")); Wait(.35f); break;
    case 26: Stand(349,-338,180); Wait(.7f); break;
    case 27: Capture(TEXT("Behind")); Wait(.45f); break;
    case 28:
        if (PC->HasRod()) World->GetSubsystem<UTownInteractionSubsystem>()->ToggleRod(Player);
        Stand(3260,0,152); Wait(1.f); break;
    case 29: Capture(TEXT("Beach")); Wait(.16f); break;
    case 30: Stand(-620,4030,209); Wait(.55f); break;
    case 31: Capture(TEXT("EastBeach")); Wait(.16f); break;
    case 32: Stand(-3490,-4300,148); Wait(.55f); break;
    case 33: Capture(TEXT("Southwest")); Wait(.16f); break;
    case 34: Stand(3500,4310,192); Wait(.55f); break;
    case 35: Capture(TEXT("Northeast")); Wait(.16f); break;
    case 101: Capture(TEXT("Preview")); Wait(.3f); break;
    default: FPlatformMisc::RequestExit(false); break;
    }
}

FAutoConsoleCommandWithWorld GalleryCommand(TEXT("Town.Gallery"),TEXT("Capture the orchard play route in -game -TownNoSave."),
    FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* World)
    {
        if (!World || World->WorldType!=EWorldType::Game || GIsEditor ||
            !FParse::Param(FCommandLine::Get(),TEXT("TownNoSave"))) return;
        const bool bPreview = World->GetSubsystem<UTownRoomSubsystem>()->CurrentAddress()==TEXT("Preview");
        if (!bPreview && !World->GetMapName().EndsWith(TEXT("L_Orchard"))) return;
        World->GetSubsystem<UTownRoutineSubsystem>()->Stop();
        if (auto* PC=World->GetFirstPlayerController())
            for (const FName Home : {TEXT("Miso"),TEXT("Nari")})
                World->GetSubsystem<UTownNeighborSubsystem>()->OpenHome(PC->GetPawn<ATownCharacterBase>(),Home);
        UE_LOG(LogTemp,Display,TEXT("TownGallery started"));
        Stage(World,bPreview ? 100 : 0);
    }));
}
#endif
