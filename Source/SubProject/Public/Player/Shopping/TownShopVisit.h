#pragma once

#include "Subsystems/LocalPlayerSubsystem.h"
#include "TownShopVisit.generated.h"

class ATownCharacterBase;

// Which side of the counter this player is looking at. Trades belong to the shop subsystem.
UCLASS()
class SUBPROJECT_API UTownShopVisit : public ULocalPlayerSubsystem
{
    GENERATED_BODY()
public:
    ATownCharacterBase* Customer() const;
    bool IsOpen() const;
    // At the counter of a friend's own shop.
    bool IsBrowsing() const;
    bool IsSelling() const { return bSelling; }
    int32 Slot() const { return Selected; }
    void Click(FName Button);

private:
    bool bSelling = false;
    int32 Selected = 0;
};
