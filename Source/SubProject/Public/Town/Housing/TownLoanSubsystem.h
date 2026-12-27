#pragma once

#include "Subsystems/WorldSubsystem.h"
#include "TownLoanSubsystem.generated.h"

class ATownCharacterBase;

enum class ETownRepayResult : uint8
{
    Ok, Cleared, NoDebt, Nothing, Poor
};

// One repayment: from a purse to what is left on the house. Only ever started by the player.
UCLASS()
class SUBPROJECT_API UTownLoanSubsystem : public UWorldSubsystem
{
    GENERATED_BODY()
public:
    // An amount above the remaining loan pays exactly the rest.
    ETownRepayResult Check(const ATownCharacterBase* User,int32 Amount) const;
    ETownRepayResult Repay(ATownCharacterBase* User,int32 Amount);
};
