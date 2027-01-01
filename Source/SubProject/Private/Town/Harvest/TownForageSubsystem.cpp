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
#include "Town/Environment/TownIslandSubsystem.h"
#include "Town/Harvest/TownHarvestSubsystem.h"
#include "Town/Museum/TownMuseumSubsystem.h"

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

FName UTownForageSubsystem::PickFossil(const TMap<FName,int32>& Lying)
{
    const auto* Museum=GetWorld()->GetSubsystem<UTownMuseumSubsystem>();
    TArray<FName> Missing,Rest;
    for (const FName Item : UTownMuseumSubsystem::Wanted(TEXT("Fossil")))
        if (!Lying.Contains(Item)) (Museum->Has(Item) ? Rest : Missing).Add(Item);
    const auto& From=Missing.IsEmpty() ? Rest : Missing;
    return From.IsEmpty() ? NAME_None : From[Random.RandRange(0,From.Num()-1)];
}

void UTownForageSubsystem::Fill()
{
    auto* Grid=GetWorld()->GetSubsystem<UTownDecorationSubsystem>()->IslandGrid();
    if (!bRunning || !Map.IsReady() || !Grid) return;
    Filled=GetWorld()->GetSubsystem<UTownClockSubsystem>()->Quarter();
    Random=GetWorld()->GetSubsystem<UTownIslandSubsystem>()->Stream(TEXT("Forage"),Filled);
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
    for (auto It=GetWorld()->GetPlayerControllerIterator();It;++It)
        if (const auto* PC=It->Get(); PC && PC->GetPawn()) Taken.Add(PC->GetPawn()->GetActorLocation());
    auto* Harvest=GetWorld()->GetSubsystem<UTownHarvestSubsystem>();
    const auto Lay=[&](FName Item)
    {
        FIntPoint Cell;
        if (!Pick(Item,Cell)) return false;
        FVector Place=Map.Center(Cell)+FVector(Random.FRandRange(-22.f,22.f),Random.FRandRange(-22.f,22.f),12);
        if (Taken.ContainsByPredicate([&](const FVector& Other){ return FVector::DistSquared2D(Other,Place)<FMath::Square(130.); })) return false;
        auto* Drop=Harvest->SpawnItem(Item,Place,Place,0.f,true);
        if (!Drop) return false;
        Drop->SetActorRotation(FRotator(0,Random.FRandRange(-40.f,40.f),0));
        Taken.Add(Place);
        ++Lying.FindOrAdd(Item);
        return true;
    };
    for (const FName Item : Materials)
        for (int32 Attempt=0;Lying.FindRef(Item)<Limit(Item) && Attempt<Limit(Item)*8;++Attempt) Lay(Item);
    int32 Fossils=0;
    for (const FName Item : UTownMuseumSubsystem::Wanted(TEXT("Fossil"))) Fossils+=Lying.FindRef(Item);
    for (int32 Attempt=0;Fossils<FossilLimit && Attempt<FossilLimit*12;++Attempt)
        if (const FName Item=PickFossil(Lying); !Item.IsNone() && Lay(Item)) ++Fossils;
    Harvest->OnWorldItemsChanged.Broadcast();
}
