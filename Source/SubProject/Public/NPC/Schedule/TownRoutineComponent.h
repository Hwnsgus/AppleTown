#pragma once

#include "Components/ActorComponent.h"
#include "Town/Decoration/TownDecorationTypes.h"
#include "TownRoutineComponent.generated.h"

UENUM()
enum class ETownErrand : uint8
{
    Home, Stroll, Quiet, Yard, Seat, Nap, Social, Pond, Admire, Lamp, Market, Cafe, Trade
};

UENUM()
enum class ETownStance : uint8
{
    // Away is inside somebody else's building, under the care of whoever asked them in.
    Idle, Walking, Resting, Indoors, Away
};

// What this resident is doing right now. The routine subsystem decides what comes next.
UCLASS()
class SUBPROJECT_API UTownRoutineComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    UTownRoutineComponent();
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

    void SetOut(ETownErrand Next,TArray<FVector> Route,const FTownFurnishing& Piece,int32 Seat,bool bCurious);
    void Reroute(TArray<FVector> Route);
    void Arrive(ETownStance Next,double Until,FName About);
    void Say(const FText& Words,double Until);
    // The current line of a chat with another resident. Empty when they are not in one.
    void Chat(const FText& Words) { Exchange=Words; }
    const FText& Overheard() const { return Exchange; }
    void SetGuest(bool bPresent) { bGuest=bPresent; }
    // Forget the piece in use, for example after the player picked it up.
    void Release();

    // Advances along the route. Returns false once there is nothing left to walk.
    bool Next(const FVector& Feet,FVector& Waypoint);
    // True after a while without getting closer to the current waypoint.
    bool IsStuck(const FVector& Feet,double Now);

    ETownErrand Errand() const { return Doing; }
    ETownStance Stance() const { return State; }
    // Nobody can meet them on the island.
    bool IsInside() const { return State==ETownStance::Indoors || State==ETownStance::Away; }
    double Deadline() const { return Until; }
    void SetDeadline(double Time) { Until=Time; }
    FName Topic() const { return Subject; }
    const FTownFurnishing& Target() const { return Using; }
    int32 Seat() const { return Slot; }
    bool HasGuest() const { return bGuest; }
    bool IsCurious() const { return bNew; }
    int32 Retries() const { return Attempts; }
    const TArray<FVector>& Route() const { return Points; }
    FText Bubble(double Now) const;

private:
    ETownErrand Doing=ETownErrand::Stroll;
    ETownStance State=ETownStance::Idle;
    TArray<FVector> Points;
    int32 Index=0;
    int32 Attempts=0;
    FTownFurnishing Using;
    int32 Slot=INDEX_NONE;
    double Until=0;
    // What guests can see and hear. Everything else stays with the host.
    UPROPERTY(Replicated)
    FName Subject;
    UPROPERTY(Replicated)
    FText Exchange;
    UPROPERTY(Replicated)
    FText Speech;
    // In the host's world time.
    UPROPERTY(Replicated)
    double SpeechUntil=0;
    double Closest=TNumericLimits<double>::Max();
    double Progressed=-1;
    bool bGuest=false;
    bool bNew=false;
};
