#pragma once

#include "GameplayTagContainer.h"

class UAbilitySystemComponent;

// The trial tools are equipment only. The original rod still requires a bag item.
struct FTownFieldTool
{
    FGameplayTag Tag;
    const TCHAR* Label;
    const TCHAR* Mesh;
};

namespace TownFieldTools
{
    SUBPROJECT_API TConstArrayView<FTownFieldTool> List();
    SUBPROJECT_API int32 Equipped(const UAbilitySystemComponent& ASC);
}
