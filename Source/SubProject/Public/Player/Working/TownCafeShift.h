#pragma once

#include "Business/Cafe/TownCafeMenu.h"
#include "Subsystems/LocalPlayerSubsystem.h"
#include "TownCafeShift.generated.h"

class ATownCharacterBase;
struct FTownOrder;

// The cup this player is putting together, and the ticket it is for. Orders belong to the cafe subsystem.
UCLASS()
class SUBPROJECT_API UTownCafeShift : public ULocalPlayerSubsystem
{
    GENERATED_BODY()
public:
    ATownCharacterBase* Worker() const;
    bool IsOpen() const;
    // Reading the notice at the counter. The shift starts with a click.
    bool IsReading() const;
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
