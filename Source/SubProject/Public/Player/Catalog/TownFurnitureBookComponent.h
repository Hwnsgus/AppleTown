#pragma once

#include "Components/ActorComponent.h"
#include "Core/Inventory/TownItems.h"
#include "TownFurnitureBookComponent.generated.h"

// Records first discoveries: furniture, and finds such as fruit, fish, fossils and materials. Neither the number held nor placed copies belong here.
UCLASS(ClassGroup=(Town),meta=(BlueprintSpawnableComponent))
class SUBPROJECT_API UTownFurnitureBookComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    UTownFurnitureBookComponent();
    FSimpleMulticastDelegate OnChanged;

    UFUNCTION(BlueprintPure,Category="Catalog")
    bool Knows(FName Item) const { return Seen.Contains(Item); }

    // Furniture only.
    int32 Count(ETownFurnitureGroup Group=ETownFurnitureGroup::All) const;
    // Everything that belongs in the book without being furniture, in catalog order.
    static TArray<FName> Finds(FName Section=NAME_None);
    int32 CountFinds(FName Section=NAME_None) const;
    FName LatestDiscovery() const { return Latest; }
    bool Discover(FName Item);
    TArray<FName> Snapshot() const;
    TArray<FName> FoundSnapshot() const;
    static bool IsValidFinds(TConstArrayView<FName> Items);
    static bool IsValidSnapshot(TConstArrayView<FName> Items);
    bool Restore(TConstArrayView<FName> Items,TConstArrayView<FName> Found={});

private:
    TSet<FName> Seen;
    // Session-only bookmark. A restored list is ordered by catalog number, not discovery time.
    FName Latest;
};
