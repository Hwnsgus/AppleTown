#include "Business/Cafe/TownBrewAbility.h"
#include "Core/GAS/TownInteractAbility.h"
#include "Core/GAS/TownRestAbility.h"
#include "Engine/World.h"
#include "TimerManager.h"

namespace TownTags
{
    UE_DEFINE_GAMEPLAY_TAG(Brewing, "State.Work.Brewing");
}

UTownBrewAbility::UTownBrewAbility()
{
    InstancingPolicy=EGameplayAbilityInstancingPolicy::InstancedPerActor;
    ActivationOwnedTags.AddTag(TownTags::Brewing);
    ActivationBlockedTags.AddTag(TownTags::Brewing);
    ActivationBlockedTags.AddTag(TownTags::Resting);
    ActivationBlockedTags.AddTag(TownTags::Decorating);
}

void UTownBrewAbility::ActivateAbility(const FGameplayAbilitySpecHandle Handle,
    const FGameplayAbilityActorInfo* Info, const FGameplayAbilityActivationInfo Activation,
    const FGameplayEventData* Data)
{
    if (!CommitAbility(Handle,Info,Activation))
    {
        EndAbility(Handle,Info,Activation,true,true);
        return;
    }
    Started=GetWorld()->GetTimeSeconds();
    Poured=0;
    GetWorld()->GetTimerManager().SetTimer(Pour,this,&ThisClass::Stop,PourSeconds,false);
}

float UTownBrewAbility::Fill() const
{
    return IsActive() ? FMath::Clamp(float((GetWorld()->GetTimeSeconds()-Started)/PourSeconds),0.f,1.f) : Poured;
}

void UTownBrewAbility::Stop()
{
    if (IsActive()) EndAbility(CurrentSpecHandle,CurrentActorInfo,CurrentActivationInfo,true,false);
}

void UTownBrewAbility::EndAbility(const FGameplayAbilitySpecHandle Handle,
    const FGameplayAbilityActorInfo* Info, const FGameplayAbilityActivationInfo Activation,
    bool bReplicateEndAbility, bool bWasCancelled)
{
    if (auto* World=GetWorld())
    {
        if (IsActive()) Poured=Fill();
        World->GetTimerManager().ClearTimer(Pour);
    }
    Super::EndAbility(Handle,Info,Activation,bReplicateEndAbility,bWasCancelled);
}
