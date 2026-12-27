#include "Town/Environment/TownGrid.h"
#include "Components/BoxComponent.h"

ATownGrid::ATownGrid()
{
    auto* Origin = CreateDefaultSubobject<USceneComponent>(TEXT("Origin"));
    SetRootComponent(Origin);
    Origin->SetMobility(EComponentMobility::Static);
    auto Box = [&](FName Name)
    {
        auto* Part = CreateDefaultSubobject<UBoxComponent>(Name);
        Part->SetupAttachment(Origin);
        Part->SetMobility(EComponentMobility::Static);
        Part->SetCollisionProfileName(TEXT("BlockAll"));
        Part->SetGenerateOverlapEvents(false);
        Part->SetVisibility(false);
        return Part;
    };
    Floor = Box(TEXT("Floor"));
    for (const TCHAR* Name : { TEXT("North"), TEXT("South"), TEXT("East"), TEXT("West") })
        Borders.Add(Box(Name));
}

void ATownGrid::OnConstruction(const FTransform& Transform)
{
    Super::OnConstruction(Transform);
    Rebuild();
}

void ATownGrid::Configure(FIntPoint FullSize, FIntPoint EditSize, int32 Shore, float UnitCm)
{
    Dimensions = FullSize;
    Editable = EditSize;
    Beach = Shore;
    TileCm = UnitCm;
    Rebuild();
}

void ATownGrid::Rebuild()
{
    TileCm = FMath::Clamp(TileCm,1.f,10000.f);
    Dimensions = Dimensions.ComponentMax(FIntPoint(1,1)).ComponentMin(FIntPoint(10000,10000));
    Editable = Editable.ComponentMax(FIntPoint(1,1)).ComponentMin(Dimensions);
    Beach = FMath::Clamp(Beach,0,EditableStart().GetMin());
    const FIntPoint Land = WalkableSize();
    const double X = Land.Y * .5 * TileCm;
    const double Y = Land.X * .5 * TileCm;
    // Keep the inner faces exactly on cell edges, independent of wall thickness.
    Floor->SetRelativeLocation(FVector(0,0,-20));
    Floor->SetBoxExtent(FVector(X,Y,20));
    for (int32 i=0; i<4; ++i)
    {
        const int32 Sign = i%2 ? -1 : 1;
        Borders[i]->SetRelativeLocation(i<2 ? FVector(Sign*(X+10),0,180) : FVector(0,Sign*(Y+10),180));
        Borders[i]->SetBoxExtent(i<2 ? FVector(10,Y+20,200) : FVector(X+20,10,200));
    }
}

bool ATownGrid::WorldToCell(FVector World, FIntPoint& Cell) const
{
    Cell = FIntPoint(-1,-1);
    const FVector Local = GetActorTransform().InverseTransformPosition(World);
    const double Column = Local.Y / TileCm + Dimensions.X*.5;
    const double Row = -Local.X / TileCm + Dimensions.Y*.5;
    if (!(Column>=0 && Column<Dimensions.X && Row>=0 && Row<Dimensions.Y)) return false;
    Cell = FIntPoint(FMath::FloorToInt(Column),FMath::FloorToInt(Row));
    return true;
}

FVector ATownGrid::CellCenter(FIntPoint Cell) const
{
    return GetActorTransform().TransformPosition(FVector(
        (Dimensions.Y*.5-Cell.Y-.5)*TileCm, (Cell.X+.5-Dimensions.X*.5)*TileCm, 0));
}

bool ATownGrid::IsInEditableBounds(FIntPoint TopLeft, FIntPoint Size) const
{
    const auto Min = EditableStart();
    const auto End = Min + Editable;
    return Size.X>0 && Size.Y>0 && TopLeft.X>=Min.X && TopLeft.Y>=Min.Y &&
        TopLeft.X<=End.X-Size.X && TopLeft.Y<=End.Y-Size.Y;
}
