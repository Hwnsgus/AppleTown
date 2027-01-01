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
    // The one place that decides whether the village's time may jump because this person goes to bed.
    // For now the host decides for everybody. To wait until all are in bed, ask here for everybody else's bed too.
    bool MaySkipTime(const ATownCharacterBase* User) const;

private:
    bool bAsleep = false;
    FTimerHandle Timer;
    void Wake(ETownPhase Phase);
};
