// In a disposable -UserDir, exercise legacy v1/v2 migrations and delayed disk writer across launches.
#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "AbilitySystemComponent.h"
#include "Core/GAS/TownInteractAbility.h"
#include "EngineUtils.h"
#include "Object/Building/TownDoor.h"
#include "Town/Housing/TownRoomSubsystem.h"
#include "Core/Character/TownCharacterBase.h"
#include "Core/Inventory/TownInventoryComponent.h"
#include "TownTestGround.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "NPC/Schedule/TownRoutineSubsystem.h"
#include "NPC/TownNeighborSubsystem.h"
#include "Player/Input/TownController.h"
#include "TimerManager.h"
#include "Town/Decoration/TownDecorationSubsystem.h"
#include "Town/Save/TownOrchardSave.h"

namespace TownDecorationSaveTest
{
void Run(UWorld* World,int32 Step)
{
    const bool ReadBack=FParse::Param(FCommandLine::Get(),TEXT("TownReadBack"));
    auto* PC=World->GetFirstPlayerController();
    auto* User=PC ? PC->GetPawn<ATownCharacterBase>() : nullptr;
    auto* Layout=World->GetSubsystem<UTownDecorationSubsystem>();
    auto* Original=Cast<UTownOrchardSave>(UGameplayStatics::LoadGameFromSlot(TEXT("OriginalCheck"),0));
    auto Fail=[Step](const TCHAR* Check)
    {
        UE_LOG(LogTemp,Error,TEXT("DecorGallery profile stage %d failed %s"),Step,Check);
        FPlatformMisc::RequestExit(false);
    };
    if (!Original || (Original->Version!=1 && Original->Version!=2) || !User)
        return Fail(TEXT("legacy fixture"));
    auto* Homes=World->GetSubsystem<UTownRoomSubsystem>();
    if (Step==0)
    {
        World->GetSubsystem<UTownRoutineSubsystem>()->Stop();
        ClearMaterials(World);
        for (const FName Home : {TEXT("Miso"),TEXT("Nari")}) World->GetSubsystem<UTownNeighborSubsystem>()->OpenHome(User,Home);
    }
    auto Later=[World,Step](bool bWait=false)
    {
        FTimerHandle Handle;
        World->GetTimerManager().SetTimer(Handle,FTimerDelegate::CreateWeakLambda(World,[World,Step,bWait]
        {
            Run(World,bWait ? Step : Step+1);
        }),bWait ? .14f : .72f,false);
    };
    if (Homes->IsChangingRooms()) return Later(true);
    if (!Layout->IsAvailable()) return Fail(TEXT("floor unavailable"));
    const auto* Current=World->GetSubsystem<UTownOrchardSaveSubsystem>()->Capture(User);
    for (int32 I=0;I<Original->Personal.Bag.Num();++I)
        if (!Original->Personal.Bag[I].IsEmpty() && Original->Personal.Bag[I]!=User->Inventory->GetSlot(I))
            return Fail(TEXT("original inventory slot"));
    if (Original->Personal.bRodEquipped!=Current->Personal.bRodEquipped)
        return Fail(TEXT("original equipment or drops"));
    // Craft materials appear around the island from version 5 on. Everything the player dropped is still there.
    for (const auto& Drop : Original->Island.Drops)
        if (!Current->Island.Drops.ContainsByPredicate([&](const auto& Now){ return Now.Item==Drop.Item && Now.Address==Drop.Address && Now.Position.Equals(Drop.Position,1.); }))
            return Fail(TEXT("original drop"));
    const auto Use=[&](FName Address)
    {
        for (TActorIterator<ATownDoor> It(World);It;++It)
        {
            if (It->Address!=Address || It->bExit!=Address.IsNone()) continue;
            const FVector Where=It->bExit ? It->GetActorLocation()+FVector(74,0,92) : It->Landing();
            User->SetActorLocation(Where,false,nullptr,ETeleportType::TeleportPhysics);
            return User->GetAbilitySystemComponent()->TryActivateAbilityByClass(UTownInteractAbility::StaticClass());
        }
        return false;
    };
    const FIntPoint Cell(57,50);
    const FName Bench=TownItems::Bench;
    if (Step<2)
    {
        if (!ReadBack && Original->Version==1)
        {
            if (Step==0)
            {
                if (User->Inventory->Count(Bench)!=4 || !Current->Island.Layout.Paths.IsEmpty() ||
                    Layout->Place(User,User->Inventory->FindSlot(Bench),{Bench,Cell,0})!=ETownEditResult::Ok)
                    return Fail(TEXT("starter grant and placement"));
            }
            else if (Layout->Rotate(Cell)!=ETownEditResult::Ok || Layout->Paint(Cell,ETownPath::Stone)!=ETownEditResult::Ok)
                return Fail(TEXT("rotation and paving"));
        }
        return Later();
    }

    const bool AfterCollection=FParse::Param(FCommandLine::Get(),TEXT("TownVerifyEmpty"));
    const FName Addresses[]={TEXT("Player"),TEXT("Miso"),TEXT("Nari")};
    const FName Items[]={TownItems::Bed,TownItems::Desk,TownItems::Sofa};
    const int32 Visit=(Step-2)/4,Phase=(Step-2)%4;
    const int32 Index=ReadBack ? 2-Visit : Visit;
    const auto Address=Addresses[Index];
    const FName Item=Items[Index];
    const FIntPoint Anchor(1,1);
    const bool WasRemoved=Index==1 && AfterCollection;
    const bool RemoveNow=Index==1 && ReadBack && !AfterCollection;
    const auto* Disk=Cast<UTownOrchardSave>(UGameplayStatics::LoadGameFromSlot(TEXT("Orchard"),0));
    if (!Disk || Disk->Version!=UTownOrchardSave::CurrentVersion || Disk->Personal.Bag!=Current->Personal.Bag || Disk->Personal.StarterReceived.Num()!=9 ||
        User->Inventory->Count(Bench)!=3 || Disk->Island.Layout.Furniture.Num()!=1 ||
        Disk->Island.Layout.Furniture[0]!=FTownFurnishing{Bench,Cell,1} || Disk->Island.Layout.Paths.FindRef(Cell)!=ETownPath::Stone)
        return Fail(TEXT("saved island and ownership"));
    if (Phase==0)
    {
        if (Layout->At(Cell).Item!=Bench || Layout->PathAt(Cell)!=ETownPath::Stone || !Use(Address))
            return Fail(TEXT("enter from intact island"));
        return Later();
    }
    if (Homes->CurrentAddress()!=Address) return Fail(TEXT("incorrect address"));
    const FTownFurnishing Expected{Item,Anchor,1};
    if (Phase==1)
    {
        if (ReadBack && !WasRemoved)
        {
            if (Layout->At(Anchor)!=Expected || User->Inventory->Count(Item)!=7)
                return Fail(TEXT("separate layout after relaunch"));
        }
        else if (!Layout->At(Anchor).Item.IsNone() || User->Inventory->Count(Item)!=8)
            return Fail(TEXT("empty room and full grant"));
        if (!ReadBack && Layout->Place(User,User->Inventory->FindSlot(Item),{Item,Anchor,0})!=ETownEditResult::Ok)
            return Fail(TEXT("place indoors"));
    }
    if (Phase==2)
    {
        // Rotation alone must dirty the save. A later launch collects the last item at Miso's.
        if (!ReadBack && Layout->Rotate(Anchor)!=ETownEditResult::Ok) return Fail(TEXT("rotate indoors"));
        if (RemoveNow && Layout->Take(User,Anchor)!=ETownEditResult::Ok) return Fail(TEXT("collect indoors"));
    }
    if (Phase==3)
    {
        const auto* Floor=Disk->Island.Layout.Rooms.Find(Address);
        if (WasRemoved || RemoveNow)
        {
            if (Floor || User->Inventory->Count(Item)!=8) return Fail(TEXT("empty house persisted"));
        }
        else if (!Floor || Floor->Furniture.Num()!=1 || Floor->Furniture[0]!=Expected || User->Inventory->Count(Item)!=7)
            return Fail(TEXT("delayed indoor autosave"));
        if (Visit==2)
        {
            // Quit while still inside. On the next launch the island loads first.
            if (Disk->Island.Layout.Rooms.Num()!=(ReadBack ? 2 : 3)) return Fail(TEXT("all address records"));
            UE_LOG(LogTemp,Display,TEXT("DecorGallery legacy profile v%d %s OK"),Original->Version,
                AfterCollection ? TEXT("empty room relaunch") : ReadBack ? TEXT("relaunch and collection") : TEXT("migration and autosave"));
            FPlatformMisc::RequestExit(false);
            return;
        }
        if (!Use(NAME_None)) return Fail(TEXT("return to island"));
    }
    Later();
}

FAutoConsoleCommandWithWorld Profile(TEXT("Town.DecorProfile"),TEXT("Exercise a disposable copy of an original orchard profile."),
    FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* World)
    {
        if (GIsEditor || !World || World->WorldType!=EWorldType::Game ||
            !World->GetMapName().EndsWith(TEXT("L_Orchard")) ||
            !FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()).Contains(TEXT("/Saved/DecorQA/")) ||
            !FParse::Param(FCommandLine::Get(),TEXT("TownTestProfile"))) return;
        Run(World,0);
    }));
}
#endif
