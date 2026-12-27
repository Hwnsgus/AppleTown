// Disposable offscreen route through one village day. Run in -game -TownNoSave.
#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "AbilitySystemComponent.h"
#include "Core/GAS/TownInteractAbility.h"
#include "Core/Interaction/TownInteractionPoint.h"
#include "Core/Interaction/TownInteractionSubsystem.h"
#include "Core/Inventory/TownInventoryComponent.h"
#include "Town/Save/TownOrchardSave.h"
#include "TownTestGround.h"
#include "Core/Inventory/TownItems.h"
#include "Core/Time/TownClockSubsystem.h"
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
#include "Town/Decoration/TownDecorationSubsystem.h"
#include "Town/Housing/TownRoomSubsystem.h"
#include "UnrealClient.h"
#if WITH_EDITOR
#include "ShaderCompiler.h"
#endif

namespace TownDayGallery
{
void Stage(UWorld* World,int32 Step)
{
    auto* PC=Cast<ATownController>(World->GetFirstPlayerController());
    auto* User=PC ? PC->GetPawn<ATownPlayerCharacter>() : nullptr;
    auto* HUD=PC ? Cast<ATownHUD>(PC->GetHUD()) : nullptr;
    auto Later=[World,Step](float Delay,bool Repeat=false)
    {
        FTimerHandle Handle;
        World->GetTimerManager().SetTimer(Handle,FTimerDelegate::CreateWeakLambda(World,[World,Step,Repeat]
            { Stage(World,Repeat ? Step : Step+1); }),Delay,false);
    };
    if (!User || !HUD)
    {
        UE_LOG(LogTemp,Error,TEXT("DayGallery has no player"));
        FPlatformMisc::RequestExit(false);
        return;
    }
#if WITH_EDITOR
    if (GShaderCompilingManager && GShaderCompilingManager->IsCompiling()) { Later(.4f,true); return; }
#endif
    auto* Rooms=World->GetSubsystem<UTownRoomSubsystem>();
    if (HUD->IsLoadingVillage() || Rooms->IsChangingRooms()) { Later(.3f,true); return; }
    auto* Layout=World->GetSubsystem<UTownDecorationSubsystem>();
    auto* Routines=World->GetSubsystem<UTownRoutineSubsystem>();
    auto* Neighbors=World->GetSubsystem<UTownNeighborSubsystem>();
    auto* Actions=World->GetSubsystem<UTownInteractionSubsystem>();
    const auto Check=[Step](bool bPassed,const TCHAR* Reason)
    {
        if (!bPassed) UE_LOG(LogTemp,Error,TEXT("DayGallery %d %s"),Step,Reason);
    };
    const auto Put=[&](FName Item,FIntPoint Cell,uint8 Turns=0)
    {
        const auto Result=Layout->Place(User,User->Inventory->FindSlot(Item),{Item,Cell,Turns});
        if (Result!=ETownEditResult::Ok) UE_LOG(LogTemp,Error,TEXT("DayGallery cannot place %s: %d"),*Item.ToString(),int32(Result));
    };
    const auto Snap=[&](const TCHAR* Name)
    {
        const auto Folder=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("DayGallery"));
        IFileManager::Get().MakeDirectory(*Folder,true);
        FScreenshotRequest::RequestScreenshot(Folder/(FString(Name)+TEXT(".png")),true,false);
        for (const auto* R : Neighbors->Residents())
            UE_LOG(LogTemp,Display,TEXT("DayGallery %s: %s %s errand %d stance %d"),Name,*R->GetName(),*R->GetActorLocation().ToCompactString(),
                int32(R->Routine->Errand()),int32(R->Routine->Stance()));
    };
    const auto Stand=[&](FVector Place,float Yaw=0)
    {
        Place.Z=92;
        User->SetActorLocationAndRotation(Place,FRotator(0,Yaw,0),false,nullptr,ETeleportType::TeleportPhysics);
    };
    const auto Press=[&]{ User->GetAbilitySystemComponent()->TryActivateAbilityByClass(UTownInteractAbility::StaticClass()); };
    const auto Door=[&](FName Address)
    {
        for (TActorIterator<ATownDoor> It(World);It;++It)
        {
            if (It->bExit!=Address.IsNone() || (!It->bExit && It->Address!=Address)) continue;
            if (It->bExit) User->SetActorLocation(It->Point->GetComponentLocation()+FVector(79,0,0));
            else Stand(It->Landing());
            Press();
            return;
        }
    };
    const auto Seat=[&](FName Id,ETownErrand Errand,FName Item)
    {
        auto* Resident=Neighbors->ResidentAt(Id);
        for (int32 I=0;I<60;++I)
            if (Routines->Send(*Resident,Errand,true) && Resident->Routine->Stance()==ETownStance::Resting && Resident->Routine->Target().Item==Item) return;
        Check(false,*(TEXT("could not seat ")+Id.ToString()));
    };
    const FIntPoint Bed(55,50);
    switch (Step)
    {
    case 0:
        World->GetSubsystem<UTownOrchardSaveSubsystem>()->OfferFurniture(User);
        ClearMaterials(World); Later(1.f); break;
    case 1:
        for (int32 X=54;X<67;++X) Layout->Paint({X,52},ETownPath::Stone);
        Put(TownItems::Bed,Bed);
        Put(TownItems::Lamp,{57,50});
        Put(TownItems::Bench,{58,50});
        Put(TownItems::Lamp,{60,50});
        Put(TownItems::Sofa,{61,50});
        Put(TownItems::Chair,{64,50});
        Seat(TEXT("Toto"),ETownErrand::Seat,TownItems::Bench);
        Seat(TEXT("Bomi"),ETownErrand::Nap,TownItems::Bed);
        Seat(TEXT("Miso"),ETownErrand::Seat,TownItems::Sofa);
        Seat(TEXT("Nari"),ETownErrand::Seat,TownItems::Chair);
        Stand(FVector(-430,-30,0));
        Later(1.2f); break;
    case 2: Snap(TEXT("Morning")); Later(.3f); break;
    case 3:
    {
        auto* Toto=Neighbors->ResidentAt(TEXT("Toto"));
        Stand(Toto->GetActorLocation()+Toto->GetActorForwardVector()*95.,0);
        Check(Actions->FindNearest(User)==Toto->TalkPoint,TEXT("seated resident not in reach"));
        Press();
        Later(.7f); break;
    }
    case 4: Snap(TEXT("Talk")); Later(.3f); break;
    case 5:
        Actions->CancelFor(User);
        Seat(TEXT("Bomi"),ETownErrand::Nap,TownItems::Bed);
        Stand(FVector(-250,-560,0),90);
        Press();
        Later(.7f); break;
    case 6: Snap(TEXT("Sleep")); Later(.3f); break;
    case 7: PC->ClickBag(FName(TEXT("Wake"),int32(ETownPhase::Evening)+1)); Later(2.6f); break;
    case 8:
        Check(World->GetSubsystem<UTownClockSubsystem>()->Phase()==ETownPhase::Evening,TEXT("did not wake in the evening"));
        Stand(FVector(-430,-30,0));
        Later(3.f); break;
    case 9: Snap(TEXT("Evening")); Later(9.f); break;
    case 10: Snap(TEXT("EveningLater")); Later(.3f); break;
    case 11:
        World->GetSubsystem<UTownClockSubsystem>()->Restore(UTownClockSubsystem::PhaseSeconds*2.35);
        Later(1.2f); break;
    case 12: Snap(TEXT("Dusk")); Later(.3f); break;
    case 13: World->GetSubsystem<UTownClockSubsystem>()->SkipTo(ETownPhase::Night); Later(1.2f); break;
    case 14: Snap(TEXT("Night")); Later(.3f); break;
    case 15: Neighbors->OpenHome(User,TEXT("Miso")); Door(TEXT("Miso")); Later(1.6f); break;
    case 16: Snap(TEXT("HomeNight")); Later(.3f); break;
    case 17:
        Put(TownItems::Bed,{0,0});
        Put(TownItems::Sofa,{4,1});
        Put(TownItems::Lamp,{2,0});
        Door(NAME_None);
        Later(1.6f); break;
    case 18: Door(TEXT("Miso")); Later(1.6f); break;
    case 19: Snap(TEXT("HomeAsleep")); Later(.3f); break;
    case 20: World->GetSubsystem<UTownClockSubsystem>()->SkipTo(ETownPhase::Afternoon); Door(NAME_None); Later(1.6f); break;
    case 21: Door(TEXT("Nari")); Later(1.2f); break;
    case 22: Snap(TEXT("Locked")); Later(.3f); break;
    default:
        UE_LOG(LogTemp,Display,TEXT("DayGallery finished"));
        FPlatformMisc::RequestExit(false);
    }
}

FAutoConsoleCommandWithWorld Gallery(TEXT("Town.DayGallery"),TEXT("Capture one village day in -game -TownNoSave."),
    FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* World)
    {
        if (GIsEditor || !World || World->WorldType!=EWorldType::Game || !World->GetMapName().EndsWith(TEXT("L_Orchard")) ||
            !FParse::Param(FCommandLine::Get(),TEXT("TownNoSave"))) return;
        Stage(World,0);
    }));
}
#endif
