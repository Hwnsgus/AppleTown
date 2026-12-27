#include "Business/Startup/TownServeAbility.h"
#include "Core/GAS/TownInteractAbility.h"
#include "Core/GAS/TownRestAbility.h"
#include "Engine/World.h"
#include "TimerManager.h"

namespace TownTags
{
    UE_DEFINE_GAMEPLAY_TAG(Serving, "State.Work.Serving");
}

UTownServeAbility::UTownServeAbility()
{
    InstancingPolicy=EGameplayAbilityInstancingPolicy::InstancedPerActor;
    ActivationOwnedTags.AddTag(TownTags::Serving);
    ActivationBlockedTags.AddTag(TownTags::Serving);
    ActivationBlockedTags.AddTag(TownTags::Resting);
    ActivationBlockedTags.AddTag(TownTags::Decorating);
}

void UTownServeAbility::ActivateAbility(const FGameplayAbilitySpecHandle Handle,
    const FGameplayAbilityActorInfo* Info, const FGameplayAbilityActivationInfo Activation,
    const FGameplayEventData* Data)
{
    if (!CommitAbility(Handle,Info,Activation))
    {
        EndAbility(Handle,Info,Activation,true,true);
        return;
    }
    Started=GetWorld()->GetTimeSeconds();
    GetWorld()->GetTimerManager().SetTimer(Work,this,&ThisClass::Finish,ServeSeconds,false);
}

float UTownServeAbility::Progress() const
{
    return IsActive() ? FMath::Clamp(float((GetWorld()->GetTimeSeconds()-Started)/ServeSeconds),0.f,1.f) : 0.f;
}

void UTownServeAbility::Finish()
{
    if (IsActive()) EndAbility(CurrentSpecHandle,CurrentActorInfo,CurrentActivationInfo,true,false);
}

void UTownServeAbility::EndAbility(const FGameplayAbilitySpecHandle Handle,
    const FGameplayAbilityActorInfo* Info, const FGameplayAbilityActivationInfo Activation,
    bool bReplicateEndAbility, bool bWasCancelled)
{
    if (auto* World=GetWorld()) World->GetTimerManager().ClearTimer(Work);
    Super::EndAbility(Handle,Info,Activation,bReplicateEndAbility,bWasCancelled);
}
