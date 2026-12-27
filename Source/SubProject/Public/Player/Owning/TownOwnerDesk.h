#pragma once

#include "Subsystems/LocalPlayerSubsystem.h"
#include "TownOwnerDesk.generated.h"

class ATownCharacterBase;

enum class ETownDeskPage : uint8
{
    Closed, Shop, Staff
};

// Which page of the shop's papers this player is reading. Trading and contracts belong to the business and hiring subsystems.
UCLASS()
class SUBPROJECT_API UTownOwnerDesk : public ULocalPlayerSubsystem
{
    GENERATED_BODY()
public:
    ATownCharacterBase* Owner() const;
    // The papers can only be read inside the hall.
    ETownDeskPage Page() const;
    bool IsAskingToEnd() const { return bEnding; }

    void Click(FName Button);
    // Returns false when nothing was open.
    bool Close();

private:
    ETownDeskPage Current=ETownDeskPage::Closed;
    bool bEnding=false;
    void Turn(ETownDeskPage Next);
};
