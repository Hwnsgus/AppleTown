#pragma once

#include "SteamSocketsNetConnection.h"
#include "SteamSocketsNetDriver.h"
#include "TownSteamNetDriver.generated.h"

// The engine's connection through Steam's relays. In it, a player's address is their Steam number, and the engine writes
// addresses into errors and messages. These two put a stand-in there. What is left in the log is the work of FTownLogGuard.
UCLASS(transient, config=Engine)
class UTownSteamNetDriver : public USteamSocketsNetDriver
{
    GENERATED_BODY()
public:
    // Keeps the address for the next connection and returns what to travel to instead.
    static FString Hide(const FString& Address);

    virtual bool InitConnect(FNetworkNotify* InNotify,const FURL& ConnectURL,FString& Error) override;
};

UCLASS(transient, config=Engine)
class UTownSteamConnection : public USteamSocketsNetConnection
{
    GENERATED_BODY()
public:
    virtual FString LowLevelGetRemoteAddress(bool bAppendPort=false) override;
    virtual FString LowLevelDescribe() override;
    virtual FString RemoteAddressToString() override;
};
