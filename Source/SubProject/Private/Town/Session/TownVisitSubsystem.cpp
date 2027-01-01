#include "Town/Session/TownVisitSubsystem.h"
#include "Core/Character/TownCharacterBase.h"
#include "Core/Time/TownClockSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "TimerManager.h"
#include "Town/Decoration/TownDecorationSubsystem.h"
#include "Town/Environment/TownGrid.h"
#include "Town/Environment/TownIslandSubsystem.h"
#include "Town/Environment/TownWalkMap.h"
#include "Object/Collectible/TownAppleTree.h"
#include "Town/Harvest/TownDigSubsystem.h"
#include "Town/Harvest/TownGardenSubsystem.h"
#include "Town/Harvest/TownNetSubsystem.h"
#include "Town/Save/TownOrchardSave.h"
#include "Town/Session/TownGameState.h"
#include "Town/Session/TownSessionSubsystem.h"

void UTownVisitSubsystem::OnWorldBeginPlay(UWorld& World)
{
    Super::OnWorldBeginPlay(World);
    bAway=World.GetNetMode()==NM_Client;
    World.GetSubsystem<UTownDecorationSubsystem>()->OnChanged.AddWeakLambda(this,[this]{ bRedraw=true; });
    World.GetTimerManager().SetTimer(Timer,this,&ThisClass::Update,.1f,true);
}

void UTownVisitSubsystem::Deinitialize()
{
    GetWorld()->GetTimerManager().ClearTimer(Timer);
    Super::Deinitialize();
}

void UTownVisitSubsystem::Update()
{
    if (bAway) Follow();
    else if (GetWorld()->GetNetMode()==NM_ListenServer) Publish();
}

void UTownVisitSubsystem::Publish()
{
    auto* State=GetWorld()->GetGameState<ATownGameState>();
    const auto* Layout=GetWorld()->GetSubsystem<UTownDecorationSubsystem>();
    const auto* Grid=Layout->IslandGrid();
    if (!State || !Grid) return;
    PublishField(*State);
    auto& News=State->News;
    const auto* Clock=GetWorld()->GetSubsystem<UTownClockSubsystem>();
    const int32 Seed=GetWorld()->GetSubsystem<UTownIslandSubsystem>()->Seed();
    const double Offset=Clock->Elapsed()-GetWorld()->GetTimeSeconds();
    if (News.Issue && !bRedraw && News.Seed==Seed && News.FirstDate==Clock->Epoch().GetTicks() &&
        FMath::Abs(News.ClockOffset-Offset)<.05) return;
    News.Seed=Seed;
    News.FirstDate=Clock->Epoch().GetTicks();
    News.ClockOffset=Offset;
    if (bRedraw)
    {
        News.Furniture=Layout->Pieces(false);
        const FIntPoint Size=Grid->Dimensions;
        News.Paths.Init(0,(Size.X*Size.Y+3)/4);
        for (int32 Cell=0;Cell<Size.X*Size.Y;++Cell)
            News.Paths[Cell/4]|=uint8(Layout->IslandPath({Cell%Size.X,Cell/Size.X}))<<(Cell%4*2);
        bRedraw=false;
    }
    ++News.Issue;
    State->ForceNetUpdate();
}

void UTownVisitSubsystem::PublishField(ATownGameState& State) const
{
    const auto& Old=State.Field;
    FTownFieldNews News;
    News.Issue=Old.Issue;
    for (TActorIterator<ATownAppleTree> It(GetWorld());It;++It)
    {
        if (It->TreeId.IsNone() || It->IsRipe()) continue;
        double RipeAt=GetWorld()->GetTimeSeconds()+It->Remaining();
        // The timer is not exact enough to compare.
        const auto* Known=Old.Bare.FindByPredicate([&](const auto& Tree){ return Tree.Tree==It->TreeId; });
        if (Known && FMath::Abs(Known->RipeAt-RipeAt)<.1) RipeAt=Known->RipeAt;
        News.Bare.Add({It->TreeId,RipeAt});
    }
    News.Plants=GetWorld()->GetSubsystem<UTownGardenSubsystem>()->Snapshot();
    const auto* Dig=GetWorld()->GetSubsystem<UTownDigSubsystem>();
    const auto Taken=Dig->Snapshot().Taken;
    for (const auto& Pair : Dig->Sites()) News.Buried.Add({0,Pair.Value,Pair.Key,Taken.Contains(Pair.Key)});
    for (const auto& Pair : GetWorld()->GetSubsystem<UTownNetSubsystem>()->Swarm())
        News.Airborne.Add({Pair.Key,Pair.Value.Item,Pair.Value.Cell,false});
    if (Old.Issue && FTownFieldNews::StaticStruct()->CompareScriptStruct(&News,&Old,0)) return;
    ++News.Issue;
    State.Field=MoveTemp(News);
    State.ForceNetUpdate();
}

void UTownVisitSubsystem::Grow(const FTownFieldNews& News,double HostTime)
{
    TMap<FName,double> Bare;
    for (const auto& Tree : News.Bare) Bare.Add(Tree.Tree,Tree.RipeAt);
    for (TActorIterator<ATownAppleTree> It(GetWorld());It;++It)
    {
        const float Left=FMath::Max(0.,Bare.FindRef(It->TreeId)-HostTime);
        if (FMath::Abs(Left-It->Remaining())<.3f) continue;
        if (It->IsRipe() && SeenField) It->Sway();
        It->SetRemaining(Left);
    }
    GetWorld()->GetSubsystem<UTownGardenSubsystem>()->Restore(News.Plants);
    TMap<FIntPoint,FName> Buried;
    TArray<FIntPoint> Taken;
    for (const auto& Find : News.Buried)
    {
        Buried.Add(Find.Cell,Find.Item);
        if (Find.bTaken) Taken.Add(Find.Cell);
    }
    GetWorld()->GetSubsystem<UTownDigSubsystem>()->Show(Buried,Taken);
    TMap<int32,UTownNetSubsystem::FFlight> Airborne;
    for (const auto& Find : News.Airborne)
    {
        auto& Flight=Airborne.Add(Find.Id);
        Flight.Item=Find.Item;
        Flight.Cell=Find.Cell;
    }
    GetWorld()->GetSubsystem<UTownNetSubsystem>()->Show(Airborne);
}

bool UTownVisitSubsystem::Furnish(const FTownIslandNews& News)
{
    auto* Layout=GetWorld()->GetSubsystem<UTownDecorationSubsystem>();
    const FIntPoint Size=Layout->IslandGrid()->Dimensions;
    FTownIslandLayout Next;
    Next.Furniture=News.Furniture;
    if (News.Paths.Num()!=(Size.X*Size.Y+3)/4) return false;
    for (int32 Cell=0;Cell<Size.X*Size.Y;++Cell)
        if (const auto Type=ETownPath(News.Paths[Cell/4]>>(Cell%4*2)&3); Type!=ETownPath::Grass)
            Next.Paths.Add({Cell%Size.X,Cell/Size.X},Type);
    return Layout->Restore(Next);
}

void UTownVisitSubsystem::Follow()
{
    const auto* State=GetWorld()->GetGameState<ATownGameState>();
    const auto* PC=GetWorld()->GetFirstPlayerController();
    auto* Guest=PC ? PC->GetPawn<ATownCharacterBase>() : nullptr;
    if (bGaveUp || !State || !State->News.Issue || !Guest || !Guest->HasActorBegunPlay() || !Guest->IsPlayerControlled() ||
        !GetWorld()->GetSubsystem<UTownDecorationSubsystem>()->IslandGrid()) return;
    const auto& News=State->News;
    auto* Clock=GetWorld()->GetSubsystem<UTownClockSubsystem>();
    const FDateTime FirstDate(News.FirstDate);
    const double Now=News.ClockOffset+State->GetServerWorldTimeSeconds();
    if (!bArrived)
    {
        if (!GetWorld()->GetSubsystem<UTownIslandSubsystem>()->Restore(News.Seed) || !Clock->Restore(Now,FirstDate))
        {
            bGaveUp=true;
            GetWorld()->GetGameInstance()->GetSubsystem<UTownSessionSubsystem>()->Leave(
                NSLOCTEXT("TownVisit","NoIsland","친구의 섬을 불러오지 못했어요."));
            return;
        }
        bArrived=true;
        UE_LOG(LogTemp,Display,TEXT("Visiting island %d at %s"),News.Seed,*Clock->Calendar().ToString());
        GetWorld()->GetSubsystem<UTownOrchardSaveSubsystem>()->StartAway(Guest);
    }
    else if (FirstDate!=Clock->Epoch() || FMath::Abs(Now-Clock->Elapsed())>.5) Clock->Follow(Now,FirstDate);
    if (Seen!=News.Issue)
    {
        Seen=News.Issue;
        if (!Furnish(News)) UE_LOG(LogTemp,Warning,TEXT("The host's furniture does not fit on island %d"),News.Seed);
    }
    if (SeenField==State->Field.Issue) return;
    Grow(State->Field,State->GetServerWorldTimeSeconds());
    SeenField=State->Field.Issue;
}

FVector UTownVisitSubsystem::Doorstep(const FVector& Start) const
{
    const auto* Layout=GetWorld()->GetSubsystem<UTownDecorationSubsystem>();
    const auto* Grid=Layout->IslandGrid();
    FIntPoint First;
    if (!Grid || !Grid->WorldToCell(Start,First)) return Start;
    FTownWalkMap Map;
    Map.Build(*GetWorld(),*Grid,*Layout);
    const FCollisionShape Body=FCollisionShape::MakeSphere(45.f);
    // Nearest first, and only where somebody can walk to from the start.
    TArray<FIntPoint> Line={First};
    TSet<FIntPoint> Known={First};
    for (int32 I=0;I<Line.Num();++I)
    {
        FVector Place=Map.Center(Line[I]);
        Place.Z=Start.Z;
        if (Map.IsOpen(Line[I]) && !GetWorld()->OverlapAnyTestByObjectType(Place,FQuat::Identity,ECC_Pawn,Body)) return Place;
        for (const FIntPoint Side : {FIntPoint(1,0),FIntPoint(-1,0),FIntPoint(0,1),FIntPoint(0,-1)})
        {
            const FIntPoint Next=Line[I]+Side;
            if (!Map.IsOpen(Next) || Known.Contains(Next)) continue;
            Known.Add(Next);
            Line.Add(Next);
        }
    }
    return Start;
}
