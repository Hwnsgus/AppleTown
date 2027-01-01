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
    const auto Desk=[&](const TCHAR* Name,const FText& Prompt)
    {
        auto* Spot=CreateDefaultSubobject<UTownInteractionPoint>(Name);
        Spot->SetupAttachment(GetRootComponent());
        Spot->SetMobility(EComponentMobility::Static);
        Spot->SetRelativeLocation(FVector(96,0,90));
        Spot->Radius=90.f;
        Spot->ReachLimit=100.f;
        Spot->Action=ETownAction::Work;
        Spot->DisplayName=NSLOCTEXT("Town","Cafe","몽글 카페");
        Spot->Prompt=Prompt;
        return Spot;
    };
    Point=Desk(TEXT("Work"),NSLOCTEXT("Town","CafeWork","카페 들르기"));
    OrderPoint=Desk(TEXT("Order"),NSLOCTEXT("Town","CafeOrder","음료 주문하기"));
    OrderPoint->bEnabled=false;
    Point->bHostOnly=true;
    Point->HostOnlyReason=NSLOCTEXT("Town","CafeHost","카페 알바는 섬 주인만 할 수 있어요. 직원이 있을 때 음료를 주문해 보세요.");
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
    Shown.SetNum(Seats);
    Shown[Index]=Art;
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
