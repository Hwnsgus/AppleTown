#pragma once

#include "Engine/EngineBaseTypes.h"
#include "Engine/TimerHandle.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "TownSessionSubsystem.generated.h"

class UNetDriver;

// The only place that opens, joins and leaves connections. Another way to find friends replaces just this.
// For development: the console commands Town.Open [port], Town.Join <address[:port]>, Town.Leave and Town.Close.
UCLASS()
class SUBPROJECT_API UTownSessionSubsystem : public UGameInstanceSubsystem
{
    GENERATED_BODY()
public:
    // The host included.
    static constexpr int32 MaxPeople = 4;
    static constexpr int32 DefaultPort = 7777;

    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    virtual void Deinitialize() override;

    // Lets friends onto the island that is being played right now.
    bool Open(int32 Number=DefaultPort);
    // Sends the guests home and keeps playing. Waits a moment while something is still being handed over.
    void Close();
    bool Join(const FString& Address);
    // Goes back to our own island. The reason is shown there.
    void Leave(const FText& Reason=FText::GetEmpty());

    bool IsOpen() const;
    // The port in use. Another one than asked for when that was taken.
    int32 Port() const;
    const FText& Notice() const { return Pending; }
    // What happened to the last connection, once.
    FText TakeNotice();

private:
    FTimerHandle Closing;
    double CloseBy = 0;
    void Finish();
    FTimerHandle Leaving;
    double LeaveBy = 0;
    void Part();
    FText Pending;
    bool IsKnocking(const UNetDriver* Driver) const;
    void OnNetworkFailure(UWorld* World,UNetDriver* Driver,ENetworkFailure::Type Type,const FString& Error);
    void OnTravelFailure(UWorld* World,ETravelFailure::Type Type,const FString& Error);
};
