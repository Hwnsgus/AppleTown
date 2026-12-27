#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "TownShopSubsystem.generated.h"

class ATownCharacterBase;

enum class ETownTradeResult : uint8
{
    Ok, Closed, SoldOut, Poor, NoSpace, Known, Unsellable
};

// One line on today's counter.
struct FTownOffer
{
    FName Item;
    int32 Quantity = 1;
    int32 Price = 0;
    int32 Stock = 0;
    // A recipe card teaches the shape for Item instead of handing it over.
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

    bool IsTrading(ATownCharacterBase* User) const;
    // Rolls over by itself when the village day changes.
    const TArray<FTownOffer>& Offers(ATownCharacterBase* User);

    // The expected item protects a click made just as the day changes.
    ETownTradeResult CheckBuy(ATownCharacterBase* User,int32 Index,FName Expected);
    ETownTradeResult Buy(ATownCharacterBase* User,int32 Index,FName Expected);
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
    TArray<FTownOffer> Today;
};
