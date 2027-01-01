#include "Town/Environment/TownIslandPlan.h"
#include "Misc/Crc.h"
#include "Town/Environment/TownIslandSubsystem.h"

namespace TownPlan
{
// Open ground around a building. The front faces south, toward the camera.
constexpr int32 Side=2, Behind=2, Front=5;
constexpr int32 TreeGap=4;
// Open on all sides, and further toward the camera.
const FIntPoint SquareFrom(-6,-3),SquareTo(7,8);

struct FGround
{
    const FTownIslandPlan::FLand Land;
    const FIntPoint First,Size;
    TBitArray<> Solid,Keep;

    explicit FGround(const FTownIslandPlan::FLand& Of) : Land(Of),
        First((Of.Dimensions-Of.Editable)/2-FIntPoint(Of.Beach,Of.Beach)),Size(Of.Editable+FIntPoint(Of.Beach,Of.Beach)*2)
    {
        Solid.Init(false,Size.X*Size.Y);
        Keep.Init(false,Size.X*Size.Y);
    }
    bool OnLand(FIntPoint Cell) const
    {
        const auto Local=Cell-First;
        return Local.X>=0 && Local.Y>=0 && Local.X<Size.X && Local.Y<Size.Y;
    }
    int32 Index(FIntPoint Cell) const { return (Cell.Y-First.Y)*Size.X+Cell.X-First.X; }
    void Mark(TBitArray<>& Map,FIntPoint From,FIntPoint To)
    {
        for (int32 Y=From.Y;Y<To.Y;++Y)
            for (int32 X=From.X;X<To.X;++X)
                if (OnLand({X,Y})) Map[Index({X,Y})]=true;
    }
    bool Hits(const TBitArray<>& Map,FIntPoint From,FIntPoint To) const
    {
        for (int32 Y=From.Y;Y<To.Y;++Y)
            for (int32 X=From.X;X<To.X;++X)
                if (!OnLand({X,Y}) || Map[Index({X,Y})]) return true;
        return false;
    }
    bool Claim(FIntPoint At,FIntPoint Plot)
    {
        const FIntPoint From=At-FIntPoint(Side,Behind),To=At+Plot+FIntPoint(Side,Front);
        if (Hits(Solid,From,To) || Hits(Keep,At,At+Plot)) return false;
        Mark(Solid,At,At+Plot);
        Mark(Keep,From,To);
        return true;
    }
};

FIntPoint Within(FRandomStream& Random,FIntPoint Low,FIntPoint High)
{
    const int32 X=Random.RandRange(Low.X,High.X);
    return FIntPoint(X,Random.RandRange(Low.Y,High.Y));
}

void Flow(FTownRiverCourse& River,const FGround& Ground,FRandomStream& Random)
{
    River=FTownRiverCourse();
    River.bEastward=Random.RandRange(0,1)==1;
    River.Start=River.bEastward ? Ground.First.X : Ground.First.Y;
    const int32 Reaches=(River.bEastward ? Ground.Size.X : Ground.Size.Y)/FTownRiverCourse::Reach;
    const int32 Center=(River.bEastward ? Ground.Land.Dimensions.Y : Ground.Land.Dimensions.X)/2;
    // Beside the middle of the island, never through it. An eastward river has less room.
    const int32 Base=Center+(Random.RandRange(0,1) ? 1 : -1)*(River.bEastward ? Random.RandRange(13,19) : Random.RandRange(15,25));
    const int32 Mid=Reaches/2;
    River.Bridges={Random.RandRange(1,Mid-1),Random.RandRange(Mid+1,Reaches-2)};
    River.Line.Add(Base+Random.RandRange(-3,3));
    for (int32 I=0;I<Reaches;++I)
    {
        const int32 Here=River.Line.Last();
        // The banks run straight over the sand and under a bridge.
        const bool bStraight=River.Bridges.Contains(I) || I==0 || I==Reaches-1;
        const int32 Next=bStraight ? Here : FMath::Clamp(Here+Random.RandRange(-3,3),Base-5,Base+5);
        River.Line.Add(Next);
    }
}

bool Arrange(FTownIslandPlan& Plan,FRandomStream& Random,const FTownIslandPlan::FLand& Land,const TArray<FTownSite>& Wanted)
{
    FGround Ground(Land);
    Plan.Sites.Reset();
    Flow(Plan.River,Ground,Random);
    for (int32 Y=Ground.First.Y;Y<Ground.First.Y+Ground.Size.Y;++Y)
        for (int32 X=Ground.First.X;X<Ground.First.X+Ground.Size.X;++X)
        {
            const FIntPoint Cell(X,Y);
            if (Plan.River.IsBridgeEnd(Cell) || Plan.River.IsBridge(Cell)) Ground.Keep[Ground.Index(Cell)]=true;
            if (!Plan.River.IsWet(Cell) || Plan.River.IsBridge(Cell)) continue;
            Ground.Solid[Ground.Index(Cell)]=true;
            Ground.Mark(Ground.Keep,Cell-FIntPoint(1,1),Cell+FIntPoint(2,2));
        }

    const FIntPoint Low=(Land.Dimensions-Land.Editable)/2+FIntPoint(2,2),High=Low+Land.Editable-FIntPoint(5,5);
    Plan.Square=Land.Dimensions/2+Within(Random,{-5,-3},{5,4});
    if (Ground.Hits(Ground.Solid,Plan.Square+SquareFrom,Plan.Square+SquareTo)) return false;
    Ground.Mark(Ground.Keep,Plan.Square+SquareFrom,Plan.Square+SquareTo);

    TArray<FIntPoint> Trunks;
    for (const auto& Site : Wanted)
    {
        bool bPlaced=false;
        for (int32 Try=0;Try<400 && !bPlaced;++Try)
        {
            FIntPoint At;
            if (Site.Kind<=ETownSite::Pond)
            {
                // What everybody visits stays around the square. Homes may lie further out.
                const FIntPoint Far=Site.Kind==ETownSite::Home ? FIntPoint(33,24) : FIntPoint(23,18);
                At=Plan.Square+Within(Random,Far*-1,Far)-Site.Size/2;
                const FIntPoint End=At+Site.Size-FIntPoint(1,1);
                if (At.X<Low.X || At.Y<Low.Y || End.X>High.X || End.Y>High.Y) continue;
                bPlaced=Ground.Claim(At,Site.Size);
            }
            else
            {
                // Half of the wild trees join a grove. Three fruit trees stand near the square.
                const bool bNear=Site.Kind==ETownSite::Fruit && Trunks.Num()<3;
                const bool bGrove=Site.Kind==ETownSite::Tree && !Trunks.IsEmpty() && Random.RandRange(0,1)==1;
                if (bNear) At=Plan.Square+Within(Random,{-15,-12},{15,12});
                else if (bGrove) At=Trunks[Random.RandRange(0,Trunks.Num()-1)]+Within(Random,{-7,-7},{7,7});
                else At=Within(Random,Low,High);
                if (At.X<Low.X || At.Y<Low.Y || At.X>High.X || At.Y>High.Y || Ground.Keep[Ground.Index(At)] ||
                    Trunks.ContainsByPredicate([At](FIntPoint Other){ return (Other-At).SizeSquared()<TreeGap*TreeGap; })) continue;
                Trunks.Add(At);
                Ground.Solid[Ground.Index(At)]=true;
                bPlaced=true;
            }
            if (bPlaced) Plan.Sites.Add(Site.Id,At);
        }
        if (!bPlaced) return false;
    }

    TBitArray<> Seen(false,Ground.Solid.Num());
    TArray<FIntPoint> Next={Plan.Square};
    Seen[Ground.Index(Plan.Square)]=true;
    while (!Next.IsEmpty())
    {
        const auto Cell=Next.Pop(EAllowShrinking::No);
        for (const FIntPoint Step : {FIntPoint(1,0),FIntPoint(-1,0),FIntPoint(0,1),FIntPoint(0,-1)})
        {
            const auto To=Cell+Step;
            if (!Ground.OnLand(To) || Ground.Solid[Ground.Index(To)] || Seen[Ground.Index(To)]) continue;
            Seen[Ground.Index(To)]=true;
            Next.Add(To);
        }
    }
    for (const auto& Site : Wanted)
    {
        const auto At=Plan.Sites.FindChecked(Site.Id);
        // One step past the wall is the doorstep, the counter, the shore or the foot of the tree.
        if (!Seen[Ground.Index(At+FIntPoint(Site.Size.X/2,Site.Size.Y+(Site.Kind<=ETownSite::Home ? 1 : 0)))]) return false;
    }
    // Both banks and both beaches.
    for (int32 I=0;I<Seen.Num();++I)
        if (!Seen[I] && !Ground.Solid[I]) return false;
    return true;
}
}

double FTownRiverCourse::Middle(double Along,double& Slope) const
{
    const double At=FMath::Clamp(Along/Reach,0.,double(Line.Num()-1));
    const int32 I=FMath::Min(FMath::FloorToInt32(At),Line.Num()-2);
    const double T=At-I,Shift=Line[I+1]-Line[I];
    // The same curve as the reaches in Tools/Art/build_river.py.
    Slope=Shift*6*T*(1-T)/Reach;
    return Line[I]+Shift*T*T*(3-2*T);
}

bool FTownRiverCourse::IsWet(FIntPoint Cell) const
{
    if (IsEmpty()) return false;
    double Slope;
    const double Along=(bEastward ? Cell.X : Cell.Y)+.5-Start,Across=(bEastward ? Cell.Y : Cell.X)+.5;
    const double Away=Across-Middle(Along,Slope);
    // 165 cm to the edge of the bank and a person's width.
    return Away*Away<2.1*2.1*(1+Slope*Slope);
}

bool FTownRiverCourse::IsBridge(FIntPoint Cell) const
{
    const int32 Along=(bEastward ? Cell.X : Cell.Y)-Start;
    if (IsEmpty() || Along<0 || !Bridges.Contains(Along/Reach)) return false;
    const int32 Step=Along%Reach,Across=(bEastward ? Cell.Y : Cell.X)-Line[Along/Reach];
    return Step>=BridgeFrom && Step<BridgeTo && Across>=-3 && Across<3;
}

bool FTownRiverCourse::IsBridgeEnd(FIntPoint Cell) const
{
    const int32 Along=(bEastward ? Cell.X : Cell.Y)-Start;
    if (IsEmpty() || Along<0 || !Bridges.Contains(Along/Reach)) return false;
    const int32 Step=Along%Reach,Across=(bEastward ? Cell.Y : Cell.X)-Line[Along/Reach];
    return Step>=BridgeFrom && Step<BridgeTo && Across>=-5 && Across<5 && !IsBridge(Cell);
}

bool FTownIslandPlan::Make(int32 Seed,const FLand& Land,TArray<FTownSite> Wanted)
{
    // The order things happen to be stored in the level must not matter.
    Wanted.Sort([](const FTownSite& A,const FTownSite& B){ return A.Kind!=B.Kind ? A.Kind<B.Kind : A.Id.LexicalLess(B.Id); });
    for (int32 Attempt=0;Attempt<64;++Attempt)
    {
        auto Random=UTownIslandSubsystem::Stream(Seed,TEXT("Layout"),Attempt);
        if (TownPlan::Arrange(*this,Random,Land,Wanted)) return true;
    }
    *this=FTownIslandPlan();
    return false;
}

uint32 FTownIslandPlan::Fingerprint() const
{
    FString All=FString::Printf(TEXT("%d %d,%d"),River.bEastward,Square.X,Square.Y);
    for (const int32 Joint : River.Line) All+=FString::Printf(TEXT(" %d"),Joint);
    for (const int32 Bridge : River.Bridges) All+=FString::Printf(TEXT(" b%d"),Bridge);
    TArray<FName> Ids;
    Sites.GenerateKeyArray(Ids);
    Ids.Sort(FNameLexicalLess());
    for (const FName Id : Ids) All+=FString::Printf(TEXT(" %s:%d,%d"),*Id.ToString(),Sites[Id].X,Sites[Id].Y);
    return FCrc::StrCrc32(*All.ToLower());
}
