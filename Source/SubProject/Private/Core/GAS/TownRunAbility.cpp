#include "Core/GAS/TownRunAbility.h"
#include "Core/Character/TownWalkComponent.h"
#include "Core/GAS/TownInteractAbility.h"
#include "Core/GAS/TownRestAbility.h"
#include "GameFramework/Character.h"

namespace TownTags
{
    UE_DEFINE_GAMEPLAY_TAG(Running, "State.Movement.Running");
}

UTownRunAbility::UTownRunAbility()
{
    InstancingPolicy=EGameplayAbilityInstancingPolicy::InstancedPerActor;
    // The moves themselves tell the host about running.
    NetExecutionPolicy=EGameplayAbilityNetExecutionPolicy::LocalOnly;
    ActivationOwnedTags.AddTag(TownTags::Running);
    for (const FGameplayTag Tag : TArray<FGameplayTag>{TownTags::Resting, TownTags::Asleep, TownTags::Decorating,
                          TownTags::Talking, TownTags::Preparing, TownTags::Fishing})
        ActivationBlockedTags.AddTag(Tag);
}

void UTownRunAbility::ActivateAbility(const FGameplayAbilitySpecHandle Handle,
    const FGameplayAbilityActorInfo* Info, const FGameplayAbilityActivationInfo Activation,
    const FGameplayEventData* Data)
{
    const auto* Avatar=Cast<ACharacter>(Info->AvatarActor.Get());
    auto* Walk=Avatar ? Cast<UTownWalkComponent>(Avatar->GetCharacterMovement()) : nullptr;
    if (!Walk || !CommitAbility(Handle,Info,Activation))
    {
        EndAbility(Handle,Info,Activation,true,true);
        return;
    }
    Movement=Walk;
    Walk->SetRunning(true);
}

void UTownRunAbility::EndAbility(const FGameplayAbilitySpecHandle Handle,
    const FGameplayAbilityActorInfo* Info, const FGameplayAbilityActivationInfo Activation,
    bool bReplicate, bool bCancelled)
{
    if (Movement.IsValid()) Movement->SetRunning(false);
    Movement.Reset();
    Super::EndAbility(Handle,Info,Activation,bReplicate,bCancelled);
}
