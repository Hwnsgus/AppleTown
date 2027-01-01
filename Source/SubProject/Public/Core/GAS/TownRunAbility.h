#pragma once

#include "Abilities/GameplayAbility.h"
#include "NativeGameplayTags.h"
#include "TownRunAbility.generated.h"

namespace TownTags
{
    SUBPROJECT_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Running);
}

// Owns the speed change for one uninterrupted run.
UCLASS()
class SUBPROJECT_API UTownRunAbility : public UGameplayAbility
{
    GENERATED_BODY()
public:
    UTownRunAbility();
    virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle,
        const FGameplayAbilityActorInfo* Info, const FGameplayAbilityActivationInfo Activation,
        const FGameplayEventData* Data) override;
    virtual void EndAbility(const FGameplayAbilitySpecHandle Handle,
        const FGameplayAbilityActorInfo* Info, const FGameplayAbilityActivationInfo Activation,
        bool bReplicate, bool bCancelled) override;
private:
    TWeakObjectPtr<class UCharacterMovementComponent> Movement;
    float WalkSpeed = 0;
};
