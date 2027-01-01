// Two independent game launches. Only disposable profiles inside Saved/DecorQA are eligible.
#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Core/Inventory/TownInventoryComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Object/Building/TownDoor.h"
#include "Player/Catalog/TownFurnitureBookComponent.h"
#include "Player/Character/TownPlayerCharacter.h"
#include "Player/Input/TownController.h"
#include "Town/Environment/TownIslandSubsystem.h"
#include "Town/Save/TownOrchardSave.h"
#include "TimerManager.h"

namespace TownCatalogDisk
{
void Visit(UWorld* World,bool bVerify)
{
    auto* PC=Cast<ATownController>(World->GetFirstPlayerController());
    auto* User=PC ? PC->GetPawn<ATownPlayerCharacter>() : nullptr;
    const bool bRead=FParse::Param(FCommandLine::Get(),TEXT("TownReadBack"));
    const bool bUpgrade=FParse::Param(FCommandLine::Get(),TEXT("TownLegacy"));
    const auto Fail=[](const TCHAR* Message)
    {
        UE_LOG(LogTemp,Error,TEXT("CatalogProfile failed %s"),Message);
        FPlatformMisc::RequestExit(false);
    };
    if (!User) return Fail(TEXT("missing player"));
    auto* Book=User->FurnitureBook.Get();
    auto* Bag=User->Inventory.Get();
    auto* Saves=World->GetSubsystem<UTownOrchardSaveSubsystem>();
    int32 OldVersion=0;
    if (bUpgrade)
    {
        auto* Earlier=Cast<UTownOrchardSave>(UGameplayStatics::LoadGameFromSlot(TEXT("OriginalCheck"),0));
        if (!Earlier || Earlier->Version>=UTownOrchardSave::CurrentVersion) return Fail(TEXT("source profile"));
        OldVersion=Earlier->Version;
        for (int32 I=0;I<Earlier->Personal.Bag.Num();++I)
        {
            const auto Stack=Earlier->Personal.Bag[I];
            if (!Stack.IsEmpty() && (Bag->GetSlot(I).Item!=Stack.Item || Bag->GetSlot(I).Quantity<Stack.Quantity))
                return Fail(TEXT("previous slot lost"));
            const auto* Spec=TownItems::Find(Stack.Item);
            if (Spec && Spec->IsFurniture() && !Book->Knows(Stack.Item)) return Fail(TEXT("old stack not recorded"));
        }
        for (FName Id : Earlier->Personal.StarterReceived) if (!Book->Knows(Id)) return Fail(TEXT("starter not recorded"));
        for (const auto& Piece : Earlier->Island.Layout.Furniture)
            if (!Book->Knows(Piece.Item)) return Fail(TEXT("island piece not recorded"));
        for (const auto& Room : Earlier->Island.Layout.Rooms)
            for (const auto& Piece : Room.Value.Furniture)
                if (!Book->Knows(Piece.Item)) return Fail(TEXT("room piece not recorded"));
        // Both halves of the old file arrived, and the file itself was kept.
        const auto* Now=Saves->Capture(User);
        const auto& A=Earlier->Island;
        const auto& B=Now->Island;
        if (Now->Personal.Coins<Earlier->Personal.Coins || Now->Personal.Recipes!=Earlier->Personal.Recipes ||
            Now->Personal.Storage!=Earlier->Personal.Storage || Now->Personal.Friends.Num()<Earlier->Personal.Friends.Num() ||
            Now->Personal.Work.Cups.Num()!=Earlier->Personal.Work.Cups.Num() || Now->Personal.bRodEquipped!=Earlier->Personal.bRodEquipped)
            return Fail(TEXT("personal record"));
        if (A.IslandSeed!=B.IslandSeed || A.Loan!=B.Loan || A.Museum.Num()!=B.Museum.Num() || A.CafeTill!=B.CafeTill ||
            A.Business.Name!=B.Business.Name || A.Staff.Num()!=B.Staff.Num() || A.Ledger.Till!=B.Ledger.Till ||
            A.Plants.Num()!=B.Plants.Num() || (A.FirstDate!=B.FirstDate && OldVersion>=12) || B.Clock<A.Clock ||
            A.Layout.Rooms.Num()!=B.Layout.Rooms.Num()) return Fail(TEXT("island record"));
        TArray<uint8> Original,Kept;
        UGameplayStatics::LoadDataFromSlot(Original,TEXT("OriginalCheck"),0);
        UGameplayStatics::LoadDataFromSlot(Kept,FString::Printf(TEXT("Orchard_v%d"),OldVersion),0);
        if (Original.IsEmpty() || Original!=Kept) return Fail(TEXT("no copy of the original"));
    }
    if (!bRead && !bVerify)
    {
        if (!bUpgrade && (Book->Count()!=0 || Saves->PendingGifts()!=9)) return Fail(TEXT("expected a new village"));
        if (!bUpgrade && !Saves->OfferFurniture(User)) return Fail(TEXT("parcel"));
        // An old file may come from an earlier run of this check.
        if ((Book->Knows(TownItems::Citrus) && !bUpgrade) || !Bag->TryAdd(TownItems::Citrus) ||
            !Bag->RemoveAt(Bag->FindSlot(TownItems::Citrus)) || !Book->Knows(TownItems::Citrus))
            return Fail(TEXT("discover and release last copy"));
        FTimerHandle Timer;
        World->GetTimerManager().SetTimer(Timer,FTimerDelegate::CreateWeakLambda(World,[World]{ Visit(World,true); }),1.1f,false);
        return;
    }
    auto* OnDisk=Cast<UTownOrchardSave>(UGameplayStatics::LoadGameFromSlot(TEXT("Orchard"),0));
    if (!OnDisk || OnDisk->Version!=UTownOrchardSave::CurrentVersion || OnDisk->Personal.Bag!=Bag->Snapshot() ||
        OnDisk->Personal.DiscoveredFurniture!=Book->Snapshot() || !Book->Knows(TownItems::Citrus) ||
        Bag->Count(TownItems::Citrus)!=0 || Book->Knows(TownItems::Easel))
        return Fail(TEXT("version, order, contents or unknown slot"));
    if (!bUpgrade && (Book->Count()!=10 || Saves->PendingGifts()!=0 || Bag->Count(TownItems::Chair)!=6))
        return Fail(TEXT("new game or repeated starter"));
    // An island from before the seeds keeps the village of the level. A new one grows from its seed, also after a relaunch.
    const int32 Seed=World->GetSubsystem<UTownIslandSubsystem>()->Seed();
    bool bMoved=false;
    for (TActorIterator<ATownDoor> It(World);It;++It)
        if (!It->bExit && It->Address==TEXT("Miso"))
            bMoved=FVector::Dist2D(It->GetActorLocation(),FVector(1300,0,0))>1.;
    if (Seed!=OnDisk->Island.IslandSeed || bMoved!=(Seed>0) || (bUpgrade && OldVersion<11 && Seed!=0)) return Fail(TEXT("the village is not where it was"));
    UE_LOG(LogTemp,Display,TEXT("CatalogProfile island %d"),Seed);
    UE_LOG(LogTemp,Display,TEXT("CatalogProfile v%d to v%d %s OK, %d known"),OldVersion,OnDisk->Version,
        bRead ? TEXT("relaunch") : TEXT("autosave"),Book->Count());
    FPlatformMisc::RequestExit(false);
}

FAutoConsoleCommandWithWorld Profile(TEXT("Town.CatalogProfile"),TEXT("Check a disposable furniture profile in Saved/DecorQA."),
    FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* World)
    {
        if (GIsEditor || !World || World->WorldType!=EWorldType::Game || !World->GetMapName().EndsWith(TEXT("L_Orchard")) ||
            !FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()).Contains(TEXT("/Saved/DecorQA/Catalog")) ||
            !FParse::Param(FCommandLine::Get(),TEXT("TownTestProfile")) ||
            FParse::Param(FCommandLine::Get(),TEXT("TownNoSave"))) return;
        Visit(World,false);
    }));
}
#endif
