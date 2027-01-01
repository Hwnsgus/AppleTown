#include "Town/Session/TownFriendLine.h"
#include "Town/Session/TownOneRoom.h"
#include "Interfaces/OnlineExternalUIInterface.h"
#include "Interfaces/OnlineIdentityInterface.h"
#include "Interfaces/OnlineSessionInterface.h"
#include "Online/OnlineSessionNames.h"
#include "OnlineSessionSettings.h"
#include "OnlineSubsystem.h"
#include "Town/Session/TownSteamNetDriver.h"

namespace TownSteam
{
const FName GameKey(TEXT("TOWNGAME"));
const FName VersionKey(TEXT("TOWNVERSION"));
const FName DoorKey(TEXT("TOWNKEY"));

// Talks to Steam through the engine's own plugin. Nobody's Steam name or number is kept, shown or logged here.
class FLine final : public ITownFriendLine
{
public:
    explicit FLine(IOnlineSubsystem& Steam) : Sessions(Steam.GetSessionInterface()),Identity(Steam.GetIdentityInterface()),Windows(Steam.GetExternalUIInterface())
    {
        Made=Sessions->AddOnCreateSessionCompleteDelegate_Handle(FOnCreateSessionCompleteDelegate::CreateRaw(this,&FLine::HearMade));
        Joined=Sessions->AddOnJoinSessionCompleteDelegate_Handle(FOnJoinSessionCompleteDelegate::CreateRaw(this,&FLine::HearJoined));
        Left=Sessions->AddOnDestroySessionCompleteDelegate_Handle(FOnDestroySessionCompleteDelegate::CreateRaw(this,&FLine::HearLeft));
        Accepted=Sessions->AddOnSessionUserInviteAcceptedDelegate_Handle(FOnSessionUserInviteAcceptedDelegate::CreateRaw(this,&FLine::HearAccepted));
        if (Windows) Window=Windows->AddOnExternalUIChangeDelegate_Handle(FOnExternalUIChangeDelegate::CreateLambda([this](bool bOpening)
        {
            UE_LOG(LogTemp,Display,TEXT("Steam window open: %d"),bOpening);
            if (bOpening && OnWindow) OnWindow();
        }));
    }

    virtual ~FLine() override
    {
        FLine::Depart();
        Sessions->ClearOnCreateSessionCompleteDelegate_Handle(Made);
        Sessions->ClearOnJoinSessionCompleteDelegate_Handle(Joined);
        Sessions->ClearOnDestroySessionCompleteDelegate_Handle(Left);
        Sessions->ClearOnSessionUserInviteAcceptedDelegate_Handle(Accepted);
        if (Windows) Windows->ClearOnExternalUIChangeDelegate_Handle(Window);
    }

    virtual bool IsReady() const override { return Identity && Identity->GetLoginStatus(0)==ELoginStatus::LoggedIn; }
    virtual const TCHAR* Driver() const override { return TEXT("/Script/SubProject.TownSteamNetDriver"); }

    virtual void MakeRoom(const FTownRoomSign& Sign,int32 People) override
    {
        FOnlineSessionSettings Room;
        Room.NumPublicConnections=People;
        // Together these make a lobby that friends and invited people can join, and that no search ever returns.
        Room.bShouldAdvertise=true;
        Room.bAllowJoinViaPresence=true;
        Room.bAllowJoinViaPresenceFriendsOnly=true;
        Room.bAllowInvites=true;
        Room.bAllowJoinInProgress=true;
        Room.bUsesPresence=true;
        Room.bUseLobbiesIfAvailable=true;
        Room.Set(GameKey,Sign.Game,EOnlineDataAdvertisementType::ViaOnlineService);
        Room.Set(VersionKey,Sign.Version,EOnlineDataAdvertisementType::ViaOnlineService);
        Room.Set(DoorKey,Sign.Key,EOnlineDataAdvertisementType::ViaOnlineService);
        Turn.Begin([this,Room]{ Sessions->CreateSession(0,NAME_GameSession,Room); });
    }

    virtual bool AskFriends() override { return Windows && Windows->ShowInviteUI(0,NAME_GameSession); }

    virtual void Follow() override
    {
        if (!Invitation.IsValid()) { if (OnWay) OnWay(FString()); return; }
        Turn.Begin([this,Room=MoveTemp(Invitation)]{ Sessions->JoinSession(0,NAME_GameSession,Room); });
        Invitation=FOnlineSessionSearchResult();
    }

    virtual void Depart() override { Turn.Depart(); }

private:
    IOnlineSessionPtr Sessions;
    IOnlineIdentityPtr Identity;
    IOnlineExternalUIPtr Windows;
    FDelegateHandle Made,Joined,Left,Accepted,Window;
    FOnlineSessionSearchResult Invitation;
    FTownOneRoom Turn{[this]{ return Sessions->GetNamedSession(NAME_GameSession)!=nullptr; },[this]{ Sessions->DestroySession(NAME_GameSession); }};

    void HearMade(FName Name,bool bMade)
    {
        if (Name!=NAME_GameSession) return;
        UE_LOG(LogTemp,Display,TEXT("Steam room made: %d"),bMade);
        if (Turn.Answer() && OnRoom) OnRoom(bMade);
    }

    void HearJoined(FName Name,EOnJoinSessionCompleteResult::Type Result)
    {
        if (Name!=NAME_GameSession) return;
        UE_LOG(LogTemp,Display,TEXT("Steam room entered: %s"),LexToString(Result));
        if (!Turn.Answer()) return;
        FString Address;
        if (Result!=EOnJoinSessionCompleteResult::Success || !Sessions->GetResolvedConnectString(NAME_GameSession,Address)) Address.Reset();
        // The address is the host's Steam number. The driver keeps it, and everybody else, the log included, gets a stand-in.
        if (OnWay) OnWay(Address.IsEmpty() ? FString() : UTownSteamNetDriver::Hide(Address));
    }

    void HearLeft(FName Name,bool bLeft)
    {
        UE_LOG(LogTemp,Display,TEXT("Steam room left: %d"),bLeft);
        if (Name==NAME_GameSession) Turn.Gone();
    }

    void HearAccepted(bool bFound,int32,FUniqueNetIdPtr,const FOnlineSessionSearchResult& Room)
    {
        FTownRoomSign Sign;
        const auto& Settings=Room.Session.SessionSettings;
        const bool bOurs=bFound && Room.IsValid() && Settings.Get(GameKey,Sign.Game) && Settings.Get(VersionKey,Sign.Version) && Settings.Get(DoorKey,Sign.Key);
        UE_LOG(LogTemp,Display,TEXT("Steam invitation accepted. Found: %d, this game: %d"),bFound,bOurs);
        Invitation=bOurs ? Room : FOnlineSessionSearchResult();
        if (OnInvited) OnInvited(bOurs ? &Sign : nullptr);
    }
};
}

TUniquePtr<ITownFriendLine> MakeTownSteamLine()
{
    // The editor belongs to whoever is working in it.
    if (GIsEditor || IsRunningCommandlet()) return nullptr;
    auto* Steam=IOnlineSubsystem::Get(STEAM_SUBSYSTEM);
    return Steam && Steam->GetSessionInterface() ? MakeUnique<TownSteam::FLine>(*Steam) : nullptr;
}
