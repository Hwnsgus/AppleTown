#pragma once

#include "Subsystems/WorldSubsystem.h"
#include "TownRestSubsystem.generated.h"

class ATownCharacterBase;
enum class ETownPhase : uint8;

// The player's sleep: a bed session, a fade, the clock, then everything that grows with time.
UCLASS()
class SUBPROJECT_API UTownRestSubsystem : public UWorldSubsystem
{
    GENERATED_BODY()
public:
    virtual void Deinitialize() override;

    // True while the wake-up choices should be shown.
    bool IsChoosing(ATownCharacterBase* User) const;
    bool IsAsleep() const { return bAsleep; }
    bool SleepUntil(ATownCharacterBase* User,ETownPhase Phase);

private:
    bool bAsleep = false;
    FTimerHandle Timer;
    void Wake(ETownPhase Phase);
};
