#include "Object/Collectible/TownAppleTree.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/Interaction/TownInteractionPoint.h"
#include "Core/Inventory/TownItems.h"
#include "Engine/StaticMesh.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

ATownAppleTree::ATownAppleTree()
{
    // Pivot is at ground level. The crown is queryable without blocking the footpath.
    Model->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    Model->SetCollisionResponseToAllChannels(ECR_Ignore);
    Model->SetCollisionResponseToChannel(ECC_Camera, ECR_Block);
    Trunk = CreateDefaultSubobject<UCapsuleComponent>(TEXT("Trunk"));
    Trunk->SetupAttachment(Model);
    Trunk->SetRelativeLocation(FVector(0,0,91));
    Trunk->InitCapsuleSize(33,94);
    Trunk->SetCollisionProfileName(TEXT("BlockAllDynamic"));
    Point->SetRelativeLocation(FVector(0,0,85));
    Point->Action = ETownAction::Tree;
    Point->DisplayName = NSLOCTEXT("Town","AppleTree","사과나무");
    Point->Prompt = NSLOCTEXT("Town","Shake","나무 흔들기");

    static ConstructorHelpers::FObjectFinder<UStaticMesh> Apple(TEXT("/Game/SubProject/Object/Collectible/SM_Apple.SM_Apple"));
    const FVector Anchors[] = {{-118,-73,190},{-138,14,218},{-103,92,179}};
    for (int32 i=0; i<3; ++i)
    {
        auto* Part = CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("Fruit%d"),i));
        Part->SetupAttachment(Model);
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetStaticMesh(Apple.Object);
        Part->SetRelativeLocation(Anchors[i]);
        Fruit.Add(Part);
    }
}

void ATownAppleTree::OnConstruction(const FTransform& Transform)
{
    Super::OnConstruction(Transform);
    Dress();
}

void ATownAppleTree::BeginPlay()
{
    Super::BeginPlay();
    Dress();
}

void ATownAppleTree::Dress()
{
    if (!TownItems::IsFruit(Kind)) return;
    const auto* Spec=TownItems::Find(Kind);
    Point->DisplayName=FText::Format(NSLOCTEXT("Town","FruitTree","{0}나무"),Spec->Name);
    const FString Name=TEXT("SM_")+Spec->Art.ToString();
    if (auto* Mesh=LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/SubProject/Object/Collectible/%s.%s"),*Name,*Name)))
        for (UStaticMeshComponent* Part : Fruit) Part->SetStaticMesh(Mesh);
}

bool ATownAppleTree::IsRipe() const
{
    return !GetWorldTimerManager().IsTimerActive(Regrow);
}

float ATownAppleTree::Remaining() const
{
    return FMath::Max(0.f,GetWorldTimerManager().GetTimerRemaining(Regrow));
}

void ATownAppleTree::SetRemaining(float Seconds)
{
    if (Seconds <= 0)
    {
        GetWorldTimerManager().ClearTimer(Regrow);
        Ripen();
        return;
    }
    for (UStaticMeshComponent* Part : Fruit) Part->SetVisibility(false);
    GetWorldTimerManager().SetTimer(Regrow,this,&ATownAppleTree::Ripen,Seconds,false);
}

void ATownAppleTree::Ripen()
{
    for (UStaticMeshComponent* Part : Fruit) Part->SetVisibility(true);
}
