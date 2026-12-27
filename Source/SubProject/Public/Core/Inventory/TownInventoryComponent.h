#pragma once

#include "Components/ActorComponent.h"
#include "Core/Inventory/TownItems.h"
#include "TownInventoryComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FTownInventoryChanged);

// Owns one character's bag. All failed mutations leave every slot unchanged.
UCLASS(ClassGroup=(Town), meta=(BlueprintSpawnableComponent))
class SUBPROJECT_API UTownInventoryComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UTownInventoryComponent();
    static constexpr int32 Capacity = 20;

    UPROPERTY(BlueprintAssignable, Category="Bag")
    FTownInventoryChanged OnChanged;

    // Only committed gains, never sorting, restoring a snapshot or a failed exchange.
    DECLARE_MULTICAST_DELEGATE_OneParam(FReceived,FName);
    FReceived OnReceived;

    UFUNCTION(BlueprintPure, Category="Bag")
    FTownStack GetSlot(int32 Index) const;

    UFUNCTION(BlueprintPure, Category="Bag")
    int32 Count(FName Item) const;

    UFUNCTION(BlueprintPure, Category="Bag")
    int32 FindSlot(FName Item) const;

    UFUNCTION(BlueprintPure, Category="Bag")
    int32 OccupiedSlots() const;

    UFUNCTION(BlueprintPure, Category="Bag")
    bool CanAdd(FName Item, int32 Quantity = 1) const;

    UFUNCTION(BlueprintCallable, Category="Bag")
    bool TryAdd(FName Item, int32 Quantity = 1);

    UFUNCTION(BlueprintCallable, Category="Bag")
    bool RemoveAt(int32 Index, int32 Quantity = 1);

    // Hand in every cost and receive the gain as one change, or change nothing.
    bool CanExchange(TConstArrayView<FTownStack> Costs, const FTownStack& Gain) const;
    bool TryExchange(TConstArrayView<FTownStack> Costs, const FTownStack& Gain);

    // Move into empty space, merge like items up to the stack limit, or swap two stacks.
    UFUNCTION(BlueprintCallable, Category="Bag")
    bool MoveStack(int32 From, int32 To);

    UFUNCTION(BlueprintCallable, Category="Bag")
    void Organize();

    const TArray<FTownStack>& Snapshot() const { return Slots; }
    static bool IsValidSnapshot(const TArray<FTownStack>& Saved);
    bool Restore(const TArray<FTownStack>& Saved);

private:
    UPROPERTY()
    TArray<FTownStack> Slots;

    static bool Insert(TArray<FTownStack>& Into, FName Item, int32 Quantity);
    static bool Withdraw(TArray<FTownStack>& From, FName Item, int32 Quantity);
};
