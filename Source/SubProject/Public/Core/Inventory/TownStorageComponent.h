#pragma once

#include "Components/ActorComponent.h"
#include "Core/Inventory/TownItems.h"
#include "TownStorageComponent.generated.h"

// What one player keeps at home. One entry for each kind, in catalog order, with no stack limit.
UCLASS(ClassGroup=(Town), meta=(BlueprintSpawnableComponent))
class SUBPROJECT_API UTownStorageComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    UTownStorageComponent();
    static constexpr int32 Capacity = 600;
    FSimpleMulticastDelegate OnChanged;

    // Tools stay on the player.
    static bool Accepts(FName Item);

    UFUNCTION(BlueprintPure, Category="Storage")
    int32 Count(FName Item) const;
    UFUNCTION(BlueprintPure, Category="Storage")
    int32 Total() const;
    UFUNCTION(BlueprintPure, Category="Storage")
    bool CanAdd(FName Item, int32 Quantity = 1) const;

    bool TryAdd(FName Item, int32 Quantity = 1);
    bool TryRemove(FName Item, int32 Quantity = 1);

    const TArray<FTownStack>& Snapshot() const { return Kept; }
    static bool IsValidSnapshot(TConstArrayView<FTownStack> Saved);
    bool Restore(TConstArrayView<FTownStack> Saved);

private:
    UPROPERTY()
    TArray<FTownStack> Kept;
    void Sort();
};