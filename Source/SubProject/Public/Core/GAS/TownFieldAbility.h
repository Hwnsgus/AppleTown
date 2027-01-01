#pragma once

#include "Abilities/GameplayAbility.h"
#include "NativeGameplayTags.h"
#include "TownFieldAbility.generated.h"

namespace TownTags
{
    SUBPROJECT_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(UsingTool);
}

UCLASS()
class SUBPROJECT_API UTownFieldAbility : public UGameplayAbility
{
    GENERATED_BODY()
public:
    UTownFieldAbility();
    virtual void ActivateAbility(FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* Info,
        FGameplayAbilityActivationInfo Activation, const FGameplayEventData* Data) override;
    virtual void EndAbility(FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* Info,
        FGameplayAbilityActivationInfo Activation, bool bReplicate, bool bCancelled) override;
private:
    FVector Origin;
    FGameplayTag Equipment;
    FTimerHandle Timer;
    double Deadline = 0;
    TFunction<bool(bool)> Resolve;
    void Check();
};
