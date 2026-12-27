// Disposable offscreen look at the village manager, the typed shop name and the three public buildings. Run in -game -TownNoSave.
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
#include "Framework/Application/SlateApplication.h"
#include "Core/Interaction/TownInteractionSubsystem.h"
#include "Core/Inventory/TownInventoryComponent.h"
#include "NPC/Personality/TownResidentData.h"
#include "NPC/Service/TownServiceNPC.h"
#include "Player/UI/TownNameField.h"
#include "Town/Housing/TownRoomSubsystem.h"
#include "Town/Museum/TownExhibit.h"
#include "Town/Museum/TownMuseumSubsystem.h"
#include "TimerManager.h"
#include "UnrealClient.h"
#if WITH_EDITOR
#include "ShaderCompiler.h"
#endif

namespace TownServiceGallery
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
        UE_LOG(LogTemp,Error,TEXT("ServiceGallery has no player"));
        FPlatformMisc::RequestExit(false);
        return;
    }
#if WITH_EDITOR
    if (GShaderCompilingManager && GShaderCompilingManager->IsCompiling()) { Later(.4f,true); return; }
#endif
    if (HUD->IsLoadingVillage()) { Later(.3f,true); return; }
    auto* Rooms=World->GetSubsystem<UTownRoomSubsystem>();
    const auto Click=[&](const TCHAR* Name,int32 Index=-1){ PC->ClickBag(Index<0 ? FName(Name) : FName(Name,Index+1)); };
    const auto Job=[&](ETownService Kind){ Click(TEXT("SvcJob"),int32(Kind)); };
    const auto Press=[&]{ User->GetAbilitySystemComponent()->TryActivateAbilityByClass(UTownInteractAbility::StaticClass()); };
    const auto Stand=[&](FVector Place,float Height)
    {
        Place.Z=Height;
        User->SetActorLocation(Place,false,nullptr,ETeleportType::TeleportPhysics);
    };
    const auto Meet=[&](const TCHAR* Id,float Away,float Side=0)
    {
        for (TActorIterator<ATownServiceNPC> It(World);It;++It)
            if (It->Profile && It->Profile->Id==Id) Stand(It->GetActorLocation()+It->GetActorForwardVector()*Away+It->GetActorRightVector()*Side,User->GetActorLocation().Z);
        Press();
    };
    const auto Door=[&](FName Address,float Away)
    {
        for (TActorIterator<ATownDoor> It(World);It;++It)
            if (!It->bExit && It->Address==Address) Stand(It->Landing()+It->GetActorForwardVector()*Away,92);
    };
    const auto Exit=[&]
    {
        for (TActorIterator<ATownDoor> It(World);It;++It) if (It->bExit) Stand(It->Landing()-It->GetActorForwardVector()*60.,User->GetActorLocation().Z);
        Press();
    };
    // Goes through the window's own keyboard handling, like a person would.
    const auto Type=[&](const TCHAR* Words)
    {
        auto& App=FSlateApplication::Get();
        for (const TCHAR* Letter=Words;*Letter;++Letter) App.ProcessKeyCharEvent(FCharacterEvent(*Letter,FModifierKeysState(),0,false));
    };
    const auto Snap=[&](const TCHAR* Name)
    {
        const auto Folder=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("ServiceGallery"));
        IFileManager::Get().MakeDirectory(*Folder,true);
        FScreenshotRequest::RequestScreenshot(Folder/(FString(Name)+TEXT(".png")),true,false);
        Later(.4f);
    };
    auto* Actions=World->GetSubsystem<UTownInteractionSubsystem>();
    const auto Talking=[&]{ return Actions->ActivePoint(User)!=nullptr; };
    const auto Inside=[&]{ return !Rooms->IsChangingRooms() && !Rooms->CurrentAddress().IsNone(); };
    switch (Step)
    {
    case 0:
        World->GetSubsystem<UTownClockSubsystem>()->SkipTo(ETownPhase::Afternoon);
        for (auto* Resident : World->GetSubsystem<UTownNeighborSubsystem>()->Residents())
            World->GetSubsystem<UTownRoutineSubsystem>()->Send(*Resident,ETownErrand::Home,true);
        User->Wallet->Restore(2350);
        for (const FName Item : {TownItems::Apple,TownItems::Carp,TownItems::Flower,TownItems::Shell,TownItems::Stone}) User->Inventory->TryAdd(Item);
        Meet(TEXT("Duri"),90,-75); Later(1.f); break;
    case 1: if (!Talking()) { Press(); Later(.5f,true); return; } Snap(TEXT("Menu")); break;
    case 2: Job(ETownService::Startup); Later(.4f); break;
    case 3: Snap(TEXT("Trade")); break;
    case 4: Click(TEXT("SvcTrade"),1); Later(.5f); break;
    case 5: Type(TEXT("준이네 구름빵집")); Later(.5f); break;
    case 6: UE_LOG(LogTemp,Display,TEXT("ServiceGallery typed [%s]"),*PC->GetLocalPlayer()->GetSubsystem<UTownNameField>()->Text()); Snap(TEXT("Name")); break;
    case 7: Type(TEXT(" 본점이에요")); Later(.3f); break;
    case 8: Click(TEXT("SvcNamed")); Later(.4f); break;
    case 9: Snap(TEXT("TooLong")); break;
    case 10: PC->GetLocalPlayer()->GetSubsystem<UTownNameField>()->Fill(TEXT("준이네 구름빵집")); Later(2.6f); break;
    case 11: Click(TEXT("SvcNamed")); Later(.4f); break;
    case 12: Snap(TEXT("Confirm")); break;
    case 13: Click(TEXT("SvcFound")); Later(.5f); break;
    case 14: Snap(TEXT("Founded")); break;
    case 15: Click(TEXT("SvcMenu")); Job(ETownService::HomeLoan); Click(TEXT("SvcSum"),2); Click(TEXT("SvcRepay")); Click(TEXT("SvcSum"),1); Later(2.6f); break;
    case 16: Snap(TEXT("Loan")); break;
    case 17: Click(TEXT("SvcMenu")); Job(ETownService::Decorate); Later(1.f); break;
    case 18: Snap(TEXT("Decorate")); break;
    case 19: Click(TEXT("Decorate")); Door(TEXT("Museum"),120); Later(1.8f); break;
    case 20: Snap(TEXT("MuseumFront")); break;
    case 21: Door(TEXT("Museum"),0); Press(); Later(2.f); break;
    case 22: if (!Inside()) { Later(.3f,true); return; } Meet(TEXT("Beodeul"),165,72); Job(ETownService::Museum); Later(1.f); break;
    case 23: Click(TEXT("SvcGive"),0); Click(TEXT("SvcGive"),2); Click(TEXT("SvcGive"),5); Click(TEXT("SvcGive"),6); Later(.5f); break;
    case 24: Snap(TEXT("Donate")); break;
    case 25: World->GetSubsystem<UTownMuseumSubsystem>()->Restore(UTownMuseumSubsystem::Wanted()); PC->LeaveVisit(); Later(2.6f); break;
    case 26: Snap(TEXT("MuseumRoom")); break;
    case 27: for (TActorIterator<ATownExhibit> It(World);It;++It) if (It->Item==TownItems::Koi) Stand(It->GetActorLocation()-FVector(100,0,0),User->GetActorLocation().Z); Press(); Later(.8f); break;
    case 28: Snap(TEXT("Exhibit")); break;
    case 29: if (Talking()) { Actions->CancelFor(User); Later(.3f,true); return; } Exit(); Later(2.f); break;
    case 30: if (Rooms->IsChangingRooms() || Inside()) { Later(.3f,true); return; } Door(TEXT("Boutique"),120); Later(1.8f); break;
    case 31: Snap(TEXT("BoutiqueFront")); break;
    case 32: Door(TEXT("Boutique"),0); Press(); Later(2.f); break;
    case 33: if (!Inside()) { Later(.3f,true); return; } Meet(TEXT("Bogeul"),165,72); Later(1.f); break;
    case 34: Snap(TEXT("BoutiqueRoom")); break;
    case 35: if (Talking()) { Actions->CancelFor(User); Later(.3f,true); return; } Exit(); Later(2.f); break;
    case 36: if (Rooms->IsChangingRooms() || Inside()) { Later(.3f,true); return; } Door(TEXT("Office"),120); Later(1.8f); break;
    case 37: Snap(TEXT("OfficeFront")); break;
    case 38: Door(TEXT("Office"),0); Press(); Later(2.f); break;
    case 39: if (!Inside()) { Later(.3f,true); return; } Meet(TEXT("Syami"),165,72); Later(1.f); break;
    case 40: Snap(TEXT("OfficeRoom")); break;
    default:
        UE_LOG(LogTemp,Display,TEXT("ServiceGallery finished"));
        FPlatformMisc::RequestExit(false);
    }
}

FAutoConsoleCommandWithWorld Gallery(TEXT("Town.ServiceGallery"),TEXT("Capture the manager and the public buildings in -game -TownNoSave."),
    FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* World)
    {
        if (GIsEditor || !World || World->WorldType!=EWorldType::Game || !World->GetMapName().EndsWith(TEXT("L_Orchard")) ||
            !FParse::Param(FCommandLine::Get(),TEXT("TownNoSave"))) return;
        Stage(World,0);
    }));
}
#endif
