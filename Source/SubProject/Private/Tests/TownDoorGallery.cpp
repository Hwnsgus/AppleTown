// Disposable offscreen look at doors while somebody goes through. Run in -game -TownNoSave.
#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "AbilitySystemComponent.h"
#include "Core/GAS/TownInteractAbility.h"
#include "Core/Interaction/TownInteractionPoint.h"
#include "Core/Inventory/TownInventoryComponent.h"
#include "Core/Inventory/TownItems.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "HAL/FileManager.h"
#include "Misc/Paths.h"
#include "NPC/Character/TownNPCCharacter.h"
#include "NPC/Schedule/TownRoutineSubsystem.h"
#include "NPC/TownNeighborSubsystem.h"
#include "Object/Building/TownDoor.h"
#include "Object/Building/TownDoorLeaf.h"
#include "Player/Character/TownPlayerCharacter.h"
#include "Player/Input/TownController.h"
#include "Player/UI/TownHUD.h"
#include "TimerManager.h"
#include "Town/Decoration/TownDecorationSubsystem.h"
#include "Town/Harvest/TownForageSubsystem.h"
#include "Town/Housing/TownRoomSubsystem.h"
#include "UnrealClient.h"
#if WITH_EDITOR
#include "ShaderCompiler.h"
#endif

namespace TownDoorGallery
{
const FName Homes[]={TEXT("Player"),TEXT("Miso"),TEXT("Lumi"),TEXT("Museum"),TEXT("Boutique"),TEXT("Office")};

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
    auto* Routines=World->GetSubsystem<UTownRoutineSubsystem>();
    auto* Rooms=World->GetSubsystem<UTownRoomSubsystem>();
    const auto DoorOf=[&](FName Address)->ATownDoor*
    {
        for (TActorIterator<ATownDoor> It(World);It;++It)
            if (It->bExit==Address.IsNone() && !It->bPassage && (It->bExit || It->Address==Address)) return *It;
        return nullptr;
    };
    const auto Snap=[&](const FString& Name,float Delay=.35f)
    {
        const auto Folder=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("DoorGallery"));
        IFileManager::Get().MakeDirectory(*Folder,true);
        FScreenshotRequest::RequestScreenshot(Folder/Name+TEXT(".png"),false,false);
        Later(Delay);
    };
    const auto Stand=[&](const FVector& Place,const FVector& Look)
    {
        User->SetActorLocation(FVector(Place.X,Place.Y,92),false,nullptr,ETeleportType::TeleportPhysics);
        User->SetActorRotation(FRotator(0,(Look-Place).Rotation().Yaw,0));
    };
    constexpr int32 Count=UE_ARRAY_COUNT(Homes);
    if (Step<Count*2)
    {
        auto* Door=DoorOf(Homes[Step/2]);
        if (Step==0) { Routines->Stop(); World->GetSubsystem<UTownForageSubsystem>()->Stop(); }
        if (Step%2)
        {
            Snap(Homes[Step/2].ToString());
            return;
        }
        const FVector Out=Door->GetActorForwardVector(),Side=Door->GetActorRightVector();
        Stand(Door->Landing()+Out*60.-Side*150.,Door->GetActorLocation());
        ATownDoorLeaf::Hold(*Door,2.f);
        Later(1.1f);
        return;
    }
    auto* Shop=DoorOf(TEXT("Museum"));
    auto* Home=DoorOf(TEXT("Nari"));
    auto* Nari=World->GetSubsystem<UTownNeighborSubsystem>()->ResidentAt(TEXT("Nari"));
    switch (Step-Count*2)
    {
    case 0:
        Stand(Shop->Landing(),Shop->GetActorLocation());
        Later(1.2f);
        break;
    case 1:
        User->GetAbilitySystemComponent()->TryActivateAbilityByClass(UTownInteractAbility::StaticClass());
        Later(.12f);
        break;
    case 2: Snap(TEXT("Enter1"),.16f); break;
    case 3: Snap(TEXT("Enter2"),.9f); break;
    case 4:
        if (Rooms->IsChangingRooms()) { Later(.1f,true); break; }
        User->SetActorLocation(DoorOf(NAME_None)->Point->GetComponentLocation()+FVector(79,0,0),false,nullptr,ETeleportType::TeleportPhysics);
        User->GetAbilitySystemComponent()->TryActivateAbilityByClass(UTownInteractAbility::StaticClass());
        Later(.34f);
        break;
    case 5: Snap(TEXT("Leave"),.8f); break;
    case 6:
        Stand(Home->Landing()+Home->GetActorForwardVector()*120.-Home->GetActorRightVector()*190.,Home->GetActorLocation());
        Routines->Start();
        Routines->Send(*Nari,ETownErrand::Home,true);
        Later(1.3f);
        break;
    case 7: Routines->Send(*Nari,ETownErrand::Stroll); Later(.3f); break;
    case 8: Snap(TEXT("NeighbourOut"),1.4f); break;
    case 9: Routines->Send(*Nari,ETownErrand::Home); Later(.1f); break;
    case 10:
        if (!ATownDoorLeaf::Find(*Home)) { Later(.03f,true); break; }
        Later(.3f);
        break;
    case 11: Snap(TEXT("NeighbourIn"),.5f); break;
    case 12:
        // At home with a guest.
        Routines->Send(*Nari,ETownErrand::Home,true);
        Stand(Home->Landing(),Home->GetActorLocation());
        Later(.3f);
        break;
    case 13:
        User->GetAbilitySystemComponent()->TryActivateAbilityByClass(UTownInteractAbility::StaticClass());
        Later(1.3f);
        break;
    case 14: Snap(TEXT("HostHello")); break;
    case 15:
    {
        auto* Layout=World->GetSubsystem<UTownDecorationSubsystem>();
        const struct { FName Key; FIntPoint Value; } Things[]={{TownItems::Sofa,{1,1}},{TownItems::Chair,{6,2}},{TownItems::Planter,{6,0}},{TownItems::Lamp,{0,1}},{TownItems::Shelf,{3,0}}};
        for (const auto& Thing : Things)
        {
            User->Inventory->TryAdd(Thing.Key,1);
            Layout->Place(User,User->Inventory->FindSlot(Thing.Key),{Thing.Key,Thing.Value,0});
        }
        Later(.2f);
        break;
    }
    case 16: case 18: case 20: case 22:
        // Whatever comes to mind next.
        Nari->Routine->SetDeadline(0);
        Later(2.6f);
        break;
    case 17: case 19: case 21: case 23: Snap(FString::Printf(TEXT("Host%d"),(Step-Count*2-15)/2)); break;
    default:
        UE_LOG(LogTemp,Display,TEXT("DoorGallery finished"));
        FPlatformMisc::RequestExit(false);
    }
}

FAutoConsoleCommandWithWorld Gallery(TEXT("Town.DoorGallery"),TEXT("Capture the doors in -game -TownNoSave."),
    FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* World)
    {
        if (GIsEditor || !World || World->WorldType!=EWorldType::Game || !World->GetMapName().EndsWith(TEXT("L_Orchard")) ||
            !FParse::Param(FCommandLine::Get(),TEXT("TownNoSave"))) return;
        Stage(World,0);
    }));
}
#endif
