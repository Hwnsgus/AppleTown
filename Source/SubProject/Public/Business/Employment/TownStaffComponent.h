#pragma once

#include "Components/ActorComponent.h"
#include "TownStaffComponent.generated.h"

USTRUCT()
struct SUBPROJECT_API FTownContract
{
    GENERATED_BODY()

    UPROPERTY(SaveGame)
    FName Resident;

    // Coins for one village day with at least one sale.
    UPROPERTY(SaveGame)
    int32 Wage = 0;

    // Signed as a friend lending a hand.
    UPROPERTY(SaveGame)
    bool bFriend = false;

    // The last day that was settled.
    UPROPERTY(SaveGame)
    int32 PaidDay = 0;
};

// One owner's contracts. Terms, friendship and pay are decided by the hiring and business subsystems.
UCLASS(ClassGroup=(Town), meta=(BlueprintSpawnableComponent))
class SUBPROJECT_API UTownStaffComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    static constexpr int32 Limit = 2;

    const TArray<FTownContract>& Contracts() const { return Staff; }
    const FTownContract* Find(FName Resident) const;
    bool IsFull() const { return Staff.Num()>=Limit; }

    // Replaces the old terms of somebody who already works here.
    bool Sign(FName Resident,int32 Wage,bool bFriend);
    bool End(FName Resident);
    // False when this day has been settled already.
    bool MarkPaid(FName Resident,int32 Day);

    static bool IsValidSnapshot(const TArray<FTownContract>& Saved);
    bool Restore(const TArray<FTownContract>& Saved);

    FSimpleMulticastDelegate OnChanged;

private:
    UPROPERTY()
    TArray<FTownContract> Staff;
};
