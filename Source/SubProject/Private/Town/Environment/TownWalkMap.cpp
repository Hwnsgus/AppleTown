#include "Town/Environment/TownWalkMap.h"
#include "Components/PrimitiveComponent.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "EngineUtils.h"
#include "NPC/Service/TownServiceNPC.h"
#include "Object/Building/TownCafe.h"
#include "Object/Collectible/TownPickup.h"
#include "Object/Furniture/TownFurniture.h"
#include "Town/Decoration/TownDecorationSubsystem.h"
#include "Town/Environment/TownGrid.h"

void FTownWalkMap::Build(UWorld& World,const ATownGrid& Ground,const UTownDecorationSubsystem& Decoration)
{
    Grid=&Ground;
    Layout=&Decoration;
    bRoom=&Ground!=Decoration.IslandGrid();
    Size=Ground.Dimensions;
    Fixed.Init(true,Size.X*Size.Y);
    const FIntPoint Land=Ground.WalkableSize();
    const FIntPoint First=(Size-Land)/2;
    const FCollisionShape Body=FCollisionShape::MakeCapsule(37.f,80.f);
    FCollisionQueryParams Params(SCENE_QUERY_STAT(TownWalkMap),false,&Ground);
    TArray<FOverlapResult> Hits;
    for (int32 Y=First.Y;Y<First.Y+Land.Y;++Y)
        for (int32 X=First.X;X<First.X+Land.X;++X)
        {
            const FIntPoint Cell(X,Y);
            Hits.Reset();
            World.OverlapMultiByChannel(Hits,Ground.CellCenter(Cell)+FVector(0,0,95),FQuat::Identity,ECC_Pawn,Body,Params);
            Fixed[Index(Cell)]=Hits.ContainsByPredicate([](const FOverlapResult& Hit)
            {
                const auto* Actor=Hit.GetActor();
                return Hit.bBlockingHit && Actor && !Actor->IsA<APawn>() && !Actor->IsA<ATownFurniture>() && !Actor->IsA<ATownPickup>();
            });
        }
    // Only the person at work goes behind the counter.
    for (TActorIterator<ATownCafe> It(&World);It;++It)
        for (const FVector& Place : It->StaffLane())
            if (FIntPoint Cell; Ground.WorldToCell(Place,Cell)) Fixed[Index(Cell)]=true;
    // People with a job never step aside.
    for (TActorIterator<ATownServiceNPC> It(&World);It;++It)
        if (FIntPoint Cell; Ground.WorldToCell(It->GetActorLocation(),Cell)) Fixed[Index(Cell)]=true;
}

void FTownWalkMap::Reset()
{
    Grid.Reset();
    Layout.Reset();
    Fixed.Empty();
}

bool FTownWalkMap::IsOpen(FIntPoint Cell) const
{
    return Cell.X>=0 && Cell.Y>=0 && Cell.X<Size.X && Cell.Y<Size.Y && !Fixed[Index(Cell)] &&
        Layout.IsValid() && (bRoom ? Layout->ActiveGrid()==Grid.Get() && Layout->At(Cell).Item.IsNone() : Layout->IslandPiece(Cell).Item.IsNone());
}

FIntPoint FTownWalkMap::CellAt(const FVector& World) const
{
    FIntPoint Cell(-1,-1);
    if (Grid.IsValid()) Grid->WorldToCell(World,Cell);
    return Cell;
}

FVector FTownWalkMap::Center(FIntPoint Cell) const
{
    return Grid.IsValid() ? Grid->CellCenter(Cell) : FVector::ZeroVector;
}

bool FTownWalkMap::FindOpenNear(FIntPoint Middle,int32 Radius,FRandomStream& Random,FIntPoint& Cell) const
{
    for (int32 Attempt=0;Attempt<40;++Attempt)
    {
        Cell=Middle+FIntPoint(Random.RandRange(-Radius,Radius),Random.RandRange(-Radius,Radius));
        if (IsOpen(Cell)) return true;
    }
    return false;
}

bool FTownWalkMap::Find(const FVector& From,FIntPoint Goal,TArray<FVector>& Route) const
{
    Route.Reset();
    const FIntPoint Start=CellAt(From);
    if (!IsReady() || Start.X<0 || !IsOpen(Goal)) return false;
    if (Start==Goal)
    {
        Route.Add(Center(Goal));
        return true;
    }
    constexpr float RoadCost=.6f;
    const auto Guess=[Goal](FIntPoint Cell)
    {
        const float X=FMath::Abs(Cell.X-Goal.X),Y=FMath::Abs(Cell.Y-Goal.Y);
        return RoadCost*(FMath::Max(X,Y)+.4142f*FMath::Min(X,Y));
    };
    struct FNode
    {
        float Score;
        FIntPoint Cell;
        bool operator<(const FNode& Other) const { return Score<Other.Score; }
    };
    TArray<float> Cost;
    Cost.Init(TNumericLimits<float>::Max(),Size.X*Size.Y);
    TArray<int8> Came;
    Came.Init(-1,Size.X*Size.Y);
    TBitArray<> Done(false,Size.X*Size.Y);
    TArray<FNode> Heap;
    const FIntPoint Steps[]={{0,-1},{1,0},{0,1},{-1,0},{1,-1},{1,1},{-1,1},{-1,-1}};
    Cost[Index(Start)]=0;
    Heap.HeapPush({Guess(Start),Start});
    while (!Heap.IsEmpty())
    {
        FNode Node;
        Heap.HeapPop(Node,EAllowShrinking::No);
        if (Done[Index(Node.Cell)]) continue;
        Done[Index(Node.Cell)]=true;
        if (Node.Cell==Goal) break;
        for (int32 I=0;I<8;++I)
        {
            const FIntPoint To=Node.Cell+Steps[I];
            if (!IsOpen(To) || Done[Index(To)]) continue;
            // Never squeeze diagonally between two blocked corners.
            if (I>=4 && (!IsOpen(Node.Cell+FIntPoint(Steps[I].X,0)) || !IsOpen(Node.Cell+FIntPoint(0,Steps[I].Y)))) continue;
            const float Step=(I<4 ? 1.f : 1.4142f)*(bRoom || Layout->IslandPath(To)==ETownPath::Grass ? 1.f : RoadCost);
            const float Total=Cost[Index(Node.Cell)]+Step;
            if (Total>=Cost[Index(To)]) continue;
            Cost[Index(To)]=Total;
            Came[Index(To)]=I;
            Heap.HeapPush({Total+Guess(To),To});
        }
    }
    if (Came[Index(Goal)]<0) return false;
    for (FIntPoint Cell=Goal;Cell!=Start;Cell-=Steps[Came[Index(Cell)]]) Route.Add(Center(Cell));
    Algo::Reverse(Route);
    return true;
}
