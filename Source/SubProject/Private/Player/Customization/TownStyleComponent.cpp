#include "Player/Customization/TownStyleComponent.h"
#include "Core/Character/TownCharacterBase.h"
#include "Net/UnrealNetwork.h"
#include "Player/Customization/TownStyleCatalog.h"

UTownStyleComponent::UTownStyleComponent()
{
    PrimaryComponentTick.bCanEverTick=false;
    SetIsReplicatedByDefault(true);
}

void UTownStyleComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME_CONDITION(UTownStyleComponent,Shown,COND_SkipOwner);
}

void UTownStyleComponent::BeginPlay()
{
    Super::BeginPlay();
    // Somebody who has chosen nothing wears the first line of everything.
    OnRep_Shown();
}

void UTownStyleComponent::Show(const FTownStyle& Style)
{
    if (Shown==Style) return;
    Shown=Style;
    OnRep_Shown();
    if (GetOwner()->HasAuthority()) GetOwner()->ForceNetUpdate();
}

void UTownStyleComponent::OnRep_Shown()
{
    if (auto* User=Cast<ATownCharacterBase>(GetOwner())) User->Wear(TownStyles::Dress(Shown));
}
