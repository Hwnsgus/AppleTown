#include "TownVisitParty.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
#include "NPC/Schedule/TownRoutineSubsystem.h"
#include "NPC/TownNeighborSubsystem.h"
#include "Object/Furniture/TownFurniture.h"
#include "Town/Decoration/TownResidentInteriors.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTownHomeGuestTest,"SubProject.Multiplayer.InteriorGuestPIE",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FTownHomeGuestTest::RunTest(const FString& Parameters)
{
    using namespace TownVisitTest;
    const auto Party=OpenWindows(this,2);
    if (!Party) return false;
    auto& P=*Party;
    const FName Home(TEXT("Miso"));
    const FTownFurnishing Lamp{TownItems::Lamp,{0,0}};
    const auto Step=[this](const TCHAR* Name,TFunction<bool()> Do)
    {
        ADD_LATENT_AUTOMATION_COMMAND(FTownGuestStep(this,Name,0.,MoveTemp(Do)));
    };
    Step(TEXT("Join a furnished island"),[this,Party,&P,Home,Lamp]
    {
        if (FPlatformTime::Seconds()-P.Since<1.) return false;
        auto* Layout=P[0].Get<UTownDecorationSubsystem>();
        auto Island=Layout->Snapshot();
        Island.Rooms.Add(Home,{{8,8},{Lamp},true});
        TestTrue(TEXT("Host added a lamp"),Layout->Restore(Island));
        return TestTrue(TEXT("Join"),Visit(P,1));
    });
    Step(TEXT("At Miso's door"),[this,Party,&P,Home]
    {
        if (!P[1].Away() || !See(P[0],P[1])) return false;
        P[0].Get<UTownClockSubsystem>()->Restore(1300.,FDateTime(2026,10,5));
        auto* Routines=P[0].Get<UTownRoutineSubsystem>();
        Routines->Start();
        auto* Miso=P[0].Get<UTownNeighborSubsystem>()->ResidentAt(Home);
        TestTrue(TEXT("A host at home"),Miso && Routines->Send(*Miso,ETownErrand::Home,true));
        P.Since=FPlatformTime::Seconds();
        return TestNotNull(TEXT("Door"),Stand(P,1,ETownAction::Door,[Home](const AActor& Owner)
        {
            const auto* Door=Cast<ATownDoor>(&Owner);
            return Door && !Door->bExit && Door->Address==Home;
        }));
    });
    Step(TEXT("Enter"),[Party,&P]
    {
        if (FPlatformTime::Seconds()-P.Since<.6) return false;
        Tap(P[1],EKeys::F);
        return true;
    });
    Step(TEXT("The same room on both computers"),[this,Party,&P,Home,Lamp]
    {
        auto* Rooms=P[1].Get<UTownRoomSubsystem>();
        if (Rooms->IsChangingRooms() || Rooms->CurrentAddress()!=Home) return false;
        const auto Expected=TownResidentInteriors::ForHome(Home);
        for (const auto& Window : P.Windows)
        {
            const auto* Grid=Window.Get<UTownRoomSubsystem>()->GridOf(Home);
            const auto* Layout=Window.Get<UTownDecorationSubsystem>();
            const auto Pieces=Layout->Pieces(Home);
            int32 Visible=0;
            for (TActorIterator<ATownFurniture> It(Window.World());It;++It)
                if (Grid && It->GetLevel()==Grid->GetLevel() && !It->IsActorBeingDestroyed()) ++Visible;
            TestTrue(TEXT("One actor per furnishing including the extra lamp"),
                Pieces.Num()==Expected.Num()+1 && Visible==Pieces.Num() && Pieces.Contains(Lamp));
            for (const auto& Piece : Expected)
                TestTrue(Piece.Item.ToString(),Pieces.Contains(Piece) && Layout->PieceActor(Home,Piece.Cell));
        }
        return true;
    });
    CloseWindows(this,Party);
    return true;
}
#endif
