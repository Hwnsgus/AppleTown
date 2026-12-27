#pragma once

#include "AbilitySystemComponent.h"
#include "AttributeSet.h"
#include "TownAttributeSet.generated.h"

UCLASS()
class SUBPROJECT_API UTownAttributeSet : public UAttributeSet
{
    GENERATED_BODY()

public:
    // 1.0 is normal speed. Zero pauses progress.
    UPROPERTY(BlueprintReadOnly, Category = "Work")
    FGameplayAttributeData WorkSpeedMultiplier = FGameplayAttributeData(1.f);

    GAMEPLAYATTRIBUTE_PROPERTY_GETTER(UTownAttributeSet, WorkSpeedMultiplier)
    GAMEPLAYATTRIBUTE_VALUE_GETTER(WorkSpeedMultiplier)

    virtual void PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue) override;
    virtual void PreAttributeBaseChange(const FGameplayAttribute& Attribute, float& NewValue) const override;
};
