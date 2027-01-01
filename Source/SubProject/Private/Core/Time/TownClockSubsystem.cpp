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
    return FMath::Min(Limit(FirstDate),Base+FMath::Max(0.,GetWorld()->GetTimeSeconds()-Stamp));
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

double UTownClockSubsystem::Limit(FDateTime StartDate)
{
    // Leave one second for floating-point rounding at the end of year 9999.
    return ((FDateTime::MaxValue()-StartDate).GetTotalSeconds()-21601.)*DaySeconds/86400.;
}

FDateTime UTownClockSubsystem::UtcStamp()
{
    if (GIsAutomationTesting || FParse::Param(FCommandLine::Get(),TEXT("TownNoSave")) ||
        FParse::Param(FCommandLine::Get(),TEXT("TownTestProfile"))) return FDateTime(2030,1,1);
    return FDateTime::UtcNow();
}

double UTownClockSubsystem::ResumeAt(double Saved,FDateTime StartDate,FDateTime StampUtc,FDateTime NowUtc)
{
    if (StampUtc.GetTicks()<=0 || StampUtc>=NowUtc) return Saved;
    const double Away=(NowUtc-StampUtc).GetTotalDays()*DaySeconds;
    return FMath::Min(Limit(StartDate),Saved+Away);
}

void UTownClockSubsystem::StartNew()
{
    if (!GIsAutomationTesting && !FParse::Param(FCommandLine::Get(),TEXT("TownTestProfile")) &&
        !FParse::Param(FCommandLine::Get(),TEXT("TownNoSave"))) StartAt(FDateTime::Now());
}

void UTownClockSubsystem::StartAt(FDateTime Local)
{
    // A start before dawn belongs to the previous 06:00 business day.
    const auto Date=(Local-FTimespan::FromHours(6)).GetDate();
    Restore((Local-Date-FTimespan::FromHours(6)).GetTotalSeconds()*DaySeconds/86400.,Date);
}

FDateTime UTownClockSubsystem::CalendarAt(double PlaySeconds,FDateTime StartDate)
{
    return StartDate+FTimespan::FromHours(6)+FTimespan::FromSeconds(PlaySeconds*86400./DaySeconds);
}

FText UTownClockSubsystem::Label() const
{
    const FDateTime Now=Calendar();
    return FText::FromString(FString::Printf(TEXT("%d월 %d일  %02d:%02d"),
        Now.GetMonth(),Now.GetDay(),Now.GetHour(),Now.GetMinute()/10*10));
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
    Set(FMath::Min(Limit(FirstDate),Elapsed()+Skipped+.001));
    OnSkipped.Broadcast(Skipped);
    Announce();
    return Skipped;
}

bool UTownClockSubsystem::Restore(double Seconds)
{
    return Restore(Seconds,FirstDate);
}

bool UTownClockSubsystem::ValidTime(double Seconds,FDateTime StartDate)
{
    return StartDate.GetTicks()>=0 && StartDate<FDateTime::MaxValue() &&
        StartDate.GetTimeOfDay().GetTicks()==0 && FMath::IsFinite(Seconds) &&
        Seconds>=0. && Seconds<=Limit(StartDate);
}

bool UTownClockSubsystem::Restore(double Seconds,FDateTime StartDate)
{
    if (!ValidTime(Seconds,StartDate)) return false;
    FirstDate=StartDate;
    Set(Seconds);
    Announced=Quarter();
    return true;
}

bool UTownClockSubsystem::Follow(double Seconds,FDateTime StartDate)
{
    if (!ValidTime(Seconds,StartDate)) return false;
    const double Ahead=Seconds-Elapsed();
    FirstDate=StartDate;
    Set(Seconds);
    if (Ahead>1.) OnSkipped.Broadcast(Ahead);
    // A small step back over the start of a quarter must not announce it twice.
    if (Quarter()>Announced) Announce();
    return true;
}
