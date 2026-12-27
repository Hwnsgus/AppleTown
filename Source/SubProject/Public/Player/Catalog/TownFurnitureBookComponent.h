#pragma once

#include "Components/ActorComponent.h"
#include "Core/Inventory/TownItems.h"
#include "TownFurnitureBookComponent.generated.h"

// Records first discoveries. Neither the number held nor placed copies belong here.
UCLASS(ClassGroup=(Town),meta=(BlueprintSpawnableComponent))
class SUBPROJECT_API UTownFurnitureBookComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    UTownFurnitureBookComponent();
    FSimpleMulticastDelegate OnChanged;

    UFUNCTION(BlueprintPure,Category="Catalog")
    bool Knows(FName Item) const { return Seen.Contains(Item); }

    int32 Count(ETownFurnitureGroup Group=ETownFurnitureGroup::All) const;
    FName LatestDiscovery() const { return Latest; }
    bool Discover(FName Item);
    TArray<FName> Snapshot() const;
    static bool IsValidSnapshot(TConstArrayView<FName> Items);
    bool Restore(TConstArrayView<FName> Items);

private:
    TSet<FName> Seen;
    // Session-only bookmark. A restored list is ordered by catalog number, not discovery time.
    FName Latest;
};
