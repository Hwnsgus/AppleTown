#pragma once

#include "Components/ActorComponent.h"
#include "TownCafeStockComponent.generated.h"

USTRUCT()
struct SUBPROJECT_API FTownCafeRecord
{
    GENERATED_BODY()

    // The quarter of the day these cups were used in.
    UPROPERTY(SaveGame)
    int32 Quarter = INDEX_NONE;

    UPROPERTY(SaveGame)
    int32 Used = 0;
};

// Ingredients on the cafe's shelf, counted in cups. An order holds one cup until it is made or dropped.
UCLASS()
class SUBPROJECT_API UTownCafeStockComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    static constexpr int32 Capacity = 12;

    int32 Left() const { return Capacity-Record.Used-Held.Num(); }
    void Refill(int32 Quarter);
    bool Reserve(int32 Order);
    bool Commit(int32 Order);
    bool Release(int32 Order) { return Held.Remove(Order)>0; }

    FTownCafeRecord Snapshot() const { return Record; }
    static bool IsValidSnapshot(const FTownCafeRecord& Saved)
    {
        return Saved.Quarter>=INDEX_NONE && Saved.Used>=0 && Saved.Used<=Capacity;
    }
    bool Restore(const FTownCafeRecord& Saved);

    FSimpleMulticastDelegate OnChanged;

private:
    UPROPERTY()
    FTownCafeRecord Record;
    TSet<int32> Held;
};
