#include "Town/Session/TownCardComponent.h"
#include "Core/Character/TownCharacterBase.h"
#include "Engine/World.h"
#include "Town/Session/TownNameSubsystem.h"

UTownCardComponent::UTownCardComponent()
{
    PrimaryComponentTick.bCanEverTick=false;
    SetIsReplicatedByDefault(true);
}

void UTownCardComponent::ServerShow_Implementation(const FTownCard& Shown)
{
    auto* Names=UWorld::GetSubsystem<UTownNameSubsystem>(GetWorld());
    if (auto* User=Cast<ATownCharacterBase>(GetOwner()); User && Names) Names->OnShown(*User,Shown);
}
