#include "Object/Building/TownCounter.h"
#include "Components/StaticMeshComponent.h"
#include "Core/Art/TownIndoorFinish.h"
#include "Core/Interaction/TownInteractionPoint.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

ATownCounter::ATownCounter()
{
    static ConstructorHelpers::FObjectFinderOptional<UStaticMesh> Mesh(TEXT("/Game/SubProject/Object/Building/SM_ShopCounter.SM_ShopCounter"));
    Model->SetStaticMesh(Mesh.Get());
    HalfSize=FVector(36,146,75);
    Point=CreateDefaultSubobject<UTownInteractionPoint>(TEXT("Counter"));
    Point->SetupAttachment(GetRootComponent());
    Point->SetRelativeLocation(FVector(30,0,80));
    Point->Radius=70.f;
    Point->ReachLimit=130.f;
    Point->Action=ETownAction::Counter;
    Point->DisplayName=NSLOCTEXT("Town","Counter","계산대");
    Point->Prompt=NSLOCTEXT("Town","BrowseCounter","가게 둘러보기");
    for (int32 I=0;I<Seats;++I)
    {
        auto* Item=CreateDefaultSubobject<UStaticMeshComponent>(FName(TEXT("Good"),I+1));
        Item->SetupAttachment(GetRootComponent());
        Item->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Item->SetRelativeLocation(FVector(10,(I-1)*46.f,85.5f));
        Goods.Add(Item);
    }
}

FVector ATownCounter::StaffSpot(int32 Index) const
{
    const float Side[]={0.f,-95.f,95.f};
    return GetActorTransform().TransformPosition(FVector(-92,Side[FMath::Clamp(Index,0,2)],0));
}

FVector ATownCounter::CustomerSpot(int32 Index) const
{
    return GetActorTransform().TransformPosition(FVector(98,(Index-1)*95.f,0));
}

void ATownCounter::SetGoods(int32 Index,UStaticMesh* Mesh,UMaterialInterface* Finish)
{
    if (!Goods.IsValidIndex(Index)) return;
    Goods[Index]->EmptyOverrideMaterials();
    Goods[Index]->SetStaticMesh(Mesh);
    if (!Mesh) return;
    // Furniture and pickups are shown as small models. Every piece ends up about the size of a loaf.
    const auto Bounds=Mesh->GetBounds();
    const float Scale=17.f/FMath::Max(1.f,float(Bounds.BoxExtent.GetMax()));
    Goods[Index]->SetRelativeScale3D(FVector(Scale));
    Goods[Index]->SetRelativeLocation(FVector(10,(Index-1)*46.f,85.5-(Bounds.Origin.Z-Bounds.BoxExtent.Z)*Scale));
    if (!Finish) return;
    TownIndoorFinish::Apply(*Goods[Index],Mesh,Finish);
}
