#include "TownGuestFinds.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
#include "Camera/PlayerCameraManager.h"
#include "Player/Phone/TownPhoneView.h"
#include "Town/Housing/TownPassComponent.h"

// Doors over a slow connection, where things happen between asking and going.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTownGuestDoorTest,"SubProject.Multiplayer.DoorPIE",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FTownGuestDoorTest::RunTest(const FString& Parameters)
{
    using namespace TownVisitTest;
    const auto Party=OpenWindows(this,2);
    if (!Party) return false;
    auto& P=*Party;
    const auto Step=[this](const TCHAR* Name,TFunction<bool()> Do){ ADD_LATENT_AUTOMATION_COMMAND(FTownGuestStep(this,Name,0.,MoveTemp(Do))); };
    const auto Rooms=[&P]{ return P[1].Get<UTownRoomSubsystem>(); };
    const auto Passed=[&P](double Seconds){ return FPlatformTime::Seconds()-P.Since>Seconds; };
    const auto Dark=[&P]
    {
        const auto* View=P[1].PC()->PlayerCameraManager.Get();
        return View->bEnableFading && View->FadeAmount>.95f;
    };
    const auto AtDoor=[&P](bool bOut)
    {
        return Stand(P,1,ETownAction::Door,[&](const AActor& Owner)
        {
            const auto* Door=Cast<ATownDoor>(&Owner);
            return Door && (bOut ? Door->bExit : !Door->bExit && Door->Address==TEXT("Player"));
        })!=nullptr;
    };
    Step(TEXT("A guest"),[this,Party,&P]
    {
        if (FPlatformTime::Seconds()-P.Since<1.) return false;
        Slow(P[0],200);
        return TestTrue(TEXT("On the way"),Visit(P,1));
    });
    Step(TEXT("There"),[Party,&P]{ return P[1].Away() && See(P[0],P[1]) && See(P[1],P[0]); });

    // Looks at something else while the host still has to answer. In with the bag, out with the phone.
    const auto Sent=MakeShared<int32>(0);
    for (const bool bPhone : {false,true})
    {
        Step(TEXT("At the door"),[this,Party,AtDoor,bPhone,&P]
        {
            Slow(P[1],200);
            P.Since=FPlatformTime::Seconds();
            return TestTrue(TEXT("A door"),AtDoor(bPhone));
        });
        Step(TEXT("Knocks"),[Party,Passed,Sent,&P]
        {
            if (!Passed(1.)) return false;
            *Sent=P[1].Get<UTownInteractionSubsystem>()->Messages();
            Tap(P[1],EKeys::F);
            return true;
        });
        Step(TEXT("Opens something"),[this,Party,Rooms,Sent,bPhone,&P]
        {
            if (P[1].Get<UTownInteractionSubsystem>()->Messages()==*Sent) return false;
            TestFalse(TEXT("No answer yet"),Rooms()->IsChangingRooms());
            Tap(P[1],bPhone ? EKeys::P : EKeys::I);
            return true;
        });
        Step(TEXT("It is open"),[this,Party,Rooms,bPhone,&P]
        {
            if (!(bPhone ? P[1].PC()->IsOnPhone() : P[1].PC()->bBagOpen)) return false;
            return TestFalse(TEXT("Still no answer"),Rooms()->IsChangingRooms());
        });
        Step(TEXT("Put away on the way"),[this,Party,Rooms,&P]
        {
            return Rooms()->IsChangingRooms() && TestTrue(TEXT("Nothing in the way"),!P[1].PC()->bBagOpen && !P[1].PC()->IsOnPhone());
        });
        Step(TEXT("Through"),[this,Party,Rooms,Passed,bPhone,&P]
        {
            if (Rooms()->IsChangingRooms()) { P.Since=FPlatformTime::Seconds(); return false; }
            return Passed(.5) && TestEqual(TEXT("Where they wanted to go"),Rooms()->CurrentAddress(),bPhone ? FName() : FName("Player")) &&
                TestTrue(TEXT("Nothing open"),!P[1].PC()->bBagOpen && !P[1].PC()->IsOnPhone());
        });
    }

    // One trip follows the other at once, and that one is over before its door has opened.
    Step(TEXT("At the door again"),[this,Party,AtDoor,&P]{ P.Since=FPlatformTime::Seconds(); return TestTrue(TEXT("A door"),AtDoor(false)); });
    Step(TEXT("Knocks again"),[Party,Passed,&P]
    {
        if (!Passed(1.)) return false;
        Tap(P[1],EKeys::F);
        return true;
    });
    Step(TEXT("Another trip before this one is settled"),[Party,Rooms,Dark,&P]
    {
        if (!Rooms()->IsChangingRooms() || !Dark()) return false;
        auto* Pass=P[1].Player()->FindComponentByClass<UTownPassComponent>();
        auto News=Pass->Get();
        ++News.Trip;
        News.bMoving=true;
        News.To=TEXT("Player");
        Pass->Set(News);
        P.Since=FPlatformTime::Seconds();
        return true;
    });
    Step(TEXT("Called off"),[this,Party,Rooms,Passed,&P]
    {
        if (!Passed(.1)) return false;
        auto* Pass=P[1].Player()->FindComponentByClass<UTownPassComponent>();
        auto News=Pass->Get();
        TestTrue(TEXT("On the second trip"),Rooms()->IsChangingRooms() && News.bMoving);
        News.bMoving=false;
        News.To=NAME_None;
        Pass->Set(News);
        return true;
    });
    Step(TEXT("The village is visible"),[this,Party,Rooms,Dark,Passed,&P]
    {
        if (!Passed(1.6)) return false;
        TestFalse(TEXT("Not on the way"),Rooms()->IsChangingRooms());
        TestFalse(TEXT("Not dark"),Dark());
        return true;
    });
    CloseWindows(this,Party);
    return true;
}
#endif
