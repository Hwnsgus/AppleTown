#include "Object/Building/TownStall.h"
#include "Components/StaticMeshComponent.h"
#include "Core/Interaction/TownInteractionPoint.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"

ATownStall::ATownStall()
{
    static ConstructorHelpers::FObjectFinderOptional<UStaticMesh> Mesh(TEXT("/Game/SubProject/Object/Building/SM_Stall.SM_Stall"));
    Model->SetStaticMesh(Mesh.Get());
    HalfSize = FVector(92,146,110);
    Point = CreateDefaultSubobject<UTownInteractionPoint>(TEXT("Counter"));
    Point->SetupAttachment(GetRootComponent());
    Point->SetMobility(EComponentMobility::Static);
    Point->SetRelativeLocation(FVector(100,0,90));
    Point->Radius = 70.f;
    Point->ReachLimit = 130.f;
    Point->Action = ETownAction::Shop;
    Point->DisplayName = NSLOCTEXT("Town","Stall","사과 가판대");
    Point->Prompt = NSLOCTEXT("Town","Browse","둘러보기");
}

FVector ATownStall::Landing() const
{
    return Point->GetComponentLocation() + GetActorForwardVector()*60.;
}
