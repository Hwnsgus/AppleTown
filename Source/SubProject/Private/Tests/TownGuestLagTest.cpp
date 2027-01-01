#include "TownGuestFinds.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
#include "Core/GAS/TownFieldAbility.h"
#include "Core/GAS/TownRunAbility.h"
#include "Core/Interaction/TownFieldTools.h"
#include "Core/Interaction/TownGuestSubsystem.h"
#include "NPC/Schedule/TownRoutineSubsystem.h"
#include "NPC/TownNeighborSubsystem.h"
#include "Town/Harvest/TownDigSubsystem.h"
#include "Town/Harvest/TownField.h"
#include "Town/Harvest/TownForageSubsystem.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTownGuestLagTest,"SubProject.Multiplayer.LagPIE",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FTownGuestLagTest::RunTest(const FString& Parameters)
{
    using namespace TownVisitTest;
    AddExpectedError(TEXT("BroadcastNetworkFailure"),EAutomationExpectedErrorFlags::Contains,0);
    const auto Party=OpenWindows(this,2);
    if (!Party) return false;
    auto& P=*Party;
    struct FScene
    {
        TWeakObjectPtr<ATownNPCCharacter> Friend;
        FName Item;
        FVector Place=FVector::ZeroVector;
        int32 Sent=0;
        int32 Total=0;
        int32 Before=0;
        double Walk=0;
        bool bOpened=false;
        bool bLate=false;
        int32 Dust=0;
    };
    const auto Scene=MakeShared<FScene>();
    auto& S=*Scene;
    const auto Step=[this](const TCHAR* Name,TFunction<bool()> Do){ ADD_LATENT_AUTOMATION_COMMAND(FTownGuestStep(this,Name,0.,MoveTemp(Do))); };
    // Long enough for a question and its answer.
    const auto Settle=[&]
    {
        Step(TEXT("Settled"),[Party,&P]{ P.Since=FPlatformTime::Seconds(); return true; });
        Step(TEXT("Standing"),[Party,&P]{ return FPlatformTime::Seconds()-P.Since>1.; });
    };
    const auto Actions=[&P](int32 Who){ return P[Who].Get<UTownInteractionSubsystem>(); };
    const auto Has=[&P](int32 Who,FGameplayTag Tag){ return P[Who].Player()->GetAbilitySystemComponent()->HasMatchingGameplayTag(Tag); };
    const auto Passed=[&P](double Seconds){ return FPlatformTime::Seconds()-P.Since>Seconds; };
    Step(TEXT("A guest"),[this,Party,&P]
    {
        if (FPlatformTime::Seconds()-P.Since<1.) return false;
        Slow(P[0],200);
        return TestTrue(TEXT("On the way"),Visit(P,1));
    });
    Step(TEXT("In the first moments of the island"),[this,Party,&P]
    {
        // What the guest hears of the host's time is always a little old, which would be before the beginning here.
        P[0].Get<UTownClockSubsystem>()->Restore(0.,FDateTime(2026,10,5));
        if (!P[1].Session()->Notice().IsEmpty()) { AddError(TEXT("The guest was sent home: ")+P[1].Session()->Notice().ToString()); return true; }
        return P[1].Away() && See(P[0],P[1]) && See(P[1],P[0]);
    });
    Step(TEXT("A quiet afternoon"),[this,Party,Scene,&P,&S]
    {
        Slow(P[1],200);
        auto& Host=P[0];
        Host.Get<UTownClockSubsystem>()->Restore(6000.,FDateTime(2026,10,5));
        Host.Get<UTownRoutineSubsystem>()->Start();
        for (auto* Resident : Host.Get<UTownNeighborSubsystem>()->Residents())
            if (!Resident->Routine->IsInside()) Resident->Routine->Arrive(ETownStance::Idle,1e9,NAME_None);
        Host.Get<UTownForageSubsystem>()->Start();
        Host.Get<UTownDigSubsystem>()->Restore({TownField::Today(Host.World())});
        return true;
    });
    Settle();

    // Walks away before the answer.
    Step(TEXT("Beside a resident"),[this,Party,Scene,&P,&S]
    {
        for (auto* Resident : P[0].Get<UTownNeighborSubsystem>()->Residents())
            if (!S.Friend.IsValid() && !Resident->Routine->IsInside() &&
                Stand(P,1,ETownAction::Talk,[&](const AActor& Owner){ return Owner.GetName()==Resident->GetName(); })) S.Friend=Resident;
        return TestTrue(TEXT("Somebody to talk to"),S.Friend.IsValid());
    });
    Settle();
    Step(TEXT("Speaks up"),[Party,Scene,Actions,&P,&S]{ S.Sent=Actions(1)->Messages(); Tap(P[1],EKeys::F); return true; });
    Step(TEXT("And walks on"),[this,Party,Scene,Actions,&P,&S]
    {
        if (Actions(1)->Messages()==S.Sent) return false;
        TestNull(TEXT("No answer yet"),Actions(1)->ActivePoint(P[1].Player()));
        Press(P[1],EKeys::S,true);
        P.Since=FPlatformTime::Seconds();
        return true;
    });
    Step(TEXT("Nothing opens behind them"),[this,Party,Scene,Actions,Has,Passed,&P,&S]
    {
        S.bOpened|=Actions(1)->ActivePoint(P[1].Player())!=nullptr || Has(1,TownTags::Talking);
        // Only a few steps, and standing still again when the answer comes.
        if (Passed(.2)) Press(P[1],EKeys::S,false);
        if (!Passed(2.)) return false;
        TestFalse(TEXT("No late conversation"),S.bOpened);
        TestTrue(TEXT("Nobody is kept"),!Actions(0)->ActivePoint(See(P[0],P[1])) && !S.Friend->GetAbilitySystemComponent()->HasMatchingGameplayTag(TownTags::Talking));
        TestEqual(TEXT("Asked once, stopped once"),Actions(1)->Messages()-S.Sent,2);
        return true;
    });

    // Runs out of a talk, and away from the water.
    for (const ETownAction What : {ETownAction::Talk,ETownAction::Fish})
    {
        Step(TEXT("Beside it again"),[this,Party,Scene,Actions,What,&P,&S]
        {
            if (What==ETownAction::Fish) Actions(1)->ToggleTool(P[1].Player(),0);
            return TestNotNull(TEXT("A place"),Stand(P,1,What,[&](const AActor& Owner){ return What==ETownAction::Fish || Owner.GetName()==S.Friend->GetName(); }));
        });
        Settle();
        Step(TEXT("Begins"),[Party,Scene,Actions,&P,&S]
        {
            if (P[1].PC()->IsInputKeyDown(EKeys::F)) return false;
            S.Sent=Actions(1)->Messages();
            Tap(P[1],EKeys::F);
            return true;
        });
        Step(TEXT("In the middle of it"),[this,Party,Actions,Has,What,&P]
        {
            if (P[1].PC()->IsInputKeyDown(EKeys::F) || !Actions(1)->ActivePoint(P[1].Player())) return false;
            TestTrue(TEXT("Shown"),Has(1,What==ETownAction::Talk ? TownTags::Talking : TownTags::Preparing));
            Press(P[1],EKeys::LeftShift,true);
            Press(P[1],EKeys::S,true);
            P.Since=FPlatformTime::Seconds();
            return true;
        });
        Step(TEXT("Runs at once"),[this,Party,Has,Passed,&P]
        {
            if (!Has(1,TownTags::Running)) return Passed(.15) && TestTrue(TEXT("Before the host has even heard"),false);
            return true;
        });
        Step(TEXT("And keeps running"),[this,Party,Scene,Actions,Has,Passed,&P,&S]
        {
            if (!Passed(.9)) { if (Passed(.05) && !Has(1,TownTags::Running)) S.bOpened=true; return false; }
            Press(P[1],EKeys::S,false);
            Press(P[1],EKeys::LeftShift,false);
            if (!Passed(2.)) return false;
            TestFalse(TEXT("Never held back"),S.bOpened);
            TestTrue(TEXT("Over on both sides"),!Actions(1)->ActivePoint(P[1].Player()) && !Actions(0)->ActivePoint(See(P[0],P[1])));
            TestEqual(TEXT("Asked once, stopped once"),Actions(1)->Messages()-S.Sent,2);
            return true;
        });
    }

    // Changes their mind about digging before the host has answered, first for the bag, then for a walk.
    for (const bool bBag : {true,false})
    {
        Step(TEXT("Beside a mark"),[this,Party,Scene,Actions,bBag,&P,&S]
        {
            auto* User=P[1].Player();
            bool bThere=false;
            for (const auto& Site : P[1].Get<UTownDigSubsystem>()->Sites())
            {
                const FVector Center=P[1].Get<UTownDecorationSubsystem>()->IslandGrid()->CellCenter(Site.Key);
                if (!bThere && P[1].Get<UTownDecorationSubsystem>()->FreeSoil(Site.Key))
                    bThere=User->TeleportTo(FVector(Center.X+70,Center.Y,User->GetActorLocation().Z),FRotator::ZeroRotator,false,false);
            }
            Follow(P,1);
            S.bLate=false;
            S.Dust=0;
            if (bBag) Actions(1)->OnToolSwung.AddLambda([Scene](ATownCharacterBase*){ ++Scene->Dust; });
            return TestTrue(TEXT("A magnifying glass"),bThere && (!bBag || Actions(1)->ToggleTool(User,2)));
        });
        Settle();
        Step(TEXT("Starts to dig"),[Party,Scene,Actions,&P,&S]
        {
            // Away from the mark. The run before this has turned them towards it.
            P[1].Player()->SetActorRotation(FRotator::ZeroRotator);
            S.Sent=Actions(1)->Messages();
            Tap(P[1],EKeys::E);
            return true;
        });
        Step(TEXT("And does something else"),[this,Party,Scene,Actions,Has,bBag,&P,&S]
        {
            if (Actions(1)->Messages()==S.Sent) return false;
            TestFalse(TEXT("No answer yet"),Has(1,TownTags::UsingTool));
            Press(P[1],bBag ? EKeys::I : EKeys::S,true);
            P.Since=FPlatformTime::Seconds();
            return true;
        });
        Step(TEXT("Nothing is dug"),[this,Party,Scene,Actions,Has,Passed,bBag,&P,&S]
        {
            // The host had already begun when it heard of the change. None of that may show here.
            const bool bUsing=Has(1,TownTags::UsingTool),bFound=Said(P[1]).Contains(TEXT("발견"));
            const double Yaw=P[1].Player()->GetActorRotation().Yaw;
            if (!S.bLate && (bUsing || bFound || (bBag && FMath::Abs(Yaw)>5.)))
            {
                S.bLate=true;
                AddInfo(FString::Printf(TEXT("After %.2f s: tool %d, find %d, turned to %.0f"),FPlatformTime::Seconds()-P.Since,bUsing,bFound,Yaw));
            }
            if (Passed(.7)) Press(P[1],bBag ? EKeys::I : EKeys::S,false);
            if (!Passed(2.6)) return false;
            TestFalse(TEXT("No late digging"),S.bLate);
            TestEqual(TEXT("No dust"),S.Dust,0);
            TestTrue(TEXT("Still buried"),P[0].Get<UTownDigSubsystem>()->Snapshot().Taken.IsEmpty() && P[1].PC()->bBagOpen==bBag);
            TestTrue(TEXT("Hands free"),!Has(1,TownTags::UsingTool) && !See(P[0],P[1])->GetAbilitySystemComponent()->HasMatchingGameplayTag(TownTags::UsingTool));
            TestEqual(TEXT("Swung once, stopped once"),Actions(1)->Messages()-S.Sent,2);
            if (bBag) P[1].PC()->ToggleBag();
            return true;
        });
    }

    // The host closes with something on its way. First it arrives, although a part of everything is lost. Then nothing gets through.
    for (const bool bLost : {false,true})
    {
        if (bLost)
        {
            Step(TEXT("Open again"),[this,Party,&P]
            {
                P[0].Session()->Open(17777);
                P.Address=FString::Printf(TEXT("127.0.0.1:%d"),P[0].Session()->Port());
                return TestTrue(TEXT("On the way"),P[0].Session()->IsOpen() && Visit(P,1));
            });
            Step(TEXT("Back again"),[Party,&P]{ return P[1].Away() && See(P[0],P[1]); });
            Settle();
        }
        Step(TEXT("Beside a find"),[this,Party,Scene,bLost,&P,&S]
        {
            Slow(P[0],150,bLost ? 0 : 15);
            Slow(P[1],150,bLost ? 0 : 15);
            return TestTrue(TEXT("A find"),Gather(P,{1},S.Item,S.Place));
        });
        Settle();
        Step(TEXT("Takes it"),[Party,Scene,bLost,&P,&S]
        {
            if (P[1].PC()->IsInputKeyDown(EKeys::F)) return false;
            S.Total=Everywhere(P,S.Item);
            S.Before=Held(P[1],S.Item);
            // The question still gets through. The answer does not.
            if (bLost) Slow(P[0],0,100);
            Tap(P[1],EKeys::F);
            return true;
        });
        Step(TEXT("The host closes"),[this,Party,Scene,&P,&S]
        {
            if (!P[0].Get<UTownGuestSubsystem>()->Underway()) return false;
            P[0].Session()->Close();
            TestTrue(TEXT("Not before it has arrived"),P[0].Session()->IsOpen() && Held(P[1],S.Item)==S.Before);
            P.Since=FPlatformTime::Seconds();
            return true;
        });
        Step(TEXT("Closed"),[this,Party,bLost,Passed,&P]
        {
            if (P[0].Session()->IsOpen()) return false;
            TestTrue(TEXT("Soon"),!Passed(2.5) && (!bLost || Passed(1.8)));
            // Nobody has told this guest. It would wait a minute for the host.
            if (bLost) P[1].Session()->Leave();
            return true;
        });
        Step(TEXT("At home"),[Party,&P]{ return P[1].AtHome(); });
        Settle();
        Settle();
        Step(TEXT("In one place"),[this,Party,Scene,bLost,&P,&S]
        {
            TestEqual(TEXT("None lost, none made"),Everywhere(P,S.Item),S.Total);
            TestEqual(TEXT("With the guest, or back on the ground"),Held(P[1],S.Item),S.Before+(bLost ? 0 : 1));
            return true;
        });
    }
    CloseWindows(this,Party);
    return true;
}
#endif
