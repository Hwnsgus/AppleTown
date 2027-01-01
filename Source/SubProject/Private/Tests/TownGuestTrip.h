#pragma once

#include "TownGuestFinds.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
#include "Core/Trade/TownDealSubsystem.h"
#include "NPC/Schedule/TownRoutineSubsystem.h"
#include "NPC/TownNeighborSubsystem.h"

// Guests on the host's island over a slow connection.
namespace TownVisitTest
{
inline bool Waiting(const FWindow& In) { return In.Get<UTownDealSubsystem>()->Asking()!=nullptr; }
// Through the same button as the player.
inline void Click(const FWindow& In,const TCHAR* Button,int32 Index) { In.PC()->ClickBag(FName(Button,Index+1)); }

// What everybody needs: a quiet afternoon on the host's island with every message taking 0.2 seconds each way.
struct FTrip
{
    TFunction<void(const TCHAR*,TFunction<bool()>)> Step;
    TFunction<void()> Settle;
};

inline FTrip Begin(FAutomationTestBase& Test,TSharedPtr<FParty> Party)
{
    FTrip Trip;
    Trip.Step=[&Test](const TCHAR* Name,TFunction<bool()> Do){ ADD_LATENT_AUTOMATION_COMMAND(FTownGuestStep(&Test,Name,0.,MoveTemp(Do))); };
    Trip.Settle=[Party,Step=Trip.Step]
    {
        Step(TEXT("Settled"),[Party]{ Party->Since=FPlatformTime::Seconds(); return true; });
        Step(TEXT("Standing"),[Party]{ return FPlatformTime::Seconds()-Party->Since>1.; });
    };
    Trip.Step(TEXT("Guests"),[&Test,Party]
    {
        auto& P=*Party;
        if (FPlatformTime::Seconds()-P.Since<1.) return false;
        bool bAll=true;
        for (int32 I=1;I<P.Windows.Num();++I) bAll=bAll && Visit(P,I);
        return Test.TestTrue(TEXT("On the way"),bAll);
    });
    Trip.Step(TEXT("Arriving"),[Party]
    {
        auto& P=*Party;
        for (int32 I=1;I<P.Windows.Num();++I) if (!P[I].Away() || !See(P[0],P[I]) || !See(P[I],P[0])) return false;
        return true;
    });
    Trip.Step(TEXT("A quiet afternoon"),[Party]
    {
        auto& P=*Party;
        for (const auto& Window : P.Windows)
        {
            Slow(Window,200);
            Window.Player()->Wallet->Restore(5000);
        }
        P[0].Get<UTownClockSubsystem>()->Restore(6000.,FDateTime(2026,10,5));
        P[0].Get<UTownRoutineSubsystem>()->Start();
        for (auto* Resident : P[0].Get<UTownNeighborSubsystem>()->Residents())
            P[0].Get<UTownRoutineSubsystem>()->Send(*Resident,ETownErrand::Home,true);
        return true;
    });
    Trip.Settle();
    return Trip;
}

inline bool Free(const FWindow& In) { return !In.PC()->IsInputKeyDown(EKeys::F) && !In.Get<UTownInteractionSubsystem>()->ActivePoint(In.Player()); }
}
#endif
