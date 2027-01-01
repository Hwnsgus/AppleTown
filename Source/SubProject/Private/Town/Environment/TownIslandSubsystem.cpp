#include "Town/Environment/TownIslandSubsystem.h"
#include "Misc/Crc.h"

bool UTownIslandSubsystem::Restore(int32 Seed)
{
    if (!IsValidSeed(Seed)) return false;
    Value=Seed;
    return true;
}

FRandomStream UTownIslandSubsystem::Stream(int32 Seed,const TCHAR* Purpose,int32 Day)
{
    return FRandomStream(int32(HashCombineFast(HashCombineFast(uint32(Seed),FCrc::StrCrc32(Purpose)),uint32(Day))));
}
