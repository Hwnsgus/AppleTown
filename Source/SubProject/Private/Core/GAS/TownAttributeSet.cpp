#include "Core/GAS/TownAttributeSet.h"

void UTownAttributeSet::PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue)
{
    Super::PreAttributeChange(Attribute, NewValue);
    if (Attribute == GetWorkSpeedMultiplierAttribute())
    {
        NewValue = FMath::Max(0.f, NewValue);
    }
}

void UTownAttributeSet::PreAttributeBaseChange(const FGameplayAttribute& Attribute, float& NewValue) const
{
    Super::PreAttributeBaseChange(Attribute, NewValue);
    if (Attribute == GetWorkSpeedMultiplierAttribute())
    {
        NewValue = FMath::Max(0.f, NewValue);
    }
}
