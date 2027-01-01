#include "Town/Session/TownSteamNetDriver.h"

namespace TownSteam
{
// Looks like an address to the engine. Nobody ever looks it up.
const TCHAR* const StandIn=TEXT("friend.town");
FString Destination;
}

FString UTownSteamNetDriver::Hide(const FString& Address)
{
    TownSteam::Destination=Address;
    return TownSteam::StandIn;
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

FString UTownSteamConnection::LowLevelGetRemoteAddress(bool bAppendPort) { return TownSteam::StandIn; }
FString UTownSteamConnection::LowLevelDescribe() { return TownSteam::StandIn; }
FString UTownSteamConnection::RemoteAddressToString() { return TownSteam::StandIn; }
