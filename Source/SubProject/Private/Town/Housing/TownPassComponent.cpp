#include "Town/Housing/TownPassComponent.h"
#include "Core/Character/TownCharacterBase.h"
#include "Engine/World.h"
#include "Net/UnrealNetwork.h"
#include "Town/Housing/TownRoomSubsystem.h"

UTownPassComponent::UTownPassComponent()
{
    PrimaryComponentTick.bCanEverTick=false;
    SetIsReplicatedByDefault(true);
}

ATownCharacterBase* UTownPassComponent::User() const { return Cast<ATownCharacterBase>(GetOwner()); }

void UTownPassComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(UTownPassComponent,Pass);
}

void UTownPassComponent::Set(const FTownPass& Next)
{
    Pass=Next;
    GetOwner()->ForceNetUpdate();
}

void UTownPassComponent::OnRep_Pass()
{
    if (auto* Rooms=UWorld::GetSubsystem<UTownRoomSubsystem>(GetWorld())) Rooms->OnPass(*this);
}

void UTownPassComponent::ServerReady_Implementation(int32 Trip,bool bBuilt)
{
    if (auto* Rooms=UWorld::GetSubsystem<UTownRoomSubsystem>(GetWorld())) Rooms->OnReady(*this,Trip,bBuilt);
}
