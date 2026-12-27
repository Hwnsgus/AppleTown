#include "Core/Interaction/TownInteractionPoint.h"
#include "Core/Interaction/TownInteractionSubsystem.h"
#include "Engine/World.h"

void UTownInteractionPoint::BeginPlay()
{
    Super::BeginPlay();
    if (auto* Manager = UWorld::GetSubsystem<UTownInteractionSubsystem>(GetWorld()))
    {
        Manager->RegisterPoint(this);
    }
}

void UTownInteractionPoint::EndPlay(const EEndPlayReason::Type Reason)
{
    if (auto* Manager = UWorld::GetSubsystem<UTownInteractionSubsystem>(GetWorld()))
    {
        Manager->UnregisterPoint(this);
    }
    Super::EndPlay(Reason);
}

FVector UTownInteractionPoint::ClosestPoint(const FVector& From) const
{
    const FVector Delta = From-GetComponentLocation();
    return GetComponentLocation()+Delta.GetSafeNormal2D()*FMath::Min(double(Radius), Delta.Size2D());
}

double UTownInteractionPoint::DistanceSquared(const FVector& From) const
{
    return FVector::DistSquared(From,ClosestPoint(From));
}
