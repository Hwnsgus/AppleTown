#pragma once

#include "Subsystems/WorldSubsystem.h"
#include "TownClockSubsystem.generated.h"

UENUM(BlueprintType)
enum class ETownPhase : uint8
{
    Morning, Afternoon, Evening, Night, Any UMETA(Hidden)
};

DECLARE_MULTICAST_DELEGATE_TwoParams(FTownPhaseChanged, int32, ETownPhase);
DECLARE_MULTICAST_DELEGATE_OneParam(FTownTimeSkipped, double);

// The only owner of village time. Everything else asks for it, or listens for a new quarter of the day.
UCLASS()
class SUBPROJECT_API UTownClockSubsystem : public UWorldSubsystem
{
    GENERATED_BODY()
public:
    // Four quarters of one real hour. A village day begins at 06:00.
    static constexpr double PhaseSeconds = 3600.;
    static constexpr double DaySeconds = PhaseSeconds*4;
    static constexpr double FirstMorning = 1200.;

    virtual void OnWorldBeginPlay(UWorld& World) override;
    virtual void Deinitialize() override;

    // Real seconds of play since 06:00 on the first day.
    double Elapsed() const;

    UFUNCTION(BlueprintPure, Category="Time")
    int32 Day() const;
    UFUNCTION(BlueprintPure, Category="Time")
    ETownPhase Phase() const;
    // 0 to 24.
    UFUNCTION(BlueprintPure, Category="Time")
    float Hour() const;

    // Identifies one quarter of one day. Per-quarter limits compare this instead of keeping timers.
    int32 Quarter() const { return FMath::FloorToInt32(Elapsed()/PhaseSeconds); }
    double SecondsUntil(ETownPhase Next) const;

    static FText PhaseName(ETownPhase Phase);
    static FDateTime LegacyDate() { return FDateTime(2027,1,1); }
    static FDateTime CalendarAt(double PlaySeconds,FDateTime StartDate=LegacyDate());
    FDateTime Calendar() const { return CalendarAt(Elapsed(),FirstDate); }
    FDateTime Epoch() const { return FirstDate; }
    void StartNew();
    static FDateTime UtcStamp();
    static double ResumeAt(double Saved,FDateTime StartDate,FDateTime StampUtc,FDateTime NowUtc);
    static double Limit(FDateTime StartDate);
    void StartAt(FDateTime Local);
    static bool ValidTime(double Seconds,FDateTime StartDate);
    bool Restore(double Seconds,FDateTime StartDate);
    FText Label() const;

    // Always moves forward, to the next start of the requested quarter. Returns the seconds skipped.
    double SkipTo(ETownPhase Next);
    bool Restore(double Seconds);
    // Keeps up with the clock of another computer. A jump ahead is announced like a skip.
    bool Follow(double Seconds,FDateTime StartDate);

    FTownPhaseChanged OnPhaseChanged;
    FTownTimeSkipped OnSkipped;

private:
    FDateTime FirstDate = LegacyDate();
    double Base = FirstMorning;
    double Stamp = 0.;
    int32 Announced = 0;
    FTimerHandle Boundary;
    void Set(double Seconds);
    void Arm();
    void Announce();
};
