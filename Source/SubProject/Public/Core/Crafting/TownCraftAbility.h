#pragma once

#include "Abilities/GameplayAbility.h"
#include "NativeGameplayTags.h"
#include "TownCraftAbility.generated.h"

namespace TownTags
{
    SUBPROJECT_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Crafting);
}

// A moment of work at a bench. It ends normally when the work is done and is cancelled otherwise.
// Materials and results belong to the crafting subsystem.
UCLASS()
class SUBPROJECT_API UTownCraftAbility : public UGameplayAbility
{
    GENERATED_BODY()
public:
    UTownCraftAbility();
    static constexpr float WorkSeconds = .65f;
    virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle,
        const FGameplayAbilityActorInfo* Info, const FGameplayAbilityActivationInfo Activation,
        const FGameplayEventData* Data) override;
    virtual void EndAbility(const FGameplayAbilitySpecHandle Handle,
        const FGameplayAbilityActorInfo* Info, const FGameplayAbilityActivationInfo Activation,
        bool bReplicateEndAbility, bool bWasCancelled) override;
private:
    FTimerHandle Work;
    void Finish();
};
