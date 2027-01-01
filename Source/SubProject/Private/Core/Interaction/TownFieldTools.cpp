#include "Core/Interaction/TownFieldTools.h"
#include "Core/GAS/TownInteractAbility.h"
#include "AbilitySystemComponent.h"

namespace TownFieldTools
{
    UE_DEFINE_GAMEPLAY_TAG_STATIC(Spade,"Equipment.Tool.Spade");
    UE_DEFINE_GAMEPLAY_TAG_STATIC(Loupe,"Equipment.Tool.Loupe");
    UE_DEFINE_GAMEPLAY_TAG_STATIC(Net,"Equipment.Tool.Net");

    TConstArrayView<FTownFieldTool> List()
    {
        static const FTownFieldTool Tools[]={
            {TownTags::Rod,TEXT("낚싯대"),TEXT("SM_Rod")},
            {Spade,TEXT("삽"),TEXT("SM_Spade")},
            {Loupe,TEXT("돋보기"),TEXT("SM_Loupe")},
            {Net,TEXT("잠자리채"),TEXT("SM_Net")}
        };
        return MakeArrayView(Tools);
    }

    int32 Equipped(const UAbilitySystemComponent& ASC)
    {
        return List().IndexOfByPredicate([&](const FTownFieldTool& Tool){ return ASC.HasMatchingGameplayTag(Tool.Tag); });
    }
}
