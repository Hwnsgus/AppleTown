#include "Town/Session/TownLogGuard.h"
#include "HAL/PlatformOutputDevices.h"
#include "Misc/OutputDeviceRedirector.h"

namespace TownLog
{
TUniquePtr<FTownLogGuard> Guard;

// Lines that may name an account in words. Real errors of the plugins do not.
bool IsPrivate(ELogVerbosity::Type Verbosity,const FName& Category)
{
    const TStringBuilder<64> Name(InPlace,Category);
    const FStringView View=Name.ToView();
    if (View==TEXT("LogSteamSocketsAPI")) return true;
    return (Verbosity & ELogVerbosity::VerbosityMask)>ELogVerbosity::Error &&
        (View.StartsWith(TEXT("LogOnline")) || View.StartsWith(TEXT("LogSteam")) || View==TEXT("LogSockets"));
}

// The three ways an account number is written. The digits after the beginning go as well.
FString WithoutNumbers(const TCHAR* Line)
{
    FString Text(Line);
    for (const TCHAR* Start : {TEXT("7656119"),TEXT("0x1100001"),TEXT("U:1:")})
    {
        for (int32 At=Text.Find(Start);At!=INDEX_NONE;At=Text.Find(Start,ESearchCase::IgnoreCase,ESearchDir::FromStart,At))
        {
            int32 End=At+FCString::Strlen(Start);
            while (End<Text.Len() && FChar::IsHexDigit(Text[End])) ++End;
            Text=Text.Left(At)+TEXT("friend")+Text.Mid(End);
        }
    }
    return Text;
}
}

void FTownLogGuard::Install()
{
#if !NO_LOGGING
    auto* File=FPlatformOutputDevices::GetLog();
    if (GIsEditor || TownLog::Guard || !File || !GLog || !GLog->IsRedirectingTo(File)) return;
    TownLog::Guard=MakeUnique<FTownLogGuard>(*File);
    // Lines still on their way belong to the file as they are.
    GLog->FlushThreadedLogs();
    GLog->RemoveOutputDevice(File);
    GLog->AddOutputDevice(TownLog::Guard.Get());
#endif
}

void FTownLogGuard::Remove()
{
    if (!TownLog::Guard) return;
    GLog->FlushThreadedLogs();
    GLog->RemoveOutputDevice(TownLog::Guard.Get());
    GLog->AddOutputDevice(&TownLog::Guard->Log);
    TownLog::Guard.Reset();
}

void FTownLogGuard::Serialize(const TCHAR* Line,ELogVerbosity::Type Verbosity,const FName& Category,const double Time)
{
    if (!TownLog::IsPrivate(Verbosity,Category)) Log.Serialize(*TownLog::WithoutNumbers(Line),Verbosity,Category,Time);
}
