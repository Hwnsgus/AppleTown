#pragma once

#include "GameplayTagContainer.h"

class UAbilitySystemComponent;

class ATownCharacterBase;

// Pass false to abort. The handler owns its target and can reject stale requests.
struct FTownFieldAction
{
    float Seconds = .65f;
    TFunction<bool(bool)> Resolve;
};

DECLARE_DELEGATE_RetVal_OneParam(FTownFieldAction, FTownStartTool, ATownCharacterBase*);

// Only the rod requires a bag item.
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
