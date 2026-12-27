#pragma once

#include "Abilities/GameplayAbility.h"
#include "NativeGameplayTags.h"
#include "TownRestAbility.generated.h"

namespace TownTags
{
    SUBPROJECT_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Resting);
    SUBPROJECT_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Sitting);
    SUBPROJECT_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Lying);
    SUBPROJECT_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Asleep);
}

// Holds a resting posture until cancelled. Choosing and reserving the seat belongs to the coordinator.
UCLASS(Abstract)
class SUBPROJECT_API UTownRestAbility : public UGameplayAbility
{
    GENERATED_BODY()
public:
    UTownRestAbility();
    virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle,
        const FGameplayAbilityActorInfo* Info, const FGameplayAbilityActivationInfo Activation,
        const FGameplayEventData* Data) override;
};

UCLASS()
class SUBPROJECT_API UTownSitAbility : public UTownRestAbility
{
    GENERATED_BODY()
public:
    UTownSitAbility();
};

UCLASS()
class SUBPROJECT_API UTownLieAbility : public UTownRestAbility
{
    GENERATED_BODY()
public:
    UTownLieAbility();
};
