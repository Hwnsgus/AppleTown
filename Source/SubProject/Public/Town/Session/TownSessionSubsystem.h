#pragma once

#include "Containers/Ticker.h"
#include "Engine/EngineBaseTypes.h"
#include "Engine/TimerHandle.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Town/Session/TownFriendLine.h"
#include "TownSessionSubsystem.generated.h"

class APlayerController;
class UNetConnection;
class UNetDriver;

// The only place that opens, joins and leaves connections. Friends find each other through ITownFriendLine.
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
    // Opens the island for friends and shows the window for choosing them. Says so when that is not possible.
    bool CanInvite() const;
    void Invite();
    // Another way to find friends. Tests bring their own.
    void UseLine(TUniquePtr<ITownFriendLine> New);

    // Goes back to our own island. The reason is shown there.
    void Leave(const FText& Reason=FText::GetEmpty());

    // The host sends one guest home, once nothing is being handed over to them any more.
    // That guest stays out until this game has been started again.
    bool SendHome(APlayerController& Guest);
    bool IsSendingHome(const APlayerController* Guest) const;
    // A random number for each player's own save. It says nothing about the person, the account or the computer.
    FString LoginOptions() const;
    // Why this caller stays outside. Empty for somebody who is welcome.
    FString Refusal(const FString& Options) const;
    // Both games must be the same to understand each other.
    static FString Version();
    void Remember(const APlayerController& Guest,const FString& Options);

    bool IsOpen() const;
    // How many have been let in and are still loading the island.
    int32 Arriving() const;
    // Seconds after which nobody waits for them any more. Tests are in more of a hurry.
    double ArrivalLimit = 45.;
    // The port in use. Another one than asked for when that was taken.
    int32 Port() const;
    const FText& Notice() const { return Pending; }
    // What happened to the last connection, once.
    FText TakeNotice();

private:
    bool Listen(int32 Number,const TCHAR* Driver);
    bool Go(const FString& Address,const TCHAR* Driver);
    void Tell(const FText& Words) const;

    TUniquePtr<ITownFriendLine> Line;
    // Lets in only those who have seen our room. Empty while the island is open by address, or closed.
    FString OurKey;
    bool bHasRoom = false;
    FTimerHandle Patience;
    void AskFriends();
    void OnRoom(bool bMade);
    void OnInvited(const FTownRoomSign* Sign);

    // The friend's island we are on the way to.
    FString TheirKey;
    FTSTicker::FDelegateHandle Packing;
    bool SetOut();
    void OnWay(const FString& Address);
    void GiveUpRoom();
    // An invitation that came while there was no island to show anything on.
    FTSTicker::FDelegateHandle Doorbell;
    void OnArrived(UWorld* World);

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
    // When somebody was first seen waiting at the door.
    mutable TMap<TWeakObjectPtr<const UNetConnection>,double> Doorway;
    FText Pending;
    bool IsKnocking(const UNetDriver* Driver) const;
    void OnNetworkFailure(UWorld* World,UNetDriver* Driver,ENetworkFailure::Type Type,const FString& Error);
    void OnTravelFailure(UWorld* World,ETravelFailure::Type Type,const FString& Error);
};
