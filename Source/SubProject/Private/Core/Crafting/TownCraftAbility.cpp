#include "Core/Crafting/TownCraftAbility.h"
#include "Core/GAS/TownInteractAbility.h"
#include "Core/GAS/TownRestAbility.h"
#include "Engine/World.h"
#include "TimerManager.h"

namespace TownTags
{
    UE_DEFINE_GAMEPLAY_TAG(Crafting, "State.Work.Crafting");
}

UTownCraftAbility::UTownCraftAbility()
{
    InstancingPolicy=EGameplayAbilityInstancingPolicy::InstancedPerActor;
    // The bag and the board are on the computer of whoever works.
    NetExecutionPolicy=EGameplayAbilityNetExecutionPolicy::LocalOnly;
    ActivationOwnedTags.AddTag(TownTags::Crafting);
    ActivationBlockedTags.AddTag(TownTags::Crafting);
    ActivationBlockedTags.AddTag(TownTags::Resting);
    ActivationBlockedTags.AddTag(TownTags::Decorating);
}

void UTownCraftAbility::ActivateAbility(const FGameplayAbilitySpecHandle Handle,
    const FGameplayAbilityActorInfo* Info, const FGameplayAbilityActivationInfo Activation,
    const FGameplayEventData* Data)
{
    if (!CommitAbility(Handle,Info,Activation))
    {
        EndAbility(Handle,Info,Activation,true,true);
        return;
    }
    GetWorld()->GetTimerManager().SetTimer(Work,this,&ThisClass::Finish,WorkSeconds,false);
}

void UTownCraftAbility::Finish()
{
    EndAbility(CurrentSpecHandle,CurrentActorInfo,CurrentActivationInfo,true,false);
}

void UTownCraftAbility::EndAbility(const FGameplayAbilitySpecHandle Handle,
    const FGameplayAbilityActorInfo* Info, const FGameplayAbilityActivationInfo Activation,
    bool bReplicateEndAbility, bool bWasCancelled)
{
    if (auto* World=GetWorld()) World->GetTimerManager().ClearTimer(Work);
    Super::EndAbility(Handle,Info,Activation,bReplicateEndAbility,bWasCancelled);
}
