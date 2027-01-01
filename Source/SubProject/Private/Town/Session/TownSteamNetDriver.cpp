#include "Town/Session/TownSteamNetDriver.h"
#include "EngineLogs.h"

namespace TownSteam
{
// Looks like an address to the engine. Nobody ever looks it up.
const TCHAR* const StandIn=TEXT("friend.town");
FString Destination;
int32 Quiet=0;
}

FString UTownSteamNetDriver::Hide(const FString& Address)
{
    TownSteam::Destination=Address;
    return TownSteam::StandIn;
}

void UTownSteamNetDriver::Quieten(bool bQuieter)
{
    if (bQuiet==bQuieter) return;
    bQuiet=bQuieter;
    TownSteam::Quiet+=bQuieter ? 1 : -1;
#if !NO_LOGGING
    // The plugin writes the number of everybody who knocks as an ordinary line. Real errors have none.
    LogNet.SetVerbosity(TownSteam::Quiet ? ELogVerbosity::Error : ELogVerbosity::Log);
#endif
}

bool UTownSteamNetDriver::InitBase(bool bInitAsClient,FNetworkNotify* InNotify,const FURL& URL,bool bReuseAddressAndPort,FString& Error)
{
    Quieten(true);
    return Super::InitBase(bInitAsClient,InNotify,URL,bReuseAddressAndPort,Error);
}

bool UTownSteamNetDriver::InitConnect(FNetworkNotify* InNotify,const FURL& ConnectURL,FString& Error)
{
    FString Host,Port;
    if (ConnectURL.Host!=TownSteam::StandIn || !TownSteam::Destination.Split(TEXT(":"),&Host,&Port,ESearchCase::CaseSensitive,ESearchDir::FromEnd))
    {
        Error=TEXT("No friend to visit");
        return false;
    }
    TownSteam::Destination.Reset();
    FURL Real=ConnectURL;
    Real.Host=Host;
    Real.Port=FCString::Atoi(*Port);
    const bool bStarted=Super::InitConnect(InNotify,Real,Error);
    if (ServerConnection) ServerConnection->URL.Host=TownSteam::StandIn;
    return bStarted;
}

void UTownSteamNetDriver::FinishDestroy()
{
    Quieten(false);
    Super::FinishDestroy();
}

FString UTownSteamConnection::LowLevelGetRemoteAddress(bool bAppendPort) { return TownSteam::StandIn; }
FString UTownSteamConnection::LowLevelDescribe() { return TownSteam::StandIn; }
FString UTownSteamConnection::RemoteAddressToString() { return TownSteam::StandIn; }
