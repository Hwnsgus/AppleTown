#pragma once

#include "NPC/Schedule/TownRoutineComponent.h"
#include "Subsystems/WorldSubsystem.h"
#include "Town/Environment/TownWalkMap.h"
#include "TownRoutineSubsystem.generated.h"

class ATownDoor;
class ATownNPCCharacter;
class UTownDecorationSubsystem;
enum class ETownPersonality : uint8;
enum class ETownPhase : uint8;

// Runs every resident's day: picks an errand from personality and time, walks there, and uses what the player built.
UCLASS()
class SUBPROJECT_API UTownRoutineSubsystem : public UTickableWorldSubsystem
{
    GENERATED_BODY()
public:
    // Called once the save is restored. Automation starts it explicitly to keep other tests still.
    void Start();
    void Stop();
    bool IsRunning() const { return bRunning; }

    virtual void Tick(float DeltaTime) override;
    virtual TStatId GetStatId() const override;
    virtual bool IsTickable() const override { return bRunning && Super::IsTickable(); }
    virtual void Deinitialize() override;

    static TConstArrayView<ETownErrand> Plan(ETownPersonality Personality,ETownPhase Phase);
    static float Pace(ETownPersonality Personality);

    // bInstant places the resident at the destination, for time skips and arrivals nobody can see.
    bool Send(ATownNPCCharacter& Resident,ETownErrand Errand,bool bInstant=false);
    // The same errand at a place somebody else has already picked.
    bool SendTo(ATownNPCCharacter& Resident,ETownErrand Errand,const FVector& Spot,bool bInstant=false);
    // Takes a resident off the island and into a room people are in, or out of sight when Spot is null.
    // They stay until StepOut. Calling it again only moves them.
    void StepIn(ATownNPCCharacter& Resident,const FVector* Spot,const FRotator& Facing,FName About);
    // Back on the island, in front of this address.
    void StepOut(ATownNPCCharacter& Resident,FName Address);
    // Whether this personality is up and about in this quarter.
    static bool IsAwake(ETownPersonality Personality,ETownPhase Phase) { return Plan(Personality,Phase)[0]!=ETownErrand::Home; }
    // Whoever is at home in this quarter is in bed. The night owl is never one of them.
    static bool IsBedtime(ETownPersonality Personality,ETownPhase Phase);
    // At home right now, and whether they can open the door.
    bool IsHome(const ATownNPCCharacter& Resident) const;
    bool IsAsleepAtHome(const ATownNPCCharacter& Resident) const;

private:
    struct FPlanStop
    {
        FTownFurnishing Piece;
        int32 Seat=INDEX_NONE;
        FIntPoint Cell=FIntPoint(-1,-1);
    };

    bool bRunning=false;
    FTownWalkMap Map;
    // The rooms of residents who have a guest, by address.
    TMap<FName,FTownWalkMap> Homes;
    FRandomStream Random;
    TMap<FName,TWeakObjectPtr<ATownDoor>> Doors;
    TMap<FIntPoint,FTownFurnishing> Known;
    double NextCuriosity=0;
    bool bSettled=false;

    TArray<ATownNPCCharacter*> Residents() const;
    UTownDecorationSubsystem& Decoration() const;
    double Now() const;
    double Soon(float Min,float Max);

    void Step(ATownNPCCharacter& Resident);
    void Decide(ATownNPCCharacter& Resident,bool bInstant);
    void Reach(ATownNPCCharacter& Resident);
    bool Choose(const ATownNPCCharacter& Resident,ETownErrand Errand,FPlanStop& Stop);
    bool ChooseSeat(const ATownNPCCharacter& Resident,bool bNap,FPlanStop& Stop);
    bool ChooseSight(const ATownNPCCharacter& Resident,FName Only,FPlanStop& Stop);
    bool Beside(const ATownNPCCharacter& Resident,const FTownFurnishing& Piece,FPlanStop& Stop) const;
    bool Visit(ATownNPCCharacter& Resident,ETownErrand Errand,const FPlanStop& Stop,bool bCurious,bool bInstant);

    bool Rest(ATownNPCCharacter& Resident,FName Address,const FTownFurnishing& Piece,int32 Seat,bool bSleep);
    void RestOnGround(ATownNPCCharacter& Resident,bool bSleep);
    void Hold(ATownNPCCharacter& Resident,const FVector& Location,const FRotator& Facing);
    void GetUp(ATownNPCCharacter& Resident,const FVector& Ground);
    // Up the doorstep while the door opens. False once they are in.
    bool GoToDoor(ATownNPCCharacter& Resident);
    void GoIndoors(ATownNPCCharacter& Resident);
    void Welcome(ATownNPCCharacter& Resident);
    void TurnIn(ATownNPCCharacter& Resident);
    // At home with a guest: walks over to a seat, to something worth looking at, to the guest, or just about.
    void Potter(ATownNPCCharacter& Resident);
    void WalkAtHome(ATownNPCCharacter& Resident);
    void SettleAtHome(ATownNPCCharacter& Resident);
    void Watch(ATownNPCCharacter& Resident,float Seconds) const;
    // Whoever visits this resident and stands closest, or nobody.
    const AActor* GuestOf(const ATownNPCCharacter& Resident) const;
    void FaceTo(ATownNPCCharacter& Resident,const FVector& Point) const;
    FVector StandingSpot(const ATownNPCCharacter& Resident) const;

    void OnPhase(int32 Day,ETownPhase Phase);
    void OnSkipped(double Seconds);
    void OnLayout();
    void OnOccupied(FName Address);
    void OnEmptied(FName Address);
};
