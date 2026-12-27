#pragma once

#include "Abilities/GameplayAbility.h"
#include "NativeGameplayTags.h"
#include "TownInteractAbility.generated.h"

namespace TownTags
{
    SUBPROJECT_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Rod);
    SUBPROJECT_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Talking);
    SUBPROJECT_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Preparing);
    SUBPROJECT_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Fishing);
    SUBPROJECT_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Finished);
    SUBPROJECT_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Decorating);
}

// One activation per contextual input. The session outlives the input.
UCLASS()
class SUBPROJECT_API UTownInteractAbility : public UGameplayAbility
{
    GENERATED_BODY()
public:
    UTownInteractAbility();
    virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle,
        const FGameplayAbilityActorInfo* Info, const FGameplayAbilityActivationInfo Activation,
        const FGameplayEventData* Data) override;
};
