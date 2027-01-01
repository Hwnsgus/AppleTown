#include "Town/Save/TownSaveClaims.h"
#include "HAL/CriticalSection.h"
#include "Misc/Paths.h"
#include "Misc/SecureHash.h"

namespace
{
// A Windows mutex lets its own process in again, so several windows of the editor need a list as well.
TSet<FString>& Held()
{
    static TSet<FString> Claimed;
    return Claimed;
}
}

FString UTownSaveClaims::Claim(const FString& Slot)
{
    if (Slot.IsEmpty()) return {};
    if (const auto* Known=Names.Find(Slot)) return *Known;
    for (int32 Try=1;Try<=16;++Try)
    {
        const FString Name=Try==1 ? Slot : FString::Printf(TEXT("%s_%d"),*Slot,Try);
        const FString Path=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("SaveGames")/Name).ToLower();
        const FString Key=TEXT("TownSave-")+FMD5::HashBytes(reinterpret_cast<const uint8*>(*Path),Path.Len()*sizeof(TCHAR));
        if (Held().Contains(Key)) continue;
        auto Lock=MakeShared<FSystemWideCriticalSection>(Key);
        if (!Lock->IsValid()) continue;
        Held().Add(Key);
        Locks.Emplace(Key,Lock);
        return Names.Add(Slot,Name);
    }
    return {};
}

void UTownSaveClaims::Deinitialize()
{
    for (const auto& Lock : Locks) Held().Remove(Lock.Key);
    Locks.Reset();
    Names.Reset();
    Super::Deinitialize();
}
