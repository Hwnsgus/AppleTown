#pragma once

#include "Subsystems/WorldSubsystem.h"
#include "TownRestSubsystem.generated.h"

class ATownCharacterBase;
class UTownInteractionPoint;
enum class ETownPhase : uint8;

// The players' sleep: everybody on the island in a bed, a fade, the clock, then everything that grows with time.
// Alone, the player chooses when to wake up, also once everybody else has gone. Together it is always the next morning.
// The host counts and decides. A guest's computer shows the same night at the same time.
UCLASS()
class SUBPROJECT_API UTownRestSubsystem : public UWorldSubsystem
{
    GENERATED_BODY()
public:
    virtual void OnWorldBeginPlay(UWorld& World) override;
    virtual void Deinitialize() override;

    // True while the wake-up choices should be shown.
    bool IsChoosing(ATownCharacterBase* User) const;
    // In bed, and waiting for the others.
    bool IsWaiting(ATownCharacterBase* User) const;
    int32 InBed() const { return Lying; }
    int32 People() const { return Everybody; }
    bool IsAsleep() const { return bAsleep; }
    // The screen of this computer is about to go dark.
    FSimpleMulticastDelegate OnNight;
    bool SleepUntil(ATownCharacterBase* User,ETownPhase Phase);
    // The one place that decides whether the village's time may jump because this person is in bed:
    // on the host's computer, and only once everybody on the island is in bed too.
    bool MaySkipTime(const ATownCharacterBase* User) const;

private:
    // A seat on the bed, or none for somebody who sits on the floor next to it.
    struct FSleeper
    {
        TWeakObjectPtr<ATownCharacterBase> User;
        TWeakObjectPtr<UTownInteractionPoint> Bed;
        int32 Seat = INDEX_NONE;
    };
    TArray<FSleeper> Sleepers;
    TMap<TWeakObjectPtr<ATownCharacterBase>,double> Told;
    int32 Lying = 0;
    int32 Everybody = 0;
    bool bAsleep = false;
    // Somebody is in bed, and not alone on the island. Those who are just arriving count.
    bool bTogether = false;
    double Since = 0;
    FTimerHandle Timer;
    FTimerHandle Watch;

    UTownInteractionPoint* BedOf(const ATownCharacterBase* User) const;
    bool IsLying(const ATownCharacterBase& User) const;
    void Tend();
    void TendGuest();
    void Show() const;
    void LieDown(ATownCharacterBase& User,UTownInteractionPoint& Bed);
    int32 FreeSeat(const UTownInteractionPoint& Bed) const;
    void Settle(const FSleeper& Sleeper) const;
    static void GetUp(ATownCharacterBase& User);
    void FallAsleep(ETownPhase Phase);
    void Wake(ETownPhase Phase);
    void Darken() const;
    void Brighten() const;
};
