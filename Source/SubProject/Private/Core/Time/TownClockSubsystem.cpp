#include "Core/Time/TownClockSubsystem.h"
#include "Engine/World.h"
#include "TimerManager.h"

void UTownClockSubsystem::OnWorldBeginPlay(UWorld& World)
{
    Super::OnWorldBeginPlay(World);
    Set(Base);
    Announced=Quarter();
}

void UTownClockSubsystem::Deinitialize()
{
    GetWorld()->GetTimerManager().ClearTimer(Boundary);
    Super::Deinitialize();
}

double UTownClockSubsystem::Elapsed() const
{
    return Base+FMath::Max(0.,GetWorld()->GetTimeSeconds()-Stamp);
}

int32 UTownClockSubsystem::Day() const
{
    return 1+FMath::FloorToInt32(Elapsed()/DaySeconds);
}

ETownPhase UTownClockSubsystem::Phase() const
{
    return ETownPhase(Quarter()%4);
}

float UTownClockSubsystem::Hour() const
{
    return FMath::Fmod(6.+FMath::Fmod(Elapsed(),DaySeconds)*24./DaySeconds,24.);
}

double UTownClockSubsystem::SecondsUntil(ETownPhase Next) const
{
    const double Now=FMath::Fmod(Elapsed(),DaySeconds);
    const double Wait=int32(Next)*PhaseSeconds-Now;
    return Wait>0. ? Wait : Wait+DaySeconds;
}

FText UTownClockSubsystem::PhaseName(ETownPhase Phase)
{
    switch (Phase)
    {
    case ETownPhase::Morning: return NSLOCTEXT("TownClock","Morning","아침");
    case ETownPhase::Afternoon: return NSLOCTEXT("TownClock","Afternoon","오후");
    case ETownPhase::Evening: return NSLOCTEXT("TownClock","Evening","저녁");
    case ETownPhase::Night: return NSLOCTEXT("TownClock","Night","밤");
    default: return FText::GetEmpty();
    }
}

FText UTownClockSubsystem::Label() const
{
    // Ten-minute steps stay readable while the clock runs at six times real speed.
    const int32 Minutes=FMath::FloorToInt32(Hour()*6.f)*10;
    return FText::FromString(FString::Printf(TEXT("%d일째  %s  %d:%02d"),Day(),
        *PhaseName(Phase()).ToString(),Minutes/60,Minutes%60));
}

void UTownClockSubsystem::Set(double Seconds)
{
    Base=Seconds;
    Stamp=GetWorld()->GetTimeSeconds();
    Arm();
}

void UTownClockSubsystem::Arm()
{
    const double Left=PhaseSeconds-FMath::Fmod(Elapsed(),PhaseSeconds);
    GetWorld()->GetTimerManager().SetTimer(Boundary,this,&ThisClass::Announce,FMath::Max(.05,Left+.01),false);
}

void UTownClockSubsystem::Announce()
{
    Arm();
    if (Quarter()==Announced) return;
    Announced=Quarter();
    OnPhaseChanged.Broadcast(Day(),Phase());
}

double UTownClockSubsystem::SkipTo(ETownPhase Next)
{
    if (Next>=ETownPhase::Any) return 0.;
    const double Skipped=SecondsUntil(Next);
    // Land just inside the quarter so rounding never leaves the clock on its last moment.
    Set(Elapsed()+Skipped+.001);
    OnSkipped.Broadcast(Skipped);
    Announce();
    return Skipped;
}

bool UTownClockSubsystem::Restore(double Seconds)
{
    if (!FMath::IsFinite(Seconds) || Seconds<0. || Seconds>DaySeconds*100000.) return false;
    Set(Seconds);
    Announced=Quarter();
    return true;
}
