#include "Object/Building/TownCafe.h"
#include "Business/Cafe/TownCafeStockComponent.h"
#include "Business/Cafe/TownCafeSubsystem.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/Interaction/TownInteractionPoint.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "UObject/ConstructorHelpers.h"

ATownCafe::ATownCafe()
{
    static ConstructorHelpers::FObjectFinderOptional<UStaticMesh> Mesh(TEXT("/Game/SubProject/Object/Building/SM_CafeStand.SM_CafeStand"));
    Model->SetStaticMesh(Mesh.Get());
    const auto Block=[&](const TCHAR* Name,FVector Place,FVector Half)
    {
        auto* Box=CreateDefaultSubobject<UBoxComponent>(Name);
        Box->SetupAttachment(GetRootComponent());
        Box->SetMobility(EComponentMobility::Static);
        Box->SetCollisionProfileName(TEXT("BlockAll"));
        Box->SetVisibility(false);
        Box->SetRelativeLocation(Place);
        Box->SetBoxExtent(Half);
        return Box;
    };
    Counter=Block(TEXT("CounterBlock"),FVector(96,0,110),FVector(40,246,110));
    BackShelf=Block(TEXT("ShelfBlock"),FVector(-110,0,130),FVector(38,246,130));
    Point=CreateDefaultSubobject<UTownInteractionPoint>(TEXT("Work"));
    Point->SetupAttachment(GetRootComponent());
    Point->SetMobility(EComponentMobility::Static);
    Point->SetRelativeLocation(FVector(96,0,90));
    Point->Radius=90.f;
    Point->ReachLimit=100.f;
    Point->Action=ETownAction::Work;
    Point->DisplayName=NSLOCTEXT("Town","Cafe","몽글 카페");
    Point->Prompt=NSLOCTEXT("Town","CafeWork","카페 들르기");
    Stock=CreateDefaultSubobject<UTownCafeStockComponent>(TEXT("Stock"));
    for (int32 I=0;I<Seats;++I)
    {
        auto* Cup=CreateDefaultSubobject<UStaticMeshComponent>(FName(TEXT("Cup"),I+1));
        Cup->SetupAttachment(GetRootComponent());
        Cup->SetMobility(EComponentMobility::Movable);
        Cup->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Cup->SetRelativeLocation(FVector(102,(I-1)*100.f,95));
        Cup->SetRelativeScale3D(FVector(1.35f));
        Cups.Add(Cup);
    }
}

FVector ATownCafe::StaffSpot() const { return GetActorTransform().TransformPosition(FVector(-8,0,0)); }

FVector ATownCafe::CustomerSpot(int32 Index) const
{
    return GetActorTransform().TransformPosition(FVector(200,(Index-1)*100.,0));
}

TArray<FVector> ATownCafe::StaffLane() const
{
    TArray<FVector> Lane;
    for (int32 Y=-3;Y<=3;++Y) Lane.Add(GetActorTransform().TransformPosition(FVector(0,Y*100.,0)));
    return Lane;
}

void ATownCafe::SetCup(int32 Index,FName Art)
{
    if (!Cups.IsValidIndex(Index)) return;
    const FString Name=Art.ToString();
    Cups[Index]->SetStaticMesh(Art.IsNone() ? nullptr :
        LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/SubProject/Business/Cafe/SM_%s.SM_%s"),*Name,*Name)));
}

void ATownCafe::BeginPlay()
{
    Super::BeginPlay();
    if (auto* Business=GetWorld()->GetSubsystem<UTownCafeSubsystem>()) Business->Open(this);
}

void ATownCafe::EndPlay(const EEndPlayReason::Type Reason)
{
    if (auto* Business=GetWorld()->GetSubsystem<UTownCafeSubsystem>()) Business->Close(this);
    Super::EndPlay(Reason);
}
