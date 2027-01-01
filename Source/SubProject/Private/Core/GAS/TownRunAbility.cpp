#include "Core/GAS/TownRunAbility.h"
#include "Core/GAS/TownInteractAbility.h"
#include "Core/GAS/TownRestAbility.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"

namespace TownTags
{
    UE_DEFINE_GAMEPLAY_TAG(Running, "State.Movement.Running");
}

UTownRunAbility::UTownRunAbility()
{
    InstancingPolicy=EGameplayAbilityInstancingPolicy::InstancedPerActor;
    ActivationOwnedTags.AddTag(TownTags::Running);
    for (const FGameplayTag Tag : TArray<FGameplayTag>{TownTags::Resting, TownTags::Asleep, TownTags::Decorating,
                          TownTags::Talking, TownTags::Preparing, TownTags::Fishing})
        ActivationBlockedTags.AddTag(Tag);
}

void UTownRunAbility::ActivateAbility(const FGameplayAbilitySpecHandle Handle,
    const FGameplayAbilityActorInfo* Info, const FGameplayAbilityActivationInfo Activation,
    const FGameplayEventData* Data)
{
    ACharacter* Avatar=Cast<ACharacter>(Info->AvatarActor.Get());
    if (!Avatar || !Avatar->GetCharacterMovement() || !CommitAbility(Handle,Info,Activation))
    {
        EndAbility(Handle,Info,Activation,true,true);
        return;
    }
    Movement=Avatar->GetCharacterMovement();
    WalkSpeed=Movement->MaxWalkSpeed;
    Movement->MaxWalkSpeed=WalkSpeed*1.56f;
}

void UTownRunAbility::EndAbility(const FGameplayAbilitySpecHandle Handle,
    const FGameplayAbilityActorInfo* Info, const FGameplayAbilityActivationInfo Activation,
    bool bReplicate, bool bCancelled)
{
    if (Movement.IsValid()) Movement->MaxWalkSpeed=WalkSpeed;
    Movement.Reset();
    Super::EndAbility(Handle,Info,Activation,bReplicate,bCancelled);
}
