#pragma once

#include "Abilities/GameplayAbility.h"
#include "NativeGameplayTags.h"
#include "TownServeAbility.generated.h"

namespace TownTags
{
    SUBPROJECT_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Serving);
}

// Wrapping up one order at a shop counter. Owners and residents use the same ability.
// Which order it is, and what it earns, belongs to the business subsystem.
UCLASS()
class SUBPROJECT_API UTownServeAbility : public UGameplayAbility
{
    GENERATED_BODY()
public:
    UTownServeAbility();
    static constexpr float ServeSeconds = 1.4f;
    float Progress() const;

    virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle,
        const FGameplayAbilityActorInfo* Info, const FGameplayAbilityActivationInfo Activation,
        const FGameplayEventData* Data) override;
    virtual void EndAbility(const FGameplayAbilitySpecHandle Handle,
        const FGameplayAbilityActorInfo* Info, const FGameplayAbilityActivationInfo Activation,
        bool bReplicateEndAbility, bool bWasCancelled) override;
private:
    FTimerHandle Work;
    double Started = 0;
    void Finish();
};
