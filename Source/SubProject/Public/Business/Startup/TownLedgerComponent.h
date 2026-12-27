#pragma once

#include "Components/ActorComponent.h"
#include "TownLedgerComponent.generated.h"

USTRUCT()
struct SUBPROJECT_API FTownLedger
{
    GENERATED_BODY()

    // The village day the next four numbers belong to.
    UPROPERTY(SaveGame)
    int32 Day = 0;
    UPROPERTY(SaveGame)
    int32 Sold = 0;
    UPROPERTY(SaveGame)
    int32 Sales = 0;
    UPROPERTY(SaveGame)
    int32 Cost = 0;
    UPROPERTY(SaveGame)
    int32 Wages = 0;

    // Coins still in the till, after ingredients. They wait here until the shop is settled.
    UPROPERTY(SaveGame)
    int32 Till = 0;

    UPROPERTY(SaveGame)
    int32 TotalSold = 0;
};

// The shop's account book. Prices, wages and the purse are decided elsewhere.
UCLASS(ClassGroup=(Town), meta=(BlueprintSpawnableComponent))
class SUBPROJECT_API UTownLedgerComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    static constexpr int32 Limit = 9999999;

    const FTownLedger& Get() const { return Book; }
    // Starts a new page when the day has changed. The till is never cleared.
    void Turn(int32 Day);
    void Sell(int32 Price,int32 Cost);
    // Pays out of the till only. Returns what was really paid, so a slow day never becomes a debt.
    int32 PayWage(int32 Amount);
    // Empties the till.
    int32 Collect();

    static bool IsValidSnapshot(const FTownLedger& Saved);
    bool Restore(const FTownLedger& Saved);

    FSimpleMulticastDelegate OnChanged;

private:
    UPROPERTY()
    FTownLedger Book;
};
