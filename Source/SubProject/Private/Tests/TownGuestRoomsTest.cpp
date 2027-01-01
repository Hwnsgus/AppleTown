#include "TownVisitParty.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
#include "Business/Startup/TownBusinessSubsystem.h"
#include "Business/Startup/TownTrades.h"
#include "Components/StaticMeshComponent.h"
#include "Core/GAS/TownRestAbility.h"
#include "Engine/Level.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "NPC/Schedule/TownRoutineSubsystem.h"
#include "NPC/TownNeighborSubsystem.h"
#include "Object/Building/TownCounter.h"
#include "Object/Building/TownDoorLeaf.h"
#include "Object/Furniture/TownFurniture.h"
#include "Player/Friendship/TownFriendshipComponent.h"
#include "Town/Housing/TownRoomCamera.h"
#include "Town/Museum/TownExhibit.h"
#include "Town/Rest/TownRestSubsystem.h"

namespace TownRoomsTest
{
using namespace TownVisitTest;

FName Where(const FWindow& In) { return In.Get<UTownRoomSubsystem>()->CurrentAddress(); }
bool Is(const FWindow& In,FName Address) { return !In.Get<UTownRoomSubsystem>()->IsChangingRooms() && Where(In)==Address; }

ATownDoor* Front(const FWindow& In,FName Address)
{
    for (TActorIterator<ATownDoor> It(In.World());It;++It) if (!It->bExit && !It->bPassage && It->Address==Address) return *It;
    return nullptr;
}

// Somebody in front of the door they want to go through: an address, or none for the way out.
bool AtDoor(FParty& P,int32 Who,FName Address,int32 Side=0)
{
    const auto* Grid=P[Who].Get<UTownRoomSubsystem>()->CurrentGrid();
    return Stand(P,Who,ETownAction::Door,[&](const AActor& Owner)
    {
        const auto* Door=Cast<ATownDoor>(&Owner);
        return Door && Door->GetLevel()==Grid->GetLevel() && (Address.IsNone() ? Door->bExit : !Door->bExit && Door->Address==Address);
    },Side)!=nullptr;
}

// Both computers agree where somebody is, and the camera is there too.
void CheckPlace(FAutomationTestBase& Test,FParty& P,int32 Who,FName Address)
{
    const auto At=[&](const TCHAR* What){ return FString::Printf(TEXT("%s of %d in %s"),What,Who,*Address.ToString()); };
    const auto* Copy=Who ? See(P[0],P[Who]) : P[0].Player();
    const auto* Me=P[Who].Player();
    Test.TestEqual(At(TEXT("Own address")),Where(P[Who]),Address);
    Test.TestEqual(At(TEXT("Address on the host")),P[0].Get<UTownRoomSubsystem>()->AddressOf(Copy),Address);
    FVector Local=Me->GetActorLocation(),Theirs=Copy->GetActorLocation();
    Test.TestTrue(At(TEXT("Same spot")),FVector::Dist(Local,Theirs)<20.);
    Test.TestEqual(At(TEXT("Really there")),P[Who].Get<UTownRoomSubsystem>()->ToLocalPosition(Local),Address);
    Test.TestTrue(At(TEXT("On the floor")),Me->GetCharacterMovement()->IsMovingOnGround() && Copy->GetCharacterMovement()->IsMovingOnGround());
    const auto* View=P[Who].PC()->GetViewTarget();
    Test.TestTrue(At(TEXT("View")),Address.IsNone() ? View==Me : View->IsA<ATownRoomCamera>() && View->GetLevel()==P[Who].Get<UTownRoomSubsystem>()->CurrentGrid()->GetLevel());
    if (Address==UTownMuseumSubsystem::Hall || Address==UTownBusinessSubsystem::Hall || Address==TEXT("Boutique") || Address==TEXT("Office"))
    {
        const auto* Camera=Cast<ATownRoomCamera>(View);
        const auto Center=P[Who].Get<UTownRoomSubsystem>()->CurrentGrid()->GetActorLocation();
        Test.TestTrue(At(TEXT("Same fixed interior framing")),Camera && !Camera->bFollow &&
            Camera->GetActorLocation().Equals(Center+FVector(-1240,0,775),.1) &&
            Camera->GetActorRotation().Equals(FRotator(-28,0,0),.01) && Camera->GetCameraComponent()->FieldOfView==55.f);
        int32 Shells=0;
        for (const AActor* Actor : View->GetLevel()->Actors)
            if (IsValid(Actor) && Actor->ActorHasTag(TEXT("Gallery"))) ++Shells;
        Test.TestEqual(At(TEXT("One interior shell")),Shells,1);
    }
}

int32 Furniture(const FWindow& In,FName Address)
{
    const auto* Grid=In.Get<UTownRoomSubsystem>()->GridOf(Address);
    int32 Count=0;
    for (TActorIterator<ATownFurniture> It(In.World());It;++It) Count+=Grid && It->GetLevel()==Grid->GetLevel() && !It->IsActorBeingDestroyed();
    return Count;
}

TArray<FString> Exhibits(const FWindow& In)
{
    TArray<FString> Result;
    const auto* Grid=In.Get<UTownRoomSubsystem>()->CurrentGrid();
    for (TActorIterator<ATownExhibit> It(In.World());It;++It)
        if (It->GetLevel()==Grid->GetLevel())
            Result.Add(FString::Printf(TEXT("%s %s %d %s"),*It->GetName(),*It->Item.ToString(),It->Model->IsVisible(),*It->Point->DisplayName.ToString()));
    Result.Sort();
    return Result;
}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTownBondAwayTest,"SubProject.Multiplayer.BondAway",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FTownBondAwayTest::RunTest(const FString& Parameters)
{
    const FName Miso(TEXT("Miso"));
    const FDateTime Start(2027,1,1,12);
    const auto Later=[Start](double Minutes){ return Start+FTimespan::FromMinutes(Minutes); };
    auto* Bond=NewObject<UTownFriendshipComponent>();
    // At home only the quarter counts, however short or long it was.
    TestEqual(TEXT("First"),Bond->Talk(Miso,8,false,Later(0)),10);
    TestEqual(TEXT("Second"),Bond->Talk(Miso,8,false,Later(1)),1);
    TestEqual(TEXT("Third"),Bond->Talk(Miso,8,true,Later(2)),4);
    TestEqual(TEXT("Enough"),Bond->Talk(Miso,8,true,Later(200)),0);
    TestEqual(TEXT("After a nap"),Bond->Talk(Miso,9,false,Later(200)),10);
    // Back and forth between islands.
    TestEqual(TEXT("Still the same talk elsewhere"),Bond->TalkAway(Miso,false,Later(201)),1);
    TestEqual(TEXT("And the last one"),Bond->TalkAway(Miso,false,Later(202)),1);
    TestEqual(TEXT("Nothing more there"),Bond->TalkAway(Miso,false,Later(210)),0);
    TestEqual(TEXT("Nor back home"),Bond->Talk(Miso,9,false,Later(211)),0);
    TestEqual(TEXT("A real hour later"),Bond->TalkAway(Miso,false,Later(261)),10);
    TestEqual(TEXT("Once"),Bond->TalkAway(Miso,false,Later(262))+Bond->TalkAway(Miso,false,Later(263))+Bond->TalkAway(Miso,false,Later(264)),2);
    TestEqual(TEXT("Home in the same quarter"),Bond->Talk(Miso,9,false,Later(265)),0);
    TestEqual(TEXT("A new quarter at home counts as ever"),Bond->Talk(Miso,10,false,Later(266)),10);
    // The computer's clock was wrong for a while.
    TestEqual(TEXT("Set back"),Bond->TalkAway(Miso,false,Later(-5000))+Bond->TalkAway(Miso,false,Later(-4999))+Bond->TalkAway(Miso,false,Later(-4998)),2);
    TestEqual(TEXT("Not for ever"),Bond->TalkAway(Miso,false,Later(-4930)),10);

    // A save from before this was remembered.
    auto Old=Bond->Snapshot();
    Old[0]={};
    Old[0].Resident=Miso;
    Old[0].Points=40;
    Old[0].Quarter=12;
    Old[0].Talks=3;
    TestTrue(TEXT("Opens"),Bond->Restore(Old) && Bond->Points(Miso)==40);
    TestEqual(TEXT("At home as before"),Bond->Talk(Miso,12,false,Later(300)),0);
    TestEqual(TEXT("Elsewhere it starts now"),Bond->TalkAway(Miso,false,Later(301)),10);
    TestEqual(TEXT("And then holds"),Bond->TalkAway(Miso,false,Later(302))+Bond->TalkAway(Miso,false,Later(303))+Bond->TalkAway(Miso,false,Later(304)),2);
    Old[0].Since=-1;
    TestFalse(TEXT("Nonsense is refused"),Bond->Restore(Old));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTownGuestRoomsTest,"SubProject.Multiplayer.RoomsPIE",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FTownGuestRoomsTest::RunTest(const FString& Parameters)
{
    using namespace TownRoomsTest;
    AddExpectedError(TEXT("BroadcastNetworkFailure"),EAutomationExpectedErrorFlags::Contains,0);
    const auto Party=OpenWindows(this,3);
    if (!Party) return false;
    auto& P=*Party;
    struct FScene
    {
        TWeakObjectPtr<ATownNPCCharacter> Miso;
        TWeakObjectPtr<ATownNPCCharacter> Toto;
        FIntPoint Chair=FIntPoint(2,2);
        TSet<int32> Told;
        bool bSwung=false;
        bool bRattled=false;
    };
    const auto Scene=MakeShared<FScene>();
    auto& S=*Scene;
    const FName Home(TEXT("Player")),Hall=UTownMuseumSubsystem::Hall,Shop=UTownBusinessSubsystem::Hall;
    const auto Step=[this](const TCHAR* Name,TFunction<bool()> Do){ ADD_LATENT_AUTOMATION_COMMAND(FTownGuestStep(this,Name,0.,MoveTemp(Do))); };
    const auto Settle=[&]
    {
        Step(TEXT("Settled"),[Party,&P]{ P.Since=FPlatformTime::Seconds(); return true; });
        Step(TEXT("Standing"),[Party,&P]{ return FPlatformTime::Seconds()-P.Since>.5; });
    };
    // Somebody goes through a door with the key, and everybody agrees where they are.
    const auto Go=[&](TArray<int32> Who,FName Address)
    {
        Step(TEXT("At a door"),[this,Party,Who,Address,&P]
        {
            for (int32 I=0;I<Who.Num();++I)
                if (!TestTrue(FString::Printf(TEXT("%d at the door to %s"),Who[I],*Address.ToString()),AtDoor(P,Who[I],Address,I))) return true;
            return true;
        });
        Settle();
        Step(TEXT("Opens it"),[Party,Who,&P]
        {
            for (int32 I : Who) if (P[I].PC()->IsInputKeyDown(EKeys::F)) return false;
            for (int32 I : Who) Tap(P[I],EKeys::F);
            return true;
        });
        Step(*FString::Printf(TEXT("Through to %s"),*Address.ToString()),[Party,Who,Address,&P]
        {
            for (int32 I : Who) if (!Is(P[I],Address)) return false;
            return true;
        });
        Settle();
        Step(TEXT("There"),[this,Party,Who,Address,&P]{ for (int32 I : Who) CheckPlace(*this,P,I,Address); return true; });
    };
    Step(TEXT("Two guests"),[this,Party,&P]
    {
        if (FPlatformTime::Seconds()-P.Since<1.) return false;
        return TestTrue(TEXT("On the way"),Visit(P,1) && Visit(P,2));
    });
    Step(TEXT("Arriving"),[Party,&P]
    {
        return P[1].Away() && P[2].Away() && See(P[0],P[1]) && See(P[0],P[2]) && See(P[1],P[2]) && See(P[2],P[1]);
    });
    Step(TEXT("Morning"),[this,Party,Scene,&P,&S]
    {
        auto& Host=P[0];
        Host.Get<UTownClockSubsystem>()->Restore(1300.,FDateTime(2026,10,5));
        auto* Routines=Host.Get<UTownRoutineSubsystem>();
        Routines->Start();
        for (auto* Resident : Host.Get<UTownNeighborSubsystem>()->Residents())
            if (!Resident->Routine->IsInside()) Resident->Routine->Arrive(ETownStance::Idle,1e9,NAME_None);
        S.Miso=Host.Get<UTownNeighborSubsystem>()->ResidentAt(TEXT("Miso"));
        S.Toto=Host.Get<UTownNeighborSubsystem>()->ResidentAt(TEXT("Toto"));
        TestTrue(TEXT("Miso is in, Toto is out"),Routines->Send(*S.Miso,ETownErrand::Home,true) && Routines->Send(*S.Toto,ETownErrand::Stroll,true));
        S.Toto->Routine->Arrive(ETownStance::Idle,1e9,NAME_None);
        Host.Player()->Inventory->TryAdd(TownItems::Bed);
        Host.Player()->Inventory->TryAdd(TownItems::Lamp,3);
        return true;
    });

    // Three people in three places.
    Go({0},Home);
    Step(TEXT("Furnished"),[this,Party,Scene,&P,&S]
    {
        auto& Host=P[0];
        auto* Layout=Host.Get<UTownDecorationSubsystem>();
        const auto Put=[&](FName Item,FIntPoint Cell){ return Layout->Place(Host.Player(),Host.Player()->Inventory->FindSlot(Item),{Item,Cell,0})==ETownEditResult::Ok; };
        TestTrue(TEXT("Chair, lamp and bed"),Put(TownItems::Chair,S.Chair) && Put(TownItems::Lamp,{0,0}) && Put(TownItems::Bed,{4,0}));
        return true;
    });
    Go({1},TEXT("Miso"));
    Step(TEXT("Apart"),[this,Party,Scene,&P,&S]
    {
        auto* Rooms=P[0].Get<UTownRoomSubsystem>();
        TestTrue(TEXT("The host stays at home"),Is(P[0],TEXT("Player")) && P[0].PC()->GetViewTarget()->IsA<ATownRoomCamera>() && P[0].Get<UTownDecorationSubsystem>()->IsAvailable());
        TestTrue(TEXT("The other guest stays outside"),Where(P[2]).IsNone() && P[2].PC()->GetViewTarget()==P[2].Player() && Rooms->AddressOf(See(P[0],P[2])).IsNone());
        TestTrue(TEXT("Both rooms stand on the host"),Rooms->GridOf(TEXT("Miso")) && Rooms->GridOf(TEXT("Player")));
        TestTrue(TEXT("Only their own elsewhere"),P[1].Get<UTownRoomSubsystem>()->GridOf(TEXT("Miso")) && !P[1].Get<UTownRoomSubsystem>()->GridOf(TEXT("Player")) &&
            !P[2].Get<UTownRoomSubsystem>()->GridOf(TEXT("Miso")));
        const auto* Copy=Named<ATownNPCCharacter>(P[1],S.Miso->GetName());
        TestTrue(TEXT("Miso is at home with the guest"),S.Miso->Routine->HasGuest() && !S.Miso->IsHidden() && !Copy->IsHidden() &&
            P[0].Get<UTownRoomSubsystem>()->GridOf(TEXT("Miso"))->GetDistanceTo(S.Miso.Get())<900.f && FVector::Dist2D(Copy->GetActorLocation(),S.Miso->GetActorLocation())<80.);
        TestTrue(TEXT("The prompt and name of the room"),!P[1].Get<UTownRoomSubsystem>()->RoomTitle().IsEmpty());
        P.From=P[2].Player()->GetActorLocation();
        Press(P[2],P.Key=EKeys::S,true);
        P.Since=FPlatformTime::Seconds();
        return true;
    });
    Step(TEXT("A walk outside"),[this,Party,&P]
    {
        if (FPlatformTime::Seconds()-P.Since<.5) return false;
        Press(P[2],P.Key,false);
        if (FPlatformTime::Seconds()-P.Since<1.) return false;
        const FVector Here=P[2].Player()->GetActorLocation();
        TestTrue(TEXT("Walks"),FVector::Dist2D(Here,P.From)>60. && FVector::Dist2D(Here,See(P[0],P[2])->GetActorLocation())<15.);
        // And indoors, where the host has to know the floor and the walls.
        P.From=P[1].Player()->GetActorLocation();
        Press(P[1],P.Key=EKeys::W,true);
        P.Since=FPlatformTime::Seconds();
        return true;
    });
    Step(TEXT("A walk inside"),[this,Party,&P]
    {
        if (FPlatformTime::Seconds()-P.Since<.5) return false;
        Press(P[1],P.Key,false);
        if (FPlatformTime::Seconds()-P.Since<1.) return false;
        TestTrue(TEXT("Walks"),FVector::Dist2D(P[1].Player()->GetActorLocation(),P.From)>60.);
        CheckPlace(*this,P,1,TEXT("Miso"));
        return true;
    });

    // In the host's home.
    Go({2},Home);
    Step(TEXT("Together"),[this,Party,Scene,&P,&S]
    {
        const auto* Host=See(P[2],P[0]);
        TestTrue(TEXT("They see each other"),Host && FVector::Dist(Host->GetActorLocation(),P[0].Player()->GetActorLocation())<10. &&
            FVector::Dist2D(Host->GetActorLocation(),P[2].Player()->GetActorLocation())<1000. && !Host->IsHidden());
        auto Mine=P[0].Get<UTownDecorationSubsystem>()->Pieces(TEXT("Player")),Theirs=P[2].Get<UTownDecorationSubsystem>()->Pieces(TEXT("Player"));
        TestTrue(TEXT("The same furniture"),Mine.Num()==3 && Theirs.Num()==3 && Furniture(P[0],TEXT("Player"))==3 && Furniture(P[2],TEXT("Player"))==3);
        for (const auto& Piece : Mine) TestTrue(Piece.Item.ToString(),Theirs.Contains(Piece));
        auto* Layout=P[2].Get<UTownDecorationSubsystem>();
        TestTrue(TEXT("Whose home it is"),P[2].Get<UTownRoomSubsystem>()->RoomTitle().ToString().Contains(TEXT("친구네 집")) &&
            P[0].Get<UTownRoomSubsystem>()->RoomTitle().ToString().Contains(TEXT("내 집")));
        TestTrue(TEXT("Not for guests to move"),Layout->Take(P[2].Player(),S.Chair)==ETownEditResult::Unavailable && Layout->Rotate(S.Chair)==ETownEditResult::Unavailable);
        for (TObjectIterator<UTownInteractionPoint> It;It;++It)
            if (It->Action==ETownAction::Sleep && (It->GetWorld()==P[2].World() || It->GetWorld()==P[0].World()))
                TestTrue(TEXT("But to sleep in"),It->IsShared() && It->IsForEverybody());
        // The host moves something in front of the guest.
        TestTrue(TEXT("Turned"),P[0].Get<UTownDecorationSubsystem>()->Rotate(S.Chair)==ETownEditResult::Ok);
        return true;
    });
    Step(TEXT("The guest sees it turn"),[Party,Scene,&P,&S]{ return P[2].Get<UTownDecorationSubsystem>()->PieceAt(TEXT("Player"),S.Chair).Turns==1; });
    Step(TEXT("Still standing"),[this,Party,&P]{ CheckPlace(*this,P,2,TEXT("Player")); return true; });
    Go({2},NAME_None);
    Step(TEXT("The host's room stays"),[this,Party,&P]{ return TestTrue(TEXT("At home"),Is(P[0],TEXT("Player")) && Furniture(P[0],TEXT("Player"))==3); });

    // The host sleeps. One guest is in Miso's house, the other is fishing.
    Step(TEXT("At the water"),[this,Party,&P]
    {
        TestTrue(TEXT("A rod"),P[2].Get<UTownInteractionSubsystem>()->ToggleTool(P[2].Player(),0));
        return TestNotNull(TEXT("Water"),Stand(P,2,ETownAction::Fish,[](const AActor&){ return true; }));
    });
    Settle();
    Step(TEXT("Gets ready"),[Party,&P]{ if (P[2].PC()->IsInputKeyDown(EKeys::F)) return false; Tap(P[2],EKeys::F); return true; });
    Step(TEXT("Casts"),[Party,&P]
    {
        if (P[2].PC()->IsInputKeyDown(EKeys::F) || !P[2].Player()->GetAbilitySystemComponent()->HasMatchingGameplayTag(TownTags::Preparing)) return false;
        P[0].Get<UTownInteractionSubsystem>()->ActivePoint(See(P[0],P[2]))->BiteDelay=60.f;
        Tap(P[2],EKeys::F);
        return true;
    });
    Step(TEXT("Fishing"),[Party,&P]{ return P[2].Player()->GetAbilitySystemComponent()->HasMatchingGameplayTag(TownTags::Fishing); });
    Step(TEXT("In bed"),[this,Party,&P]
    {
        auto& Host=P[0];
        auto* Rest=Host.Get<UTownRestSubsystem>();
        const auto* Bed=StandAt(Host,*Host.Player(),ETownAction::Sleep,[](const AActor&){ return true; });
        if (!TestNotNull(TEXT("A bed"),Bed)) return true;
        Host.Get<UTownInteractionSubsystem>()->Advance(Host.Player());
        TestTrue(TEXT("Not while others are up"),!Rest->MaySkipTime(Host.Player()) && !Rest->MaySkipTime(See(P[0],P[1])) &&
            !P[1].Get<UTownRestSubsystem>()->MaySkipTime(P[1].Player()) && !P[1].Get<UTownRestSubsystem>()->SleepUntil(P[1].Player(),ETownPhase::Night));
        P.Since=FPlatformTime::Seconds();
        return true;
    });
    Step(TEXT("The others hear of it and stay up"),[this,Party,Scene,&P,&S]
    {
        // Indoors or at the water, the notice is gone again after a moment.
        for (int32 I=1;I<3;++I) if (Said(P[I]).Contains(TEXT("자려고 누웠어요"))) S.Told.Add(I);
        if (S.Told.Num()<2 || FPlatformTime::Seconds()-P.Since<2.5) return false;
        TestTrue(TEXT("The same day goes on"),!P[0].Get<UTownRestSubsystem>()->IsAsleep() && P[0].Get<UTownClockSubsystem>()->Phase()!=ETownPhase::Night);
        // Evening comes by itself.
        P[0].Get<UTownInteractionSubsystem>()->CancelFor(P[0].Player());
        P[0].Get<UTownClockSubsystem>()->SkipTo(ETownPhase::Night);
        return true;
    });
    Step(TEXT("Night for everybody"),[Party,&P]
    {
        for (const auto& Window : P.Windows) if (Window.Get<UTownClockSubsystem>()->Phase()!=ETownPhase::Night) return false;
        return true;
    });
    Step(TEXT("Miso falls asleep"),[this,Party,Scene,&P,&S]
    {
        const auto* Copy=Named<ATownNPCCharacter>(P[1],S.Miso->GetName());
        if (!Copy->GetAbilitySystemComponent()->HasMatchingGameplayTag(TownTags::Asleep) || P[0].Get<UTownRestSubsystem>()->IsAsleep()) return false;
        TestTrue(TEXT("The guest stays"),S.Miso->Routine->HasGuest() && !Copy->IsHidden());
        CheckPlace(*this,P,1,TEXT("Miso"));
        TestTrue(TEXT("The other still fishes"),P[2].Player()->GetAbilitySystemComponent()->HasMatchingGameplayTag(TownTags::Fishing) &&
            P[2].Get<UTownInteractionSubsystem>()->ActivePoint(P[2].Player()) && P[2].PC()->GetViewTarget()==P[2].Player());
        for (int32 I=1;I<3;++I)
        {
            TestTrue(TEXT("Nobody's screen is dark"),!P[I].PC()->PlayerCameraManager->bEnableFading || P[I].PC()->PlayerCameraManager->FadeAmount<.05f);
        }
        P[2].Get<UTownInteractionSubsystem>()->CancelFor(P[2].Player());
        P[2].Get<UTownInteractionSubsystem>()->ToggleTool(P[2].Player(),0);
        return true;
    });
    // The way out is never locked. The way in is.
    Go({1},NAME_None);
    Step(TEXT("Back behind the door"),[this,Party,Scene,&P,&S]
    {
        TestTrue(TEXT("The room is gone"),!P[0].Get<UTownRoomSubsystem>()->GridOf(TEXT("Miso")) && !P[1].Get<UTownRoomSubsystem>()->GridOf(TEXT("Miso")) &&
            !S.Miso->Routine->HasGuest() && S.Miso->IsHidden());
        return TestTrue(TEXT("At the door"),AtDoor(P,1,TEXT("Miso")));
    });
    Settle();
    Step(TEXT("Knocks"),[Party,&P]{ if (P[1].PC()->IsInputKeyDown(EKeys::F)) return false; Tap(P[1],EKeys::F); return true; });
    Step(TEXT("Nobody wakes a sleeper"),[this,Party,Scene,&P,&S]
    {
        if (const auto* Leaf=ATownDoorLeaf::Find(*Front(P[2],TEXT("Miso")))) S.bRattled|=Leaf->IsRattling();
        if (!S.bRattled || !Said(P[1]).Contains(TEXT("자고 있어요"))) return false;
        TestTrue(TEXT("Outside"),Where(P[1]).IsNone() && !P[1].Get<UTownRoomSubsystem>()->IsChangingRooms());
        P[0].Get<UTownClockSubsystem>()->SkipTo(ETownPhase::Morning);
        P[0].Get<UTownRoutineSubsystem>()->Send(*S.Miso,ETownErrand::Home,true);
        P[0].Get<UTownRoutineSubsystem>()->Send(*S.Toto,ETownErrand::Stroll,true);
        S.Toto->Routine->Arrive(ETownStance::Idle,1e9,NAME_None);
        return TestTrue(TEXT("At an empty house"),AtDoor(P,1,TEXT("Toto")));
    });
    Settle();
    Step(TEXT("Knocks there"),[Party,&P]{ if (P[1].PC()->IsInputKeyDown(EKeys::F)) return false; Tap(P[1],EKeys::F); return true; });
    Step(TEXT("Nobody in, no invitation"),[this,Party,&P]
    {
        if (!Said(P[1]).Contains(TEXT("집이 비었어요"))) return false;
        TestTrue(TEXT("Outside"),Where(P[1]).IsNone());
        // The guest's own friendship, from another island.
        P[1].Player()->Friendship->Invite(TEXT("Toto"));
        return true;
    });
    Settle();
    Step(TEXT("With an invitation"),[Party,&P]{ if (P[1].PC()->IsInputKeyDown(EKeys::F)) return false; Tap(P[1],EKeys::F); return true; });
    Step(TEXT("The door swings for everybody"),[this,Party,Scene,&P,&S]
    {
        if (const auto* Leaf=ATownDoorLeaf::Find(*Front(P[2],TEXT("Toto")))) S.bSwung|=Leaf->Opening()>.9f;
        if (!Is(P[1],TEXT("Toto"))) return false;
        TestTrue(TEXT("Seen from outside"),S.bSwung);
        TestTrue(TEXT("Nobody is copied into the house"),!S.Toto->Routine->HasGuest());
        return true;
    });
    Go({1},NAME_None);

    // Two at once, and the resident goes out while they are there.
    Go({1,2},TEXT("Miso"));
    Step(TEXT("In one room"),[this,Party,Scene,&P,&S]
    {
        const auto* Other=See(P[1],P[2]);
        TestTrue(TEXT("Side by side"),Other && FVector::Dist2D(Other->GetActorLocation(),P[1].Player()->GetActorLocation())>90. &&
            FVector::Dist2D(Other->GetActorLocation(),P[1].Player()->GetActorLocation())<700.);
        S.bSwung=false;
        return true;
    });
    // Not every walk that comes to mind leads somewhere.
    Step(TEXT("Miso has to go"),[this,Party,Scene,&P,&S]
    {
        return P[0].Get<UTownRoutineSubsystem>()->Send(*S.Miso,ETownErrand::Stroll) && TestFalse(TEXT("No longer a host"),S.Miso->Routine->HasGuest());
    });
    Step(TEXT("Miso is out"),[this,Party,Scene,&P,&S]
    {
        // Seen leaving by the guests' computers too, although they are indoors.
        const auto* Copy=Named<ATownNPCCharacter>(P[1],S.Miso->GetName());
        if (const auto* Leaf=ATownDoorLeaf::Find(*Front(P[1],TEXT("Miso")))) S.bSwung|=Leaf->Opening()>.9f;
        if (!S.bSwung || FVector::Dist2D(Copy->GetActorLocation(),P[1].Player()->GetActorLocation())<20000.) return false;
        CheckPlace(*this,P,1,TEXT("Miso"));
        CheckPlace(*this,P,2,TEXT("Miso"));
        return true;
    });
    Go({2},NAME_None);
    Step(TEXT("One stays"),[this,Party,&P]{ CheckPlace(*this,P,1,TEXT("Miso")); return TestTrue(TEXT("The room stays too"),P[0].Get<UTownRoomSubsystem>()->IsOccupied(TEXT("Miso"))); });
    Go({1},NAME_None);

    Go({1,2},TEXT("Boutique"));
    Go({1,2},NAME_None);
    Go({1,2},TEXT("Office"));
    Go({1,2},NAME_None);
    // The museum and its galleries.
    Step(TEXT("Something to see"),[this,Party,&P]
    {
        return TestTrue(TEXT("Donated"),P[0].Get<UTownMuseumSubsystem>()->Restore({TownItems::Apple,TEXT("Fruit.Peach"),TownItems::Stone}));
    });
    Go({1,2},Hall);
    Step(TEXT("In the hall"),[this,Party,&P]
    {
        const auto Mine=Exhibits(P[1]);
        TestTrue(FString::Printf(TEXT("%d exhibits alike"),Mine.Num()),Mine==Exhibits(P[2]));
        return true;
    });
    Go({1},TEXT("MuseumFruit"));
    Step(TEXT("The fruit gallery"),[this,Party,&P]
    {
        int32 Seen=0;
        const auto* Level=P[1].Get<UTownRoomSubsystem>()->CurrentGrid()->GetLevel();
        for (TActorIterator<ATownExhibit> It(P[1].World());It;++It)
            if (It->GetLevel()==Level && !It->Item.IsNone())
            {
                TestTrue(It->Item.ToString(),It->Model->IsVisible()==P[0].Get<UTownMuseumSubsystem>()->Has(It->Item));
                Seen+=It->Model->IsVisible();
            }
        TestEqual(TEXT("Apple and peach"),Seen,2);
        return TestNotNull(TEXT("In front of one"),Stand(P,1,ETownAction::Look,[Level](const AActor& Owner){ return Owner.GetLevel()==Level; }));
    });
    Settle();
    Step(TEXT("Looks closer"),[Party,&P]{ if (P[1].PC()->IsInputKeyDown(EKeys::F)) return false; Tap(P[1],EKeys::F); return true; });
    Step(TEXT("Reads the card"),[this,Party,&P]
    {
        const auto* Point=P[1].Get<UTownInteractionSubsystem>()->ActivePoint(P[1].Player());
        if (!Point || P[1].PC()->IsInputKeyDown(EKeys::F)) return false;
        TestTrue(TEXT("A card"),Point->Action==ETownAction::Look && !Point->Dialogue.IsEmpty());
        Tap(P[1],EKeys::F);
        return true;
    });
    Step(TEXT("Done reading"),[Party,&P]{ return !P[1].Get<UTownInteractionSubsystem>()->ActivePoint(P[1].Player()) && !P[0].Get<UTownInteractionSubsystem>()->ActivePoint(See(P[0],P[1])); });
    Go({1},Hall);
    Go({1},NAME_None);
    Go({2},NAME_None);

    // The host's shop: nothing to manage.
    Step(TEXT("A shop"),[this,Party,&P]
    {
        return TestTrue(TEXT("Founded"),P[0].Get<UTownBusinessSubsystem>()->Found(P[0].Player(),TownTrades::All()[0].Id,TEXT("사과 가게"))==ETownBusinessResult::Ok);
    });
    Settle();
    Go({1},Shop);
    Step(TEXT("At the counter"),[this,Party,&P]
    {
        for (int32 I=0;I<2;++I)
        {
            int32 Counters=0;
            for (TActorIterator<ATownCounter> It(P[I].World());It;++It) ++Counters;
            TestEqual(TEXT("One counter"),Counters,1);
        }
        TestTrue(TEXT("By its name"),P[1].Get<UTownRoomSubsystem>()->RoomTitle().ToString().Contains(TEXT("사과 가게")));
        TestTrue(TEXT("Nothing to run here"),!P[1].Get<UTownBusinessSubsystem>()->IsAtShop(P[1].Player()) && !P[0].Get<UTownBusinessSubsystem>()->IsAtShop(See(P[0],P[1])) &&
            !P[0].Get<UTownBusinessSubsystem>()->IsAtShop(P[0].Player()));
        return true;
    });
    Go({1},NAME_None);

    // Gone from inside.
    Step(TEXT("Miso comes home"),[this,Party,Scene,&P,&S]{ return TestTrue(TEXT("In"),P[0].Get<UTownRoutineSubsystem>()->Send(*S.Miso,ETownErrand::Home,true)); });
    Go({1},TEXT("Miso"));
    Go({2},Home);
    Step(TEXT("Leaves from inside"),[Party,&P]{ P[1].Session()->Leave(); return true; });
    Step(TEXT("On the own island"),[this,Party,&P]
    {
        if (!P[1].AtHome() || P[0].Get<UTownRoomSubsystem>()->GridOf(TEXT("Miso"))) return false;
        TestTrue(TEXT("Outdoors there"),Where(P[1]).IsNone() && P[1].PC()->GetViewTarget()==P[1].Player());
        TestTrue(TEXT("The others stay"),Is(P[0],TEXT("Player")) && Is(P[2],TEXT("Player")));
        return true;
    });
    Step(TEXT("The host closes"),[Party,&P]{ P[0].Session()->Close(); return true; });
    Step(TEXT("Everybody at home"),[this,Party,&P]
    {
        if (!P[2].AtHome() || P[0].Session()->IsOpen()) return false;
        TestTrue(TEXT("Outdoors there"),Where(P[2]).IsNone() && P[2].PC()->GetViewTarget()==P[2].Player());
        TestTrue(TEXT("The host goes on"),Is(P[0],TEXT("Player")) && P[0].Get<UTownDecorationSubsystem>()->IsAvailable() && Furniture(P[0],TEXT("Player"))==3);
        return true;
    });
    Step(TEXT("Alone at the door"),[this,Party,&P]{ TestTrue(TEXT("Exit"),AtDoor(P,0,NAME_None)); P[0].Get<UTownInteractionSubsystem>()->Advance(P[0].Player()); return true; });
    Step(TEXT("Out again"),[this,Party,&P]
    {
        if (!Is(P[0],NAME_None)) return false;
        return TestTrue(TEXT("Every room is closed"),!P[0].Get<UTownRoomSubsystem>()->GridOf(TEXT("Player")) && P[0].Get<UTownDecorationSubsystem>()->Snapshot().Rooms.FindRef(TEXT("Player")).Furniture.Num()==3);
    });
    CloseWindows(this,Party);
    return true;
}
#endif
