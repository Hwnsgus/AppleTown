#include "Object/TownScenery.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"

ATownScenery::ATownScenery()
{
    Model=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Model"));
    SetRootComponent(Model);
    Model->SetMobility(EComponentMobility::Static);
    Model->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Solid=CreateDefaultSubobject<UBoxComponent>(TEXT("Footprint"));
    Solid->SetupAttachment(Model);
    Solid->SetMobility(EComponentMobility::Static);
    Solid->SetCollisionProfileName(TEXT("BlockAll"));
    Solid->SetVisibility(false);
}

void ATownScenery::OnConstruction(const FTransform& Transform)
{
    Super::OnConstruction(Transform);
    Solid->SetCollisionEnabled(HalfSize.GetMin()>0.f ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
    Solid->SetRelativeLocation(FVector(0,0,HalfSize.Z));
    Solid->SetBoxExtent(HalfSize.ComponentMax(FVector(1.f)));
}
