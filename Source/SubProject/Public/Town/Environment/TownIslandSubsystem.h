#pragma once

#include "Subsystems/WorldSubsystem.h"
#include "TownIslandSubsystem.generated.h"

// Owns the number this island grew from. The same seed gives the same island on every machine.
// Zero is the original hand-made island, which every save from before version 11 lives on.
UCLASS()
class SUBPROJECT_API UTownIslandSubsystem : public UWorldSubsystem
{
    GENERATED_BODY()
public:
    int32 Seed() const { return Value; }
    static bool IsValidSeed(int32 Seed) { return Seed>=0; }
    bool Restore(int32 Seed);

    // Village-wide chance. The same purpose on the same day always draws the same numbers.
    FRandomStream Stream(const TCHAR* Purpose,int32 Day=0) const { return Stream(Value,Purpose,Day); }
    static FRandomStream Stream(int32 Seed,const TCHAR* Purpose,int32 Day=0);

private:
    int32 Value=0;
};
