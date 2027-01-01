#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "TownShopSubsystem.generated.h"

class ATownCharacterBase;

enum class ETownTradeResult : uint8
{
    Ok, Closed, SoldOut, Poor, NoSpace, Known, Unsellable, Asked
};

// One line on today's counter. Guests get it from the host.
USTRUCT()
struct FTownOffer
{
    GENERATED_BODY()
    UPROPERTY()
    FName Item;
    UPROPERTY()
    int32 Quantity = 1;
    UPROPERTY()
    int32 Price = 0;
    UPROPERTY()
    int32 Stock = 0;
    // A recipe card teaches the shape for Item instead of handing it over.
    UPROPERTY()
    bool bRecipe = false;
};

// Only what cannot be worked out again from the day.
USTRUCT()
struct SUBPROJECT_API FTownShopRecord
{
    GENERATED_BODY()

    UPROPERTY(SaveGame)
    int32 Seed = 0;

    UPROPERTY(SaveGame)
    int32 Day = 0;

    UPROPERTY(SaveGame)
    TArray<int32> Sold;

    UPROPERTY(SaveGame)
    FName Card;

    // Sold counts belong to these specific lines even if new models join the next rotation.
    UPROPERTY(SaveGame)
    TArray<FName> Display;
};

// The market stall: what is for sale today, and each trade between a wallet and a bag.
UCLASS()
class SUBPROJECT_API UTownShopSubsystem : public UWorldSubsystem
{
    GENERATED_BODY()
public:
    static constexpr int32 DailyFurniture = 4;
    FSimpleMulticastDelegate OnChanged;
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;

    bool IsTrading(ATownCharacterBase* User) const;
    // Rolls over by itself when the village day changes.
    const TArray<FTownOffer>& Offers(ATownCharacterBase* User);
    // On a guest's computer: the host's counter. It is the same for everybody.
    void Show(const TArray<FTownOffer>& Offers);
    // Why a trade did not happen, for the customer.
    static FText Reason(ETownTradeResult Result);

    // The expected item protects a click made just as the day changes.
    ETownTradeResult CheckBuy(ATownCharacterBase* User,int32 Index,FName Expected);
    // A guest asks the host for it and pays when the answer comes.
    ETownTradeResult Buy(ATownCharacterBase* User,int32 Index,FName Expected);
    // Changes nothing on the island, so guests do it on their own.
    ETownTradeResult Sell(ATownCharacterBase* User,int32 Slot,int32 Quantity);
    ETownTradeResult CheckOrder(ATownCharacterBase* User,FName Item) const;
    ETownTradeResult Order(ATownCharacterBase* User,FName Item);

    // Four different pieces per day, covering the full pool once per rotation.
    static TArray<FName> FurnitureFor(int32 Seed,int32 Day);

    const FTownShopRecord& Snapshot() const { return Record; }
    static bool IsValidSnapshot(const FTownShopRecord& Saved);
    bool Restore(const FTownShopRecord& Saved,bool bLegacyDisplay=false);

private:
    FTownShopRecord Record;
    bool bOrdering=false;
    bool bShown=false;
    bool Receive(ATownCharacterBase& User,FName Item,int32 Quantity,int32 Price,bool bRecipe);
    TArray<FTownOffer> Today;
};
