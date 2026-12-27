#include "Player/Decoration/TownDecorationCursor.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Town/Environment/TownGrid.h"
#include "UObject/ConstructorHelpers.h"

ATownDecorationCursor::ATownDecorationCursor()
{
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Cursor")));
    Sample=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Sample"));
    Marks=CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("GridMarks"));
    auto Setup=[this](UStaticMeshComponent* Part)
    {
        Part->SetupAttachment(GetRootComponent());
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetGenerateOverlapEvents(false);
        Part->SetCanEverAffectNavigation(false);
        Part->SetCastShadow(false);
    };
    Setup(Sample);
    Setup(Marks);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Guide(TEXT("/Game/SubProject/Town/Decoration/SM_CellGuide.SM_CellGuide"));
    Marks->SetStaticMesh(Guide.Object);
    SetActorHiddenInGame(true);
}

void ATownDecorationCursor::Show(const ATownGrid& Grid,FIntPoint Cell,FIntPoint Size,UStaticMesh* Mesh,
    const FTransform& Pose,UMaterialInterface* Finish)
{
    SetActorHiddenInGame(false);
    if (Sample->GetStaticMesh()!=Mesh)
    {
        Sample->SetStaticMesh(Mesh);
        if (Mesh && Finish) Sample->SetMaterial(0,Finish);
    }
    if (Mesh) Sample->SetWorldTransform(Pose);
    if (LastCell==Cell && LastSize==Size) return;
    LastCell=Cell;
    LastSize=Size;
    TArray<FTransform> Instances;
    for (int32 Y=-2;Y<Size.Y+2;++Y)
        for (int32 X=-2;X<Size.X+2;++X)
        {
            const auto Tile=Cell+FIntPoint(X,Y);
            if (!Grid.IsInEditableBounds(Tile,{1,1})) continue;
            Instances.Emplace(Grid.GetActorQuat(),Grid.CellCenter(Tile),FVector(Grid.TileCm/100.f));
        }
    Marks->ClearInstances();
    if (!Instances.IsEmpty()) Marks->AddInstances(Instances,false,true,false);
}
