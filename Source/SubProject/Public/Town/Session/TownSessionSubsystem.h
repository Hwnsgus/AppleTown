#pragma once

#include "Engine/EngineBaseTypes.h"
#include "Engine/TimerHandle.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "TownSessionSubsystem.generated.h"

class APlayerController;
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

    // The host sends one guest home, once nothing is being handed over to them any more.
    // That guest stays out until this game has been started again.
    bool SendHome(APlayerController& Guest);
    bool IsSendingHome(const APlayerController* Guest) const;
    // A random number for each player's own save. It says nothing about the person, the account or the computer.
    FString LoginOptions() const;
    bool MayEnter(const FString& Options) const;
    void Remember(const APlayerController& Guest,const FString& Options);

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
    FGuid Me;
    struct FGoing
    {
        TWeakObjectPtr<APlayerController> Guest;
        double Since = 0;
        bool bTold = false;
    };
    TArray<FGoing> Going;
    FTimerHandle Escort;
    void SeeOff();
    TMap<TWeakObjectPtr<const APlayerController>,FString> Callers;
    TSet<FString> Unwelcome;
    FText Pending;
    bool IsKnocking(const UNetDriver* Driver) const;
    void OnNetworkFailure(UWorld* World,UNetDriver* Driver,ENetworkFailure::Type Type,const FString& Error);
    void OnTravelFailure(UWorld* World,ETravelFailure::Type Type,const FString& Error);
};
