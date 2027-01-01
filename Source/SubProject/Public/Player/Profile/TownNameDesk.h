#pragma once

#include "Subsystems/LocalPlayerSubsystem.h"
#include "TownNameDesk.generated.h"

class ATownController;

// The page on which this player writes their own name. It opens by itself once, and from the phone after that.
UCLASS()
class SUBPROJECT_API UTownNameDesk : public ULocalPlayerSubsystem
{
    GENERATED_BODY()
public:
    virtual void Deinitialize() override;
    bool IsOpen() const { return Holder.IsValid(); }
    // Nobody has answered yet, so there is no way around it.
    bool IsFirst() const { return bFirst; }
    void Open(ATownController* PC);
    // Opens the page for somebody whose save has no name yet.
    void AskOnce(ATownController* PC);
    void Close();
    // Escape. Does nothing while the first answer is missing.
    void Cancel();
    void Click(FName Button);
    static TConstArrayView<const TCHAR*> Ideas();

private:
    TWeakObjectPtr<ATownController> Holder;
    bool bFirst = false;
    void Submit();
};
