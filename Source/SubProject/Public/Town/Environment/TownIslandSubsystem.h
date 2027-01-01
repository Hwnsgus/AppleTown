#pragma once

#include "Subsystems/WorldSubsystem.h"
#include "Town/Environment/TownIslandPlan.h"
#include "TownIslandSubsystem.generated.h"

class ATownGrid;
class ATownRiver;

// Owns the number this island grew from and puts the village where that number says.
// The same seed gives the same island on every machine.
// Zero is the original hand-made island, which every save from before version 11 lives on.
UCLASS()
class SUBPROJECT_API UTownIslandSubsystem : public UWorldSubsystem
{
    GENERATED_BODY()
public:
    int32 Seed() const { return Value; }
    static bool IsValidSeed(int32 Seed) { return Seed>=0; }
    // Moves the village before furniture, drops and residents are put back. Refuses a seed without a walkable island.
    bool Restore(int32 Seed);
    // Chooses the seed of a brand new island. The only draw that is not repeatable, so save it right away.
    void Discover();

    const FTownIslandPlan& Plan() const { return Current; }
    // Everything on the placed level that an island arranges.
    TArray<FTownSite> Wanted();

    // Village-wide chance. The same purpose on the same day always draws the same numbers.
    FRandomStream Stream(const TCHAR* Purpose,int32 Day=0) const { return Stream(Value,Purpose,Day); }
    static FRandomStream Stream(int32 Seed,const TCHAR* Purpose,int32 Day=0);

private:
    // An actor of the level and where the map put it.
    struct FPlaced
    {
        TWeakObjectPtr<AActor> Actor;
        FTransform Home;
        FTownSite Site;
    };
    int32 Value=0;
    FTownIslandPlan Current;
    TArray<FPlaced> Village;
    // The player start and everybody who stands outside when a day begins.
    TArray<FPlaced> People;
    TWeakObjectPtr<ATownGrid> Ground;
    TWeakObjectPtr<ATownRiver> Water;

    bool Survey();
    void Arrange();
    static void Move(AActor& Actor,const FTransform& Place);
};
