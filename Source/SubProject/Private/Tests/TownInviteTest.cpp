// Friends who come by invitation, with a stand-in for Steam. It answers when the test says so.
#include "TownGuestTrip.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
#include "Engine/NetDriver.h"
#include "Player/Phone/TownPhoneView.h"
#include "Town/Session/TownFriendLine.h"
#include "Town/Session/TownNameSubsystem.h"
#include "Town/Session/TownOneRoom.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTownOneRoomTest,"SubProject.Multiplayer.OneRoom",EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FTownOneRoomTest::RunTest(const FString& Parameters)
{
    // As Steam does it: a room exists from the moment it is asked for until it has been left.
    FString Room,Done;
    FTownOneRoom Turn([&]{ return !Room.IsEmpty(); },[&]{ Done+=TEXT("-")+Room+TEXT(" "); });
    const auto Enter=[&](const TCHAR* Name){ Turn.Begin([&,Name]{ Room=Name; Done+=FString(TEXT("+"))+Name+TEXT(" "); }); };
    const auto Gone=[&]{ Room.Reset(); Turn.Gone(); };
    const auto Did=[&](const TCHAR* What,const TCHAR* Expected){ TestEqual(What,Done,FString(Expected)); Done.Reset(); };
    Turn.Depart();
    Did(TEXT("Nothing to leave"),TEXT(""));
    Enter(TEXT("A"));
    TestTrue(TEXT("Wanted"),Turn.Answer());
    Enter(TEXT("B"));
    Did(TEXT("The old one first"),TEXT("+A -A "));
    Gone();
    Did(TEXT("Then the new one"),TEXT("+B "));
    // Another invitation before the answer.
    Enter(TEXT("C"));
    Did(TEXT("Not before the answer"),TEXT(""));
    TestFalse(TEXT("Nobody goes to B"),Turn.Answer());
    Did(TEXT("Left at once"),TEXT("-B "));
    Gone();
    Did(TEXT("On to C"),TEXT("+C "));
    TestTrue(TEXT("C it is"),Turn.Answer());
    Turn.Depart();
    Turn.Depart();
    Did(TEXT("Left once"),TEXT("-C "));
    // Accepted while the old one is being left, and then not wanted.
    Enter(TEXT("D"));
    Turn.Depart();
    Gone();
    Did(TEXT("Nowhere"),TEXT(""));
    // One that fails after the player has changed their mind.
    Enter(TEXT("E"));
    Enter(TEXT("F"));
    Room.Reset();
    TestFalse(TEXT("E is forgotten"),Turn.Answer());
    Did(TEXT("Straight to F"),TEXT("+E +F "));
    Turn.Depart();
    TestFalse(TEXT("F was given up"),Turn.Answer());
    Gone();
    Did(TEXT("And nothing after it"),TEXT("-F "));
    return true;
}

namespace TownInviteTest
{
using namespace TownVisitTest;

class FPretend final : public ITownFriendLine
{
public:
    bool bReady=true;
    int32 Made=0,Asked=0,Followed=0,Left=0;
    TOptional<FTownRoomSign> Room;

    virtual bool IsReady() const override { return bReady; }
    virtual const TCHAR* Driver() const override { return TEXT("/Script/OnlineSubsystemUtils.IpNetDriver"); }
    virtual void MakeRoom(const FTownRoomSign& Sign,int32 People) override { ++Made; Room=Sign; }
    virtual bool AskFriends() override { ++Asked; if (OnWindow) OnWindow(); return true; }
    virtual void Follow() override { ++Followed; }
    virtual void Depart() override { ++Left; Room.Reset(); }
};

struct FLines
{
    FPretend* Of[3]={};
    FTownRoomSign Sign;
    int32 Before=0;
};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTownInviteTest,"SubProject.Multiplayer.InvitePIE",EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FTownInviteTest::RunTest(const FString& Parameters)
{
    using namespace TownInviteTest;
    AddExpectedError(TEXT("BroadcastNetworkFailure"),EAutomationExpectedErrorFlags::Contains,0);
    const auto Party=OpenWindows(this,3);
    if (!Party) return false;
    auto& P=*Party;
    const auto Lines=MakeShared<FLines>();
    auto& L=*Lines;
    const auto Step=[this](const TCHAR* Name,TFunction<bool()> Do){ ADD_LATENT_AUTOMATION_COMMAND(FTownGuestStep(this,Name,0.,MoveTemp(Do))); };
    const auto Pause=[Party,Step](double Seconds)
    {
        Step(TEXT("A moment"),[Party]{ Party->Since=FPlatformTime::Seconds(); return true; });
        Step(TEXT("Later"),[Party,Seconds]{ return FPlatformTime::Seconds()-Party->Since>Seconds; });
    };
    const auto Hears=[Party,&P,Step](int32 Who,const TCHAR* Words){ Step(Words,[Party,&P,Who,Words]{ return P[Who].World() && P[Who].Player() && Said(P[Who]).Contains(Words); }); };
    // The reason for coming back waits for the screen to be drawn.
    const auto Reads=[this,Party,&P,Step](int32 Who,const TCHAR* Words)
    {
        Step(Words,[this,Party,&P,Who,Words]{ return P[Who].AtHome() && !P[Who].Session()->Notice().IsEmpty() && TestTrue(Words,P[Who].Session()->TakeNotice().ToString().Contains(Words)); });
    };
    const auto Invites=[this,Party,Lines,&P,&L,Step](int32 Who)
    {
        Step(TEXT("Invites"),[this,Party,Lines,&P,&L,Who]
        {
            auto* Phone=P[Who].PC()->Phone();
            if (!Phone->IsOpen()) P[Who].PC()->TogglePhone();
            TestTrue(TEXT("The app"),Phone->Apps().Contains(ETownPhoneApp::Invite));
            Click(P[Who],TEXT("PhoneApp"),int32(ETownPhoneApp::Invite));
            return TestFalse(TEXT("The phone is put away"),Phone->IsOpen());
        });
    };

    Step(TEXT("Closed"),[Party,Lines,&P,&L]
    {
        P[0].Session()->Close();
        if (P[0].Session()->IsOpen()) return false;
        P[0].Session()->UseLine(nullptr);
        return true;
    });
    Invites(0);
    Hears(0,TEXT("스팀을 먼저 켜고"));
    Step(TEXT("Everybody has a line"),[this,Party,Lines,&P,&L]
    {
        TestFalse(TEXT("Nothing opened"),P[0].Session()->IsOpen());
        for (int32 I=0;I<3;++I)
        {
            auto New=MakeUnique<FPretend>();
            L.Of[I]=New.Get();
            P[I].Session()->UseLine(MoveTemp(New));
        }
        L.Of[0]->bReady=false;
        P[0].Session()->Invite();
        TestTrue(TEXT("Nobody is signed in"),!P[0].Session()->IsOpen() && !L.Of[0]->Made);
        L.Of[0]->bReady=true;
        return true;
    });
    Invites(0);
    Step(TEXT("The room fails"),[this,Party,Lines,&P,&L]
    {
        auto& Line=*L.Of[0];
        TestTrue(TEXT("Open, and not yet asking"),P[0].Session()->IsOpen() && Line.Made==1 && !Line.Asked);
        P[0].Session()->Invite();
        TestTrue(TEXT("Asked for one room only"),Line.Made==1 && !Line.Asked);
        Line.OnRoom(false);
        return true;
    });
    Hears(0,TEXT("방을 만들지 못했어요"));
    Step(TEXT("Closed again"),[this,Party,Lines,&P,&L]{ return !P[0].Session()->IsOpen() && TestTrue(TEXT("Gave it up"),L.Of[0]->Left>0); });
    Invites(0);
    Step(TEXT("The room is there"),[this,Party,Lines,&P,&L]
    {
        auto& Line=*L.Of[0];
        if (!TestTrue(TEXT("A new room"),Line.Made==2 && Line.Room.IsSet())) return true;
        L.Sign=*Line.Room;
        TestTrue(TEXT("The sign"),L.Sign.Game==TEXT("AppleTown") && L.Sign.Version==UTownSessionSubsystem::Version() && L.Sign.Key.Len()==32);
        Line.OnRoom(true);
        TestEqual(TEXT("The window"),Line.Asked,1);
        P[0].Session()->Invite();
        TestTrue(TEXT("The window again, in the same room"),Line.Asked==2 && Line.Made==2);
        P.Address=FString::Printf(TEXT("127.0.0.1:%d"),P[0].Session()->Port());
        const auto Why=[&](const TCHAR* Visitor,const FString& Build,const FString& Door){ return P[0].Session()->Refusal(FString::Printf(TEXT("?Visitor=%s?Build=%s?Door=%s"),Visitor,*Build,*Door)); };
        TestEqual(TEXT("Welcome"),Why(TEXT("A"),L.Sign.Version,L.Sign.Key),FString());
        TestEqual(TEXT("Another version"),Why(TEXT("A"),TEXT("0.9-13-1"),L.Sign.Key),FString(TEXT("Other version")));
        TestEqual(TEXT("A wrong key"),Why(TEXT("A"),L.Sign.Version,TEXT("x")),FString(TEXT("Not welcome")));
        TestEqual(TEXT("No key"),Why(TEXT("A"),L.Sign.Version,FString()),FString(TEXT("Not welcome")));
        return TestTrue(TEXT("Somebody who only knows the address"),Visit(P,1));
    });
    Reads(1,TEXT("지금은 이 섬에 놀러 갈 수 없어요"));
    Step(TEXT("Still at home"),[this,Party,Lines,&P,&L]{ return P[1].AtHome(); });

    // Invitations that lead nowhere.
    Step(TEXT("Some other game"),[Party,Lines,&P,&L]{ L.Of[1]->OnInvited(nullptr); return true; });
    Hears(1,TEXT("이 게임의 초대가 아니에요"));
    Pause(3.);
    Step(TEXT("A game with the same number"),[Party,Lines,&P,&L]{ auto Sign=L.Sign; Sign.Game=TEXT("Spacewar"); L.Of[1]->OnInvited(&Sign); return true; });
    Hears(1,TEXT("이 게임의 초대가 아니에요"));
    Step(TEXT("An old version"),[Party,Lines,&P,&L]{ auto Sign=L.Sign; Sign.Version=TEXT("0.9-13-1"); L.Of[1]->OnInvited(&Sign); return true; });
    Hears(1,TEXT("게임 버전이 달라요"));
    Step(TEXT("The right one, without a name yet"),[this,Party,Lines,&P,&L]
    {
        TestEqual(TEXT("Nobody set out"),L.Of[1]->Followed,0);
        L.Of[1]->OnInvited(&L.Sign);
        return true;
    });
    Pause(1.5);
    Step(TEXT("Waits for the name"),[this,Party,Lines,&P,&L]
    {
        TestEqual(TEXT("Not yet"),L.Of[1]->Followed,0);
        P[2].Get<UTownNameSubsystem>()->Choose(*P[2].Player(),TEXT("보리"));
        return TestTrue(TEXT("Named"),P[1].Get<UTownNameSubsystem>()->Choose(*P[1].Player(),TEXT("토리")));
    });
    Step(TEXT("Sets out"),[Party,Lines,&P,&L]{ if (L.Of[1]->Followed!=1) return false; L.Before=L.Of[1]->Left; L.Of[1]->OnWay(FString()); return true; });
    Hears(1,TEXT("연결하지 못했어요"));
    Step(TEXT("Once more"),[this,Party,Lines,&P,&L]
    {
        TestTrue(TEXT("Left the room"),L.Of[1]->Left>L.Before);
        L.Of[1]->OnInvited(&L.Sign);
        return true;
    });
    // The engine cannot even start the trip.
    Step(TEXT("The trip fails"),[Party,Lines,&P,&L]
    {
        if (L.Of[1]->Followed!=2) return false;
        L.Before=L.Of[1]->Left;
        L.Of[1]->OnWay(TEXT("127.0.0.1:1"));
        GEngine->BroadcastTravelFailure(P[1].World(),ETravelFailure::ClientTravelFailure,TEXT("Test"));
        return true;
    });
    // It loads our own island again, and the friend's room is left there.
    Step(TEXT("Out of the room"),[Party,Lines,&P,&L]{ return L.Of[1]->Left>L.Before; });
    Reads(1,TEXT("연결하지 못했어요"));
    Step(TEXT("And again"),[this,Party,Lines,&P,&L]
    {
        L.Of[1]->OnInvited(&L.Sign);
        return true;
    });
    // A second thought while the first room has not answered: the late answer leads nowhere.
    Step(TEXT("Changes the mind"),[this,Party,Lines,&P,&L]
    {
        if (L.Of[1]->Followed!=3) return false;
        L.Of[1]->OnInvited(&L.Sign);
        L.Of[1]->OnWay(TEXT("127.0.0.1:1"));
        return TestTrue(TEXT("Stays for the other one"),P[1].AtHome() && P[1].Session()->Notice().IsEmpty());
    });
    Step(TEXT("On the way"),[Party,Lines,&P,&L]{ if (L.Of[1]->Followed!=4) return false; L.Before=L.Of[1]->Left; L.Of[1]->OnWay(P.Address); return true; });
    Step(TEXT("There"),[this,Party,Lines,&P,&L]
    {
        if (!P[1].Away() || !See(P[0],P[1])) return false;
        TestTrue(TEXT("Stays in the room"),L.Of[1]->Left==L.Before);
        return TestFalse(TEXT("Guests do not invite"),P[1].PC()->Phone()->Apps().Contains(ETownPhoneApp::Invite));
    });

    // Somebody with an open island of their own goes out. Nobody is there, so it is closed.
    Invites(2);
    Step(TEXT("Open as well"),[this,Party,Lines,&P,&L]
    {
        L.Of[2]->OnRoom(true);
        TestTrue(TEXT("Open"),P[2].Session()->IsOpen());
        L.Before=L.Of[2]->Left;
        L.Of[2]->OnInvited(&L.Sign);
        return true;
    });
    Step(TEXT("Closes and sets out"),[this,Party,Lines,&P,&L]
    {
        if (L.Of[2]->Followed!=1) return false;
        TestTrue(TEXT("Closed"),!P[2].Session()->IsOpen() && L.Of[2]->Left>L.Before);
        L.Of[2]->OnWay(P.Address);
        return true;
    });
    Step(TEXT("All together"),[Party,Lines,&P,&L]{ return P[2].Away() && See(P[0],P[2]) && See(P[1],P[2]); });
    Step(TEXT("The host is asked out"),[Party,Lines,&P,&L]{ auto Sign=L.Sign; Sign.Key=TEXT("else"); L.Of[0]->OnInvited(&Sign); return true; });
    Hears(0,TEXT("돌아간 뒤에 다시 수락해"));
    Pause(1.);
    Step(TEXT("Goes home"),[this,Party,Lines,&P,&L]
    {
        TestTrue(TEXT("Nobody was sent away"),P[0].Session()->IsOpen() && P[1].Away() && P[2].Away() && !L.Of[0]->Followed);
        L.Before=L.Of[1]->Left;
        P[1].Session()->Leave();
        return true;
    });
    Step(TEXT("Left the friend's room"),[Party,Lines,&P,&L]{ return P[1].AtHome() && L.Of[1]->Left>L.Before; });

    // From one friend straight to another.
    Invites(1);
    Step(TEXT("Another party"),[this,Party,Lines,&P,&L]
    {
        L.Of[1]->OnRoom(true);
        L.Sign=*L.Of[1]->Room;
        L.Of[2]->OnInvited(&L.Sign);
        return true;
    });
    Step(TEXT("Home first"),[this,Party,Lines,&P,&L]
    {
        if (L.Of[2]->Followed!=2) return false;
        TestTrue(TEXT("From home"),P[2].AtHome());
        L.Of[2]->OnWay(FString::Printf(TEXT("127.0.0.1:%d"),P[1].Session()->Port()));
        return true;
    });
    Step(TEXT("With the other friend"),[this,Party,Lines,&P,&L]{ return P[2].Away() && See(P[1],P[2]) && !See(P[0],P[2]); });
    Step(TEXT("Sent home"),[this,Party,Lines,&P,&L]
    {
        L.Before=L.Of[2]->Left;
        return P[1].Session()->SendHome(*See(P[1],P[2])->GetController<APlayerController>());
    });
    Step(TEXT("Home"),[Party,Lines,&P,&L]{ return P[2].AtHome() && L.Of[2]->Left>L.Before; });
    Pause(2.);
    Step(TEXT("Accepts again"),[Party,Lines,&P,&L]{ L.Of[2]->OnInvited(&L.Sign); return true; });
    Step(TEXT("Knocks"),[Party,Lines,&P,&L]
    {
        if (L.Of[2]->Followed!=3) return false;
        L.Before=L.Of[2]->Left;
        L.Of[2]->OnWay(FString::Printf(TEXT("127.0.0.1:%d"),P[1].Session()->Port()));
        return true;
    });
    Reads(2,TEXT("지금은 이 섬에 놀러 갈 수 없어요"));
    Step(TEXT("The end"),[this,Party,Lines,&P,&L]
    {
        TestTrue(TEXT("Out of the room"),L.Of[2]->Left>L.Before);
        P[0].Session()->Close();
        return true;
    });
    Step(TEXT("Closed for good"),[this,Party,Lines,&P,&L]
    {
        if (P[0].Session()->IsOpen()) return false;
        TestFalse(TEXT("No room is left"),L.Of[0]->Room.IsSet());
        // By address it is as it was.
        return TestTrue(TEXT("By address"),P[0].Session()->Open(17777) && P[0].Session()->Refusal(FString::Printf(TEXT("?Visitor=A?Build=%s"),*UTownSessionSubsystem::Version())).IsEmpty());
    });
    Invites(0);
    Hears(0,TEXT("주소로 들어오는 섬"));
    CloseWindows(this,Party);
    return true;
}
#endif
