#pragma once

#include "Abilities/GameplayAbility.h"
#include "NativeGameplayTags.h"
#include "TownBrewAbility.generated.h"

namespace TownTags
{
    SUBPROJECT_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Brewing);
}

// Pouring one cup. It ends normally when the worker stops or the cup is full, and is cancelled otherwise.
// The order, the ingredients and the pay belong to the cafe subsystem.
UCLASS()
class SUBPROJECT_API UTownBrewAbility : public UGameplayAbility
{
    GENERATED_BODY()
public:
    UTownBrewAbility();
    static constexpr float PourSeconds = 2.4f;
    // 0 to 1. Keeps its last value after the pour has ended.
    float Fill() const;
    void Stop();

    virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle,
        const FGameplayAbilityActorInfo* Info, const FGameplayAbilityActivationInfo Activation,
        const FGameplayEventData* Data) override;
    virtual void EndAbility(const FGameplayAbilitySpecHandle Handle,
        const FGameplayAbilityActorInfo* Info, const FGameplayAbilityActivationInfo Activation,
        bool bReplicateEndAbility, bool bWasCancelled) override;
private:
    FTimerHandle Pour;
    double Started = 0;
    float Poured = 0;
};
