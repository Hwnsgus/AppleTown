#include "NPC/Schedule/TownRoutineComponent.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "Net/UnrealNetwork.h"

UTownRoutineComponent::UTownRoutineComponent()
{
    SetIsReplicatedByDefault(true);
}

void UTownRoutineComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(UTownRoutineComponent,Subject);
    DOREPLIFETIME(UTownRoutineComponent,Exchange);
    DOREPLIFETIME(UTownRoutineComponent,Speech);
    DOREPLIFETIME(UTownRoutineComponent,SpeechUntil);
}

FText UTownRoutineComponent::Bubble(double Now) const
{
    if (const auto* Host=GetOwnerRole()<ROLE_Authority ? GetWorld()->GetGameState() : nullptr) Now=Host->GetServerWorldTimeSeconds();
    return Now<SpeechUntil ? Speech : FText::GetEmpty();
}

void UTownRoutineComponent::SetOut(ETownErrand NextErrand,TArray<FVector> Route,const FTownFurnishing& Piece,int32 Seat,bool bCurious)
{
    Doing=NextErrand;
    State=ETownStance::Walking;
    Using=Piece;
    Slot=Seat;
    bNew=bCurious;
    Subject=NAME_None;
    Attempts=0;
    Reroute(MoveTemp(Route));
    Attempts=0;
}

void UTownRoutineComponent::Reroute(TArray<FVector> Route)
{
    Points=MoveTemp(Route);
    Index=0;
    ++Attempts;
    Closest=TNumericLimits<double>::Max();
    Progressed=-1;
}

void UTownRoutineComponent::Arrive(ETownStance Next,double Time,FName About)
{
    State=Next;
    Until=Time;
    Subject=About;
    Points.Reset();
    Index=0;
}

void UTownRoutineComponent::Release()
{
    Using=FTownFurnishing{};
    Slot=INDEX_NONE;
    Subject=NAME_None;
    bNew=false;
}

void UTownRoutineComponent::Say(const FText& Words,double Time)
{
    Speech=Words;
    SpeechUntil=Time;
}

bool UTownRoutineComponent::Next(const FVector& Feet,FVector& Waypoint)
{
    while (Points.IsValidIndex(Index) && FVector::DistSquared2D(Feet,Points[Index])<FMath::Square(22.))
    {
        ++Index;
        Closest=TNumericLimits<double>::Max();
        Progressed=-1;
    }
    if (!Points.IsValidIndex(Index)) return false;
    Waypoint=Points[Index];
    return true;
}

bool UTownRoutineComponent::IsStuck(const FVector& Feet,double Now)
{
    if (!Points.IsValidIndex(Index)) return false;
    const double Left=FVector::Dist2D(Feet,Points[Index]);
    if (Progressed<0 || Left<Closest-4.)
    {
        Closest=Left;
        Progressed=Now;
    }
    return Now-Progressed>1.6;
}
