#pragma once

#include "Subsystems/WorldSubsystem.h"
#include "TownVisitSubsystem.generated.h"

struct FTownIslandNews;
struct FTownFieldNews;
struct FTownHomeNews;
struct FTownDoorNews;
class ATownGameState;

// On the host, tells guests what the island looks like and what time it is.
// On a guest's computer, builds that island, follows that clock and only then hands over the guest's belongings.
UCLASS()
class SUBPROJECT_API UTownVisitSubsystem : public UWorldSubsystem
{
    GENERATED_BODY()
public:
    virtual void OnWorldBeginPlay(UWorld& World) override;
    virtual void Deinitialize() override;

    // This computer shows somebody else's island. Decided once, so a lost connection never turns it into our own.
    bool IsAway() const { return bAway; }
    bool IsArriving() const { return bAway && !bArrived; }
    // A free tile next to where the host starts.
    FVector Doorstep(const FVector& Start) const;

private:
    bool bAway = false;
    bool bArrived = false;
    bool bGaveUp = false;
    int32 Seen = 0;
    int32 SeenField = 0;
    int32 SeenHomes = 0;
    TMap<FName,int32> Sways;
    TArray<FName> Rattling;
    FTimerHandle Timer;
    void Update();
    void Publish();
    void PublishField(ATownGameState& State) const;
    void PublishHomes(ATownGameState& State) const;
    void PublishDoors(ATownGameState& State) const;
    void Follow();
    bool Furnish(const FTownIslandNews& News,const FTownHomeNews& Homes);
    void SwingDoors(const FTownDoorNews& News);
    void Grow(const FTownFieldNews& News,double HostTime);
};
