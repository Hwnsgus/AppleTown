#include "Town/Decoration/TownEditPassComponent.h"
#include "Core/Character/TownCharacterBase.h"
#include "Engine/World.h"
#include "Net/UnrealNetwork.h"
#include "Town/Decoration/TownGuestEditSubsystem.h"

UTownEditPassComponent::UTownEditPassComponent()
{
    PrimaryComponentTick.bCanEverTick=false;
    SetIsReplicatedByDefault(true);
}

void UTownEditPassComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME_CONDITION(UTownEditPassComponent,bAllowed,COND_OwnerOnly);
}

ATownCharacterBase* UTownEditPassComponent::User() const { return Cast<ATownCharacterBase>(GetOwner()); }

bool UTownEditPassComponent::Allows(const ATownCharacterBase* User)
{
    if (!User) return false;
    const auto* Pass=User->FindComponentByClass<UTownEditPassComponent>();
    return !User->IsVisitor() || (Pass && Pass->bAllowed);
}

void UTownEditPassComponent::Allow(bool bNow)
{
    bAllowed=bNow;
    GetOwner()->ForceNetUpdate();
}

void UTownEditPassComponent::OnRep_Allowed()
{
    if (auto* Edits=UWorld::GetSubsystem<UTownGuestEditSubsystem>(GetWorld()); Edits && User()) Edits->OnAllowed(*User(),bAllowed);
}

void UTownEditPassComponent::ServerChoose_Implementation(uint8 Number) { Chosen=Number; }

void UTownEditPassComponent::ServerEdit_Implementation(uint8 What,FIntPoint Cell,uint8 Path)
{
    if (auto* Edits=UWorld::GetSubsystem<UTownGuestEditSubsystem>(GetWorld())) Edits->OnAsked(*this,ETownEdit(What),Cell,ETownPath(Path));
}

void UTownEditPassComponent::ClientEdited_Implementation(uint8 What,uint8 Result,FName Item,bool bOwn)
{
    if (auto* Edits=UWorld::GetSubsystem<UTownGuestEditSubsystem>(GetWorld())) Edits->OnEdited.Broadcast(ETownEdit(What),ETownEditResult(Result),Item,bOwn);
}
