#pragma once

#include "CoreMinimal.h"

// What hangs on the door of an island: whose game it is, which version, and the word that lets a friend in.
struct FTownRoomSign
{
    FString Game;
    FString Version;
    FString Key;
};

// A service that brings friends together: it keeps a room only friends can see, asks them in and follows an invitation.
// It never touches the connection. UTownSessionSubsystem is the only one who uses it, so another service replaces just this.
class ITownFriendLine
{
public:
    virtual ~ITownFriendLine() = default;

    // The service runs and somebody is signed in.
    virtual bool IsReady() const = 0;
    // The net driver whose connections this service carries.
    virtual const TCHAR* Driver() const = 0;

    // Answers with OnRoom.
    virtual void MakeRoom(const FTownRoomSign& Sign,int32 People) = 0;
    // The service's own window for choosing friends.
    virtual bool AskFriends() = 0;
    // Enters the room of the last invitation and answers with OnWay.
    virtual void Follow() = 0;
    // Gives up the room, our own or a friend's. Nothing happens without one.
    virtual void Depart() = 0;

    TFunction<void(bool bMade)> OnRoom;
    TFunction<void()> OnWindow;
    // The player accepted an invitation. Nothing when its room is gone or belongs to some other game.
    TFunction<void(const FTownRoomSign* Sign)> OnInvited;
    // Where to travel. Empty when the room could not be entered.
    TFunction<void(const FString& Address)> OnWay;
};

// Null where Steam is not running, was switched off with -nosteam, or belongs to somebody else, as in the editor.
TUniquePtr<ITownFriendLine> MakeTownSteamLine();
