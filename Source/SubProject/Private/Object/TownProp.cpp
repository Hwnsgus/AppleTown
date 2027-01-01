#include "Object/TownProp.h"
#include "Components/StaticMeshComponent.h"
#include "Core/Interaction/TownInteractionPoint.h"

ATownProp::ATownProp()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.bStartWithTickEnabled = false;
    Model = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Model"));
    SetRootComponent(Model);
    Point = CreateDefaultSubobject<UTownInteractionPoint>(TEXT("Point"));
    Point->SetupAttachment(Model);
}

void ATownProp::BeginPlay()
{
    Super::BeginPlay();
    if (Point->Action == ETownAction::Tree)
    {
        TArray<AActor*> Crown;
        GetAttachedActors(Crown);
        for (auto* Part : Crown)
        {
            if (auto* Mesh = Cast<UStaticMeshComponent>(Part->GetRootComponent()))
            {
                Mesh->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
                Mesh->SetCollisionResponseToAllChannels(ECR_Ignore);
                Mesh->SetCollisionResponseToChannel(ECC_Camera, ECR_Block);
            }
        }
        RestRotation = GetActorRotation();
        Point->OnEnded.AddDynamic(this, &ATownProp::React);
    }
}

void ATownProp::React(AActor* User, UTownInteractionPoint* Target, FGuid Id, bool bCompleted)
{
    if (bCompleted) Sway();
}

void ATownProp::Sway()
{
    ++Moved;
    Elapsed = 0;
    SetActorTickEnabled(true);
}

void ATownProp::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    Elapsed += DeltaSeconds;
    const float Remaining = FMath::Max(0.f, 1.f - Elapsed / .6f);
    SetActorRotation(RestRotation + FRotator(0,0,8.f * Remaining * FMath::Sin(Elapsed * 34.f)));
    if (Remaining == 0) SetActorTickEnabled(false);
}
