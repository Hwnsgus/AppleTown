#include "Town/Harvest/TownForageSubsystem.h"
#include "Core/Inventory/TownItems.h"
#include "Core/Time/TownClockSubsystem.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Object/Building/TownCafe.h"
#include "Object/Building/TownDoor.h"
#include "Object/Building/TownStall.h"
#include "Object/Collectible/TownAppleTree.h"
#include "Object/Collectible/TownPickup.h"
#include "Town/Decoration/TownDecorationSubsystem.h"
#include "Town/Environment/TownGrid.h"
#include "Town/Harvest/TownHarvestSubsystem.h"

namespace
{
const FName Materials[]={TownItems::Branch,TownItems::Stone,TownItems::Flower,TownItems::Shell};
}

int32 UTownForageSubsystem::Limit(FName Item)
{
    return Item==TownItems::Branch ? 16 : Item==TownItems::Stone ? 9 : Item==TownItems::Flower ? 9 : Item==TownItems::Shell ? 8 : 0;
}

void UTownForageSubsystem::Start()
{
    auto* Layout=GetWorld()->GetSubsystem<UTownDecorationSubsystem>();
    const auto* Grid=Layout->IslandGrid();
    if (bRunning || !Grid) return;
    bRunning=true;
    Random.GenerateNewSeed();
    Map.Build(*GetWorld(),*Grid,*Layout);
    Trees.Reset();
    for (TActorIterator<ATownAppleTree> It(GetWorld());It;++It) Trees.Add(Map.CellAt(It->GetActorLocation()));
    // Fir and blossom trunks are the only narrow scenery.
    for (TActorIterator<ATownScenery> It(GetWorld());It;++It)
        if (It->HalfSize.X>0 && It->HalfSize.X<40 && !It->IsA<ATownDoor>()) Trees.Add(Map.CellAt(It->GetActorLocation()));
    auto* Clock=GetWorld()->GetSubsystem<UTownClockSubsystem>();
    Clock->OnPhaseChanged.AddUObject(this,&ThisClass::OnPhase);
    if (Filled!=Clock->Quarter()) Fill();
}

void UTownForageSubsystem::Stop()
{
    if (!bRunning) return;
    bRunning=false;
    if (auto* Clock=GetWorld()->GetSubsystem<UTownClockSubsystem>()) Clock->OnPhaseChanged.RemoveAll(this);
    Map.Reset();
    Trees.Reset();
}

void UTownForageSubsystem::Deinitialize()
{
    Stop();
    Super::Deinitialize();
}

void UTownForageSubsystem::OnPhase(int32 Day,ETownPhase Phase)
{
    Fill();
}

bool UTownForageSubsystem::Pick(FName Item,FIntPoint& Cell)
{
    const auto* Layout=GetWorld()->GetSubsystem<UTownDecorationSubsystem>();
    const auto* Grid=Layout->IslandGrid();
    if (Item==TownItems::Branch)
        return !Trees.IsEmpty() && Map.FindOpenNear(Trees[Random.RandRange(0,Trees.Num()-1)],2,Random,Cell);
    if (Item==TownItems::Shell)
    {
        // Only the sand between the lawn and the water.
        const FIntPoint Land=Grid->WalkableSize(),First=(Grid->Dimensions-Land)/2;
        for (int32 Attempt=0;Attempt<60;++Attempt)
        {
            Cell=First+FIntPoint(Random.RandRange(0,Land.X-1),Random.RandRange(0,Land.Y-1));
            if (!Grid->IsInEditableBounds(Cell,{1,1}) && Map.IsOpen(Cell)) return true;
        }
        return false;
    }
    // Stones and flowers grow in the grass, more often around the square than at the edges.
    return Map.FindOpenNear(Grid->Dimensions/2,Random.FRand()<.5f ? 14 : 29,Random,Cell) &&
        Grid->IsInEditableBounds(Cell,{1,1}) && Layout->IslandPath(Cell)==ETownPath::Grass;
}

void UTownForageSubsystem::Fill()
{
    auto* Grid=GetWorld()->GetSubsystem<UTownDecorationSubsystem>()->IslandGrid();
    if (!bRunning || !Map.IsReady() || !Grid) return;
    Filled=GetWorld()->GetSubsystem<UTownClockSubsystem>()->Quarter();
    TMap<FName,int32> Lying;
    TArray<FVector> Taken;
    for (TActorIterator<ATownPickup> It(GetWorld());It;++It)
    {
        ++Lying.FindOrAdd(It->ItemId());
        Taken.Add(It->RestLocation());
    }
    for (TActorIterator<ATownDoor> It(GetWorld());It;++It) Taken.Add(It->Landing());
    for (TActorIterator<ATownStall> It(GetWorld());It;++It) Taken.Add(It->Landing());
    for (TActorIterator<ATownCafe> It(GetWorld());It;++It)
    {
        Taken.Append(It->StaffLane());
        for (int32 I=0;I<ATownCafe::Seats;++I) Taken.Add(It->CustomerSpot(I));
    }
    if (const auto* PC=GetWorld()->GetFirstPlayerController(); PC && PC->GetPawn()) Taken.Add(PC->GetPawn()->GetActorLocation());
    auto* Harvest=GetWorld()->GetSubsystem<UTownHarvestSubsystem>();
    for (const FName Item : Materials)
        for (int32 Attempt=0,Count=Lying.FindRef(Item);Count<Limit(Item) && Attempt<Limit(Item)*8;++Attempt)
        {
            FIntPoint Cell;
            if (!Pick(Item,Cell)) continue;
            FVector Place=Map.Center(Cell)+FVector(Random.FRandRange(-22.f,22.f),Random.FRandRange(-22.f,22.f),12);
            if (Taken.ContainsByPredicate([&](const FVector& Other){ return FVector::DistSquared2D(Other,Place)<FMath::Square(130.); })) continue;
            auto* Drop=Harvest->SpawnItem(Item,Place,Place,0.f,true);
            if (!Drop) continue;
            Drop->SetActorRotation(FRotator(0,Random.FRandRange(-40.f,40.f),0));
            Taken.Add(Place);
            ++Count;
        }
    Harvest->OnWorldItemsChanged.Broadcast();
}
