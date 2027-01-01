#include "Core/Character/TownBerthComponent.h"
#include "GameFramework/Actor.h"
#include "Net/UnrealNetwork.h"

UTownBerthComponent::UTownBerthComponent()
{
    PrimaryComponentTick.bCanEverTick=false;
    SetIsReplicatedByDefault(true);
}

void UTownBerthComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(UTownBerthComponent,Berth);
}

void UTownBerthComponent::Take(const FVector& Place,float Yaw)
{
    if (Berth.bTaken && Berth.Place.Equals(Place,.5) && FMath::IsNearlyEqual(Berth.Yaw,Yaw,.5f)) return;
    Berth={true,Place,Yaw};
    GetOwner()->ForceNetUpdate();
}

void UTownBerthComponent::Leave()
{
    if (!Berth.bTaken) return;
    Berth.bTaken=false;
    GetOwner()->ForceNetUpdate();
}
