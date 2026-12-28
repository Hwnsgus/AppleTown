#pragma once

#include "Subsystems/WorldSubsystem.h"
#include "TownStorageSubsystem.generated.h"

class ATownCharacterBase;

enum class ETownStoreResult : uint8
{
    Ok, NotHome, Refused, BagFull, StorageFull, Missing
};

// Moves belongings between a player's bag and the storage at their home. Neither side ever loses one.
UCLASS()
class SUBPROJECT_API UTownStorageSubsystem : public UWorldSubsystem
{
    GENERATED_BODY()
public:
    // The door address of the player's own home.
    static const FName Home;
    bool IsHome() const;
    ETownStoreResult Store(ATownCharacterBase* User,int32 Slot,int32 Quantity);
    ETownStoreResult Fetch(ATownCharacterBase* User,FName Item,int32 Quantity);
    // Returns how many pieces were put away.
    int32 StoreFurniture(ATownCharacterBase* User);
    static FText Explain(ETownStoreResult Result);
};