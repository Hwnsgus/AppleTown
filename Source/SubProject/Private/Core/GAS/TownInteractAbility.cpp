#include "Core/GAS/TownInteractAbility.h"
#include "Core/Character/TownCharacterBase.h"
#include "Core/Interaction/TownInteractionSubsystem.h"
#include "Engine/World.h"

namespace TownTags
{
    UE_DEFINE_GAMEPLAY_TAG(Rod, "Equipment.Tool.FishingRod");
    UE_DEFINE_GAMEPLAY_TAG(Talking, "State.Interaction.Talking");
    UE_DEFINE_GAMEPLAY_TAG(Preparing, "State.Interaction.Fishing.Preparing");
    UE_DEFINE_GAMEPLAY_TAG(Fishing, "State.Interaction.Fishing.InProgress");
    UE_DEFINE_GAMEPLAY_TAG(Finished, "State.Interaction.Fishing.Finished");
    UE_DEFINE_GAMEPLAY_TAG(Decorating, "State.Island.Decorating");
}

UTownInteractAbility::UTownInteractAbility()
{
    InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
    // On a guest's computer UTownInteractionSubsystem asks the host, and names what the guest had in front of them.
    NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalOnly;
    ActivationBlockedTags.AddTag(TownTags::Decorating);
}

void UTownInteractAbility::ActivateAbility(const FGameplayAbilitySpecHandle Handle,
    const FGameplayAbilityActorInfo* Info, const FGameplayAbilityActivationInfo Activation,
    const FGameplayEventData* Data)
{
    auto* User = Cast<ATownCharacterBase>(Info->AvatarActor.Get());
    const bool bAccepted = User && CommitAbility(Handle, Info, Activation); 
    if (bAccepted)
    {
        User->GetWorld()->GetSubsystem<UTownInteractionSubsystem>()->Advance(User);
    }
    EndAbility(Handle, Info, Activation, true, !bAccepted);
}
