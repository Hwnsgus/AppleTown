#pragma once

#include "Business/Cafe/TownCafeMenu.h"
#include "Subsystems/LocalPlayerSubsystem.h"
#include "TownCafeShift.generated.h"

class ATownCharacterBase;
struct FTownOrder;

// This player's side of the cafe counter: the cup they put together and the ticket it is for, or the drink they ask for.
// Orders belong to the cafe subsystem.
UCLASS()
class SUBPROJECT_API UTownCafeShift : public ULocalPlayerSubsystem
{
    GENERATED_BODY()
public:
    ATownCharacterBase* Worker() const;
    bool IsOpen() const;
    // Reading the notice at the counter. The shift starts with a click.
    bool IsReading() const;
    // In front of a resident at work, choosing a drink or waiting for it.
    bool IsOrdering() const;
    // The chosen ticket, or the oldest one that needs something.
    const FTownOrder* Ticket() const;
    const FTownMix& Mix() const { return Cup; }

    void Click(FName Button);
    // F does whatever comes next: pour, stop, or hand over.
    void Primary();

private:
    FTownMix Cup;
    int32 Chosen=0;
};
