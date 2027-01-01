// What friends are called, and a night that everybody sleeps through together.
#include "TownGuestTrip.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
#include "Camera/PlayerCameraManager.h"
#include "Core/Character/TownBerthComponent.h"
#include "Core/GAS/TownRestAbility.h"
#include "Engine/NetConnection.h"
#include "Town/Rest/TownRestSubsystem.h"
#include "Town/Session/TownCardComponent.h"
#include "Town/Session/TownNameSubsystem.h"
#include "Town/Session/TownVisitorSubsystem.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTownNameTest,"SubProject.Multiplayer.Names",EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FTownNameTest::RunTest(const FString& Parameters)
{
    const auto Clean=[](const FString& Name){ return UTownNameSubsystem::Clean(Name); };
    TestEqual(TEXT("Kept"),Clean(TEXT("토리 Bear 7")),FString(TEXT("토리 Bear 7")));
    TestEqual(TEXT("Spaces"),Clean(TEXT("  토 \t  리\u3000 ")),FString(TEXT("토 리")));
    TestEqual(TEXT("Line breaks"),Clean(TEXT("토리\r\n방장")),FString(TEXT("토리 방장")));
    TestEqual(TEXT("Control characters"),Clean(FString(TEXT("토"))+TCHAR(1)+TCHAR(0x1B)+TCHAR(0x7F)+TEXT("리")),FString(TEXT("토리")));
    TestEqual(TEXT("Nothing to see"),Clean(FString(TEXT(" \n"))+TCHAR(0x200B)+TCHAR(0x3164)+TCHAR(0x2800)+TCHAR(0xFEFF)),FString());
    TestEqual(TEXT("No turned around text"),Clean(FString(TEXT("토"))+TCHAR(0x202E)+TEXT("리")),FString(TEXT("토리")));
    TestEqual(TEXT("No emoji"),Clean(TEXT("토리\U0001F34E")),FString(TEXT("토리")));
    TestEqual(TEXT("No marks on letters"),Clean(FString(TEXT("토"))+TCHAR(0x180F)+TCHAR(0x17B4)+TCHAR(0x0E31)+TCHAR(0x0E49)+TCHAR(0x0650)+TCHAR(0x3099)+TEXT("리")),FString(TEXT("토리")));
    TestEqual(TEXT("Full width"),Clean(TEXT("ＡＢ")),FString(TEXT("AB")));
    TestEqual(TEXT("Cut"),Clean(TEXT("가나다라마바사아자차카타")),FString(TEXT("가나다라마바사아자차")));
    TestEqual(TEXT("Cut before a space"),Clean(TEXT("가나다라마바사아자 차카")),FString(TEXT("가나다라마바사아자")));

    // A card on its way to the host.
    const auto Send=[this](const FString& Name)
    {
        FBitWriter Out(0,true);
        bool bFine=false;
        FTownCard Card{Name};
        Card.NetSerialize(Out,nullptr,bFine);
        TestTrue(TEXT("Sent"),bFine && !Out.IsError());
        FBitReader In(Out.GetData(),Out.GetNumBits());
        FTownCard Read{TEXT("old")};
        Read.NetSerialize(In,nullptr,bFine);
        TestTrue(TEXT("Read"),bFine && !In.IsError());
        return Read.Name;
    };
    TestEqual(TEXT("The same name"),Send(TEXT("토리 Bear 7")),FString(TEXT("토리 Bear 7")));
    TestEqual(TEXT("No name"),Send(FString()),FString());
    TestEqual(TEXT("Only the beginning"),Send(FString::ChrN(5000,TEXT('가'))).Len(),FTownCard::Limit);
    // A game that sends more all the same is cut off before anything is read.
    FBitWriter Out(0,true);
    uint8 Count=200;
    Out << Count;
    for (int32 I=0;I<200;++I) { uint16 Letter='a'; Out << Letter; }
    FBitReader In(Out.GetData(),Out.GetNumBits());
    FTownCard Read;
    bool bFine=true;
    Read.NetSerialize(In,nullptr,bFine);
    TestTrue(TEXT("Refused"),!bFine && In.IsError() && Read.Name.IsEmpty());
    return true;
}

namespace TownNightTest
{
using namespace TownVisitTest;

FString Called(const FWindow& In,const FWindow& Whom) { return UTownNameSubsystem::NameOf(See(In,Whom)); }
UTownRestSubsystem* Rest(const FWindow& In) { return In.Get<UTownRestSubsystem>(); }
bool Has(const ATownCharacterBase* User,FGameplayTag Tag) { return User && User->GetAbilitySystemComponent()->HasMatchingGameplayTag(Tag); }
float Dark(const FWindow& In)
{
    const auto* Camera=In.PC()->PlayerCameraManager.Get();
    return Camera && Camera->bEnableFading ? Camera->FadeAmount : 0.f;
}

struct FNight
{
    FTownFurnishing Bed;
    TSet<int32> Told,Slept,Woken;
    double Clock=0;
    FString Last;
    int32 Sent=0,Changes=0;
    TWeakObjectPtr<AActor> Chair,Mattress;
    FVector Stood=FVector::ZeroVector;
    bool Once(TSet<int32>& Done,int32 Who,bool bNow) { if (bNow) Done.Add(Who); return Done.Contains(Who); }
};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTownGuestNightTest,"SubProject.Multiplayer.NightPIE",EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FTownGuestNightTest::RunTest(const FString& Parameters)
{
    using namespace TownNightTest;
    // A cut connection is part of it.
    AddExpectedError(TEXT("BroadcastNetworkFailure"),EAutomationExpectedErrorFlags::Contains,0);
    const auto Party=OpenWindows(this,3);
    if (!Party) return false;
    auto& P=*Party;
    const auto Night=MakeShared<FNight>();
    auto& N=*Night;
    ADD_LATENT_AUTOMATION_COMMAND(FTownGuestStep(this,TEXT("Everybody has a name"),0.,[this,Party,&P]
    {
        const TCHAR* Names[]={TEXT("토리"),TEXT(" 토리\n"),TEXT("보리")};
        for (int32 I=0;I<3;++I) TestTrue(TEXT("Chosen"),P[I].Get<UTownNameSubsystem>()->Choose(*P[I].Player(),Names[I]));
        TestFalse(TEXT("Not without a name"),P[0].Get<UTownNameSubsystem>()->Choose(*P[0].Player(),TEXT(" \n ")));
        TestEqual(TEXT("The host's own"),Called(P[0],P[0]),FString(TEXT("토리")));
        P.Since=FPlatformTime::Seconds();
        return true;
    }));
    const auto Trip=Begin(*this,Party);
    const auto& Step=Trip.Step;
    const auto Everywhere=[this,Party,&P](TArray<FString> Names)
    {
        for (const auto& In : P.Windows)
            for (int32 I=0;I<Names.Num();++I) if (See(In,P[I]) && Called(In,P[I])!=Names[I]) return false;
        return true;
    };
    Step(TEXT("The same names in every window"),[this,Party,&P,Everywhere]
    {
        if (!Everywhere({TEXT("토리"),TEXT("토리 2"),TEXT("보리")})) return false;
        TestEqual(TEXT("On the host's list"),P[0].Get<UTownVisitorSubsystem>()->List()[0].Name,FString(TEXT("토리 2")));
        // Their own save keeps what they wrote.
        TestEqual(TEXT("In the save"),P[1].Disk()->Personal.Name,FString(TEXT("토리")));
        TestEqual(TEXT("Version"),P[1].Disk()->Personal.Version,13);
        return TestTrue(TEXT("Another name"),P[1].Get<UTownNameSubsystem>()->Choose(*P[1].Player(),TEXT("하늘")));
    });
    Step(TEXT("Renamed for everybody"),[this,Party,&P,Everywhere]
    {
        if (!Everywhere({TEXT("토리"),TEXT("하늘"),TEXT("보리")})) return false;
        // A game that does not check what it sends.
        P[1].Player()->Card->ServerShow({FString(TEXT("\n\t"))+TCHAR(0x200B)});
        return true;
    });
    Step(TEXT("Nothing usable"),[Party,Everywhere]{ return Everywhere({TEXT("토리"),TEXT("손님 1"),TEXT("보리")}); });
    Step(TEXT("Far too long"),[Party,&P]{ P[1].Player()->Card->ServerShow({FString::ChrN(5000,TEXT('가'))}); return true; });
    Step(TEXT("Cut short"),[Party,Everywhere]{ return Everywhere({TEXT("토리"),FString::ChrN(10,TEXT('가')),TEXT("보리")}); });
    Step(TEXT("The host's name taken"),[Party,&P]{ P[1].Player()->Card->ServerShow({TEXT("토 리")}); return true; });
    Step(TEXT("Told apart"),[Party,Everywhere]{ return Everywhere({TEXT("토리"),TEXT("토 리 2"),TEXT("보리")}); });
    Step(TEXT("A moment"),[Party,&P]{ P.Since=FPlatformTime::Seconds(); return true; });
    Step(TEXT("Many names at once"),[Party,Night,&P,&N]
    {
        if (FPlatformTime::Seconds()-P.Since<1.3) return false;
        N.Last=Called(P[0],P[1]);
        return true;
    });
    Step(TEXT("Only a few are shown"),[this,Party,Night,&P,&N]
    {
        const FString Now=Called(P[0],P[1]);
        N.Changes+=Now!=N.Last;
        N.Last=Now;
        // One in every frame.
        if (N.Sent<30) P[1].Player()->Card->ServerShow({FString::Printf(TEXT("이름%d"),++N.Sent)});
        // At most one in a second, and never without the last one.
        return Now==TEXT("이름30") && TestTrue(TEXT("Changed seldom"),N.Changes<=3);
    });
    Step(TEXT("Back to the chosen name"),[Party,&P]{ P[1].Get<UTownNameSubsystem>()->Introduce(*P[1].Player()); return true; });

    // A bed on the lawn with room for three around it.
    Step(TEXT("A bed"),[this,Party,Night,&P,&N]
    {
        auto* Layout=P[0].Get<UTownDecorationSubsystem>();
        const auto* Grid=Layout->IslandGrid();
        P[0].Player()->Inventory->TryAdd(TownItems::Bed,1);
        for (int32 I=0;I<Grid->Editable.X*Grid->Editable.Y;++I)
        {
            N.Bed={TownItems::Bed,Grid->EditableStart()+FIntPoint(I%Grid->Editable.X,I/Grid->Editable.X),0};
            if (Layout->CanPlace(N.Bed)!=ETownEditResult::Ok) continue;
            bool bRoom=true;
            for (const FIntPoint Side : {FIntPoint(-1,-1),FIntPoint(-1,1),FIntPoint(2,-1),FIntPoint(2,1),FIntPoint(-1,0),FIntPoint(2,0)})
                bRoom&=Layout->CanPlace({TownItems::Chair,N.Bed.Cell+Side,0})==ETownEditResult::Ok;
            if (bRoom) return TestTrue(TEXT("Placed"),Layout->Place(P[0].Player(),P[0].Player()->Inventory->FindSlot(TownItems::Bed),N.Bed)==ETownEditResult::Ok);
        }
        return TestTrue(TEXT("Room for a bed"),false);
    });
    const auto ToBed=[this,Party,&P,Step](int32 Who)
    {
        Step(TEXT("Beside the bed"),[this,Party,&P,Who]
        {
            // The guest's computer may not show it yet.
            return Stand(P,Who,ETownAction::Sleep,[](const AActor&){ return true; },Who)!=nullptr;
        });
        Step(TEXT("Settled"),[Party,&P]{ P.Since=FPlatformTime::Seconds(); return true; });
        Step(TEXT("Standing"),[Party,&P]{ return FPlatformTime::Seconds()-P.Since>1.; });
        Step(TEXT("Lies down"),[Party,&P,Who]{ if (P[Who].PC()->IsInputKeyDown(EKeys::F)) return false; Tap(P[Who],EKeys::F); return true; });
        Step(TEXT("In bed"),[Party,&P,Who]{ return Rest(P[0])->IsWaiting(See(P[0],P[Who])) && Rest(P[Who])->IsWaiting(P[Who].Player()); });
    };
    const auto Count=[Party,&P](int32 Down,int32 All)
    {
        for (const auto& In : P.Windows)
            if (See(In,P[0]) && (Rest(In)->InBed()!=Down || Rest(In)->People()!=All)) return false;
        return true;
    };
    // Everybody who is here sees the same night.
    const auto Sleeps=[this,Party,Night,&P,&N,Step](TArray<int32> Who,const TCHAR* Name)
    {
        Step(Name,[this,Party,Night,&P,&N,Who]
        {
            bool bAll=true;
            for (const int32 I : Who)
            {
                bAll&=N.Once(N.Slept,I,Rest(P[I])->IsAsleep() && Dark(P[I])>.95f);
                if (!N.Slept.Contains(I)) continue;
                if (Rest(P[I])->IsAsleep())
                {
                    // Nothing stays over the dark screen, and nothing opens there.
                    P[I].PC()->ClickBag(TEXT("Bag"));
                    P[I].PC()->ToggleBag();
                    P[I].PC()->TogglePhone();
                    TestTrue(TEXT("Put away"),!P[I].PC()->bBagOpen && !P[I].PC()->IsReadingCatalog() && !P[I].PC()->IsOnPhone());
                }
                // The new day is never seen before the screen is dark, and it is there when the picture comes back.
                if (!Rest(P[I])->IsAsleep()) TestTrue(TEXT("Morning"),P[I].Get<UTownClockSubsystem>()->Phase()==ETownPhase::Morning);
                bAll&=N.Once(N.Woken,I,!Rest(P[I])->IsAsleep() && Dark(P[I])<.05f && Said(P[I]).Contains(TEXT("잘 잤다!")));
            }
            return bAll && N.Woken.Num()==Who.Num();
        });
        Step(TEXT("Up again"),[this,Party,Night,&P,&N,Who]
        {
            for (const int32 I : Who)
            {
                TestTrue(TEXT("The same time"),FMath::Abs(P[I].Get<UTownClockSubsystem>()->Elapsed()-P[0].Get<UTownClockSubsystem>()->Elapsed())<1.);
                TestTrue(TEXT("Out of bed"),!P[I].Get<UTownInteractionSubsystem>()->ActivePoint(P[I].Player()));
                for (const int32 J : Who)
                    if (const auto* Seen=See(P[I],P[J])) TestTrue(TEXT("Nobody is left lying"),!Has(Seen,TownTags::Resting) && !Has(Seen,TownTags::Asleep) && !Seen->GetBerth()->IsTaken());
            }
            TestTrue(TEXT("The next morning"),P[0].Get<UTownClockSubsystem>()->Elapsed()-N.Clock>60.);
            N.Slept.Reset();
            N.Woken.Reset();
            // Back to the afternoon.
            P[0].Get<UTownClockSubsystem>()->SkipTo(ETownPhase::Afternoon);
            N.Clock=P[0].Get<UTownClockSubsystem>()->Elapsed();
            return true;
        });
    };

    Step(TEXT("Awake"),[this,Party,Night,&P,&N]
    {
        N.Clock=P[0].Get<UTownClockSubsystem>()->Elapsed();
        return TestFalse(TEXT("Nobody is in bed"),Rest(P[0])->MaySkipTime(P[0].Player()));
    });
    ToBed(0);
    Step(TEXT("The others hear of it"),[Party,Night,&P,&N]
    {
        for (int32 I=1;I<3;++I) N.Once(N.Told,I,Said(P[I]).Contains(TEXT("토리 님이 자려고 누웠어요")));
        return N.Told.Num()==2;
    });
    Step(TEXT("One of three"),[this,Party,&P,Count]
    {
        if (!Count(1,3) || !Has(See(P[2],P[0]),TownTags::Lying) || !See(P[2],P[0])->GetBerth()->IsTaken()) return false;
        TestTrue(TEXT("The host alone is not enough"),!Rest(P[0])->MaySkipTime(P[0].Player()) && !Rest(P[0])->IsChoosing(P[0].Player()) &&
            !Rest(P[0])->SleepUntil(P[0].Player(),ETownPhase::Night) && !Rest(P[1])->SleepUntil(P[1].Player(),ETownPhase::Night));
        return true;
    });
    ToBed(1);
    Step(TEXT("Two of three"),[this,Party,Night,&P,&N,Count]
    {
        // One bed for one. The second sits next to it, and nobody has been moved.
        if (!Count(2,3) || !Has(See(P[2],P[1]),TownTags::Sitting)) return false;
        TestTrue(TEXT("In the bed"),See(P[2],P[0])->GetBerth()->Pose().GetLocation().Equals(
            FVector(P[0].Get<UTownDecorationSubsystem>()->PieceTransform(NAME_None,N.Bed).GetLocation())*FVector(1,1,0)+FVector(0,0,See(P[2],P[0])->GetBerth()->Pose().GetLocation().Z),20.));
        TestTrue(TEXT("Where they stood"),FVector::Dist(See(P[0],P[1])->GetActorLocation(),P[1].Player()->GetActorLocation())<20.);
        // Somebody moves the furniture while the guest lies there.
        const auto* Seen=P[1].Get<UTownDecorationSubsystem>();
        N.Chair=Seen->PieceActor(NAME_None,P.Chair.Cell);
        N.Mattress=Seen->PieceActor(NAME_None,N.Bed.Cell);
        TestTrue(TEXT("Furniture"),N.Chair.IsValid() && N.Mattress.IsValid());
        TestTrue(TEXT("The host turns a chair"),P[0].Get<UTownDecorationSubsystem>()->Rotate(P.Chair.Cell)==ETownEditResult::Ok);
        P.Since=FPlatformTime::Seconds();
        return true;
    });
    Step(TEXT("Nobody is thrown out of bed"),[this,Party,Night,&P,&N,Count]
    {
        const auto* Seen=P[1].Get<UTownDecorationSubsystem>();
        const auto Chair=Seen->PieceAt(NAME_None,P.Chair.Cell);
        if (Chair.Turns==P.Chair.Turns || FPlatformTime::Seconds()-P.Since<1.5) return false;
        TestTrue(TEXT("The same bed and the same chair"),Seen->PieceActor(NAME_None,N.Bed.Cell)==N.Mattress && Seen->PieceActor(NAME_None,P.Chair.Cell)==N.Chair);
        TestTrue(TEXT("The chair is turned"),N.Chair.IsValid() && N.Chair->GetActorTransform().Equals(Seen->PieceTransform(NAME_None,Chair),.5));
        return TestTrue(TEXT("Still in bed"),Count(2,3) && Rest(P[1])->IsWaiting(P[1].Player()) && Rest(P[0])->IsWaiting(See(P[0],P[1])));
    });
    ToBed(2);
    Step(TEXT("All of them"),[this,Party,&P]
    {
        if (Rest(P[0])->InBed()<3) return false;
        TestTrue(TEXT("Enough now"),Rest(P[0])->MaySkipTime(P[0].Player()));
        // One thinks again at the last moment.
        P[1].Get<UTownInteractionSubsystem>()->CancelFor(P[1].Player());
        P.Since=FPlatformTime::Seconds();
        return true;
    });
    Step(TEXT("Nobody falls asleep"),[this,Party,Night,&P,&N,Count]
    {
        for (const auto& In : P.Windows) TestFalse(TEXT("Awake"),Rest(In)->IsAsleep());
        if (FPlatformTime::Seconds()-P.Since<2.5) return false;
        TestTrue(TEXT("Counted again"),Count(2,3));
        TestTrue(TEXT("Still the same afternoon"),P[0].Get<UTownClockSubsystem>()->Elapsed()-N.Clock<120.);
        return true;
    });
    ToBed(1);
    Step(TEXT("Looks into the bag"),[this,Party,&P]{ P[1].PC()->ToggleBag(); return TestTrue(TEXT("In bed"),P[1].PC()->bBagOpen && !Rest(P[1])->IsAsleep()); });
    Sleeps({0,1,2},TEXT("The first night"));

    // The one who is still up goes in three ways. Those in bed do not wait for them.
    for (int32 Way=0;Way<3;++Way)
    {
        ToBed(0);
        ToBed(1);
        Step(TEXT("Still waiting for one"),[this,Party,&P,Count,Way]
        {
            if (!Count(2,3)) return false;
            if (Way==0) P[2].Session()->Leave();
            else if (Way==1) See(P[0],P[2])->GetNetConnection()->CleanUp();
            else TestTrue(TEXT("Sent home"),P[0].Get<UTownVisitorSubsystem>()->SendHome(See(P[0],P[2])->GetPlayerState()->GetPlayerId()));
            return true;
        });
        Sleeps({0,1},Way==0 ? TEXT("After a goodbye") : Way==1 ? TEXT("After a broken connection") : TEXT("After being sent home"));
        Step(TEXT("Home"),[this,Party,&P]{ return P[2].AtHome() && !Rest(P[2])->IsAsleep(); });
        if (Way==2) break;
        Step(TEXT("A moment"),[Party,&P]{ P.Since=FPlatformTime::Seconds(); return true; });
        Step(TEXT("Knocks again"),[this,Party,&P]{ return FPlatformTime::Seconds()-P.Since>1. && TestTrue(TEXT("On the way"),Visit(P,2)); });
        Step(TEXT("Announced"),[Party,Night,&P,&N]
        {
            for (int32 I=0;I<2;++I) N.Once(N.Told,10+I,Said(P[I]).Contains(TEXT("보리 님이 놀러 왔어요")));
            return N.Told.Contains(10) && N.Told.Contains(11) && P[2].Away() && See(P[2],P[0]) && See(P[2],P[1]) && See(P[0],P[2]);
        });
        Step(TEXT("Slow again"),[Party,Night,&P,&N]{ Slow(P[2],200); N.Told.Reset(); return true; });
        Step(TEXT("The count is back"),[Party,Count]{ return Count(0,3); });
    }

    // The last guest goes while the host waits in bed. From then on it is as it is alone.
    const auto Alone=[this,Party,Night,&P,&N,Step]
    {
        Step(TEXT("Chooses again"),[Party,&P]{ P.Since=FPlatformTime::Seconds(); return Rest(P[0])->IsChoosing(P[0].Player()); });
        Step(TEXT("Nobody is in a hurry"),[this,Party,Night,&P,&N]
        {
            TestTrue(TEXT("Awake, and up to the host"),!Rest(P[0])->IsAsleep() && Rest(P[0])->IsChoosing(P[0].Player()) && !Has(P[0].Player(),TownTags::Resting));
            return FPlatformTime::Seconds()-P.Since>2.;
        });
    };
    ToBed(0);
    Step(TEXT("The last guest leaves"),[this,Party,&P,Count]{ if (!Count(1,2)) return false; P[1].Session()->Leave(); return true; });
    Alone();
    Step(TEXT("Home as well"),[Party,&P]{ P.Since=FPlatformTime::Seconds(); return P[1].AtHome(); });
    // Somebody who is still loading the island counts.
    Step(TEXT("On the way back"),[this,Party,&P]
    {
        if (FPlatformTime::Seconds()-P.Since<1.) return false;
        Slow(P[0],2500);
        return TestTrue(TEXT("Knocks"),Visit(P,1));
    });
    Step(TEXT("At the door"),[this,Party,&P]
    {
        if (!P[0].Session()->Arriving()) return false;
        TestTrue(TEXT("Not yet here"),!See(P[0],P[1]) && !Rest(P[0])->MaySkipTime(P[0].Player()) && !Rest(P[0])->SleepUntil(P[0].Player(),ETownPhase::Night));
        return Rest(P[0])->IsWaiting(P[0].Player()) && TestEqual(TEXT("Counted"),Rest(P[0])->People(),2);
    });
    Step(TEXT("Takes too long"),[this,Party,&P]
    {
        // As if it had been hanging there for a while.
        P[0].Session()->ArrivalLimit=.1;
        if (P[0].Session()->Arriving()) return false;
        TestTrue(TEXT("Still at the door"),!See(P[0],P[1]));
        return Rest(P[0])->IsChoosing(P[0].Player()) && TestTrue(TEXT("Nobody waits any more"),Rest(P[0])->MaySkipTime(P[0].Player()));
    });
    Step(TEXT("Here after all"),[this,Party,&P,Count]
    {
        if (!P[1].Away() || !See(P[0],P[1]) || !Count(1,2)) return false;
        Slow(P[0],200);
        Slow(P[1],200);
        P[0].Get<UTownInteractionSubsystem>()->CancelFor(P[0].Player());
        return true;
    });

    // The host closes the island while the guest lies in bed.
    ToBed(1);
    Step(TEXT("Goodbye"),[this,Party,&P]{ P[0].Session()->Close(); return true; });
    Step(TEXT("No night for the guest"),[this,Party,Night,&P,&N]
    {
        TestFalse(TEXT("Awake"),Rest(P[0])->IsAsleep());
        if (!P[1].AtHome()) return false;
        TestTrue(TEXT("A clear picture"),!Rest(P[1])->IsAsleep() && Dark(P[1])<.05f && !Has(P[1].Player(),TownTags::Resting));
        TestTrue(TEXT("The host's time goes on as before"),P[0].Get<UTownClockSubsystem>()->Elapsed()-N.Clock<120.);
        return true;
    });
    // Alone again, as it has always been.
    Step(TEXT("Alone at the bed"),[this,Party,&P]{ return TestNotNull(TEXT("The bed"),StandAt(P[0],*P[0].Player(),ETownAction::Sleep,[](const AActor&){ return true; })); });
    Step(TEXT("Chooses"),[this,Party,&P]
    {
        P[0].Get<UTownInteractionSubsystem>()->Advance(P[0].Player());
        TestTrue(TEXT("When to wake up"),Rest(P[0])->IsChoosing(P[0].Player()) && !Rest(P[0])->IsWaiting(P[0].Player()));
        P.Since=FPlatformTime::Seconds();
        return true;
    });
    Step(TEXT("No hurry"),[this,Party,&P]
    {
        if (FPlatformTime::Seconds()-P.Since<2.) return false;
        return TestTrue(TEXT("Until night"),!Rest(P[0])->IsAsleep() && !Has(P[0].Player(),TownTags::Resting) && Rest(P[0])->SleepUntil(P[0].Player(),ETownPhase::Night));
    });
    Step(TEXT("Night"),[Party,&P]{ return !Rest(P[0])->IsAsleep() && P[0].Get<UTownClockSubsystem>()->Phase()==ETownPhase::Night; });
    CloseWindows(this,Party);
    return true;
}
#endif
