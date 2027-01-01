#include "Core/GAS/TownRestAbility.h"
#include "Core/GAS/TownInteractAbility.h"

namespace TownTags
{
    UE_DEFINE_GAMEPLAY_TAG(Resting, "State.Rest");
    UE_DEFINE_GAMEPLAY_TAG(Sitting, "State.Rest.Sitting");
    UE_DEFINE_GAMEPLAY_TAG(Lying, "State.Rest.Lying");
    UE_DEFINE_GAMEPLAY_TAG(Asleep, "State.Asleep");
}

UTownRestAbility::UTownRestAbility()
{
    InstancingPolicy=EGameplayAbilityInstancingPolicy::InstancedPerActor;
    // The host decides who rests where, for guests too.
    NetExecutionPolicy=EGameplayAbilityNetExecutionPolicy::ServerOnly;
    ActivationBlockedTags.AddTag(TownTags::Resting);
    ActivationBlockedTags.AddTag(TownTags::Decorating);
}

void UTownRestAbility::ActivateAbility(const FGameplayAbilitySpecHandle Handle,
    const FGameplayAbilityActorInfo* Info, const FGameplayAbilityActivationInfo Activation,
    const FGameplayEventData* Data)
{
    if (!CommitAbility(Handle,Info,Activation)) EndAbility(Handle,Info,Activation,true,true);
}

UTownSitAbility::UTownSitAbility() { ActivationOwnedTags.AddTag(TownTags::Sitting); }
UTownLieAbility::UTownLieAbility() { ActivationOwnedTags.AddTag(TownTags::Lying); }
