#include "Town/Session/TownVisitSubsystem.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
#include "AbilitySystemComponent.h"
#include "Core/Audio/TownFeedback.h"
#include "Core/GAS/TownInteractAbility.h"
#include "Core/Interaction/TownInteractionPoint.h"
#include "Core/Interaction/TownInteractionSubsystem.h"
#include "Core/Inventory/TownInventoryComponent.h"
#include "Core/Time/TownClockSubsystem.h"
#include "Core/Wallet/TownWalletComponent.h"
#include "Editor.h"
#include "Engine/GameInstance.h"
#include "Engine/LocalPlayer.h"
#include "EngineUtils.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerState.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/AutomationTest.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "NPC/Character/TownNPCCharacter.h"
#include "Object/Building/TownDoor.h"
#include "Player/Character/TownPlayerCharacter.h"
#include "Player/Decoration/TownDecorator.h"
#include "Player/Input/TownController.h"
#include "Settings/LevelEditorPlaySettings.h"
#include "Tests/AutomationEditorCommon.h"
#include "Town/Decoration/TownDecorationSubsystem.h"
#include "Town/Environment/TownGrid.h"
#include "Town/Environment/TownIslandSubsystem.h"
#include "Town/Environment/TownWalkMap.h"
#include "Town/Harvest/TownHarvestSubsystem.h"
#include "Town/Housing/TownRoomSubsystem.h"
#include "Town/Museum/TownMuseumSubsystem.h"
#include "Town/Save/TownOrchardSave.h"
#include "Town/Save/TownSaveClaims.h"
#include "Town/Session/TownSessionSubsystem.h"
#include "Town/Shop/TownShopSubsystem.h"

namespace TownVisitTest
{
// One window of the game. Its world changes with every trip, the window stays.
struct FWindow
{
    TWeakObjectPtr<UGameInstance> Game;
    FString Slot;
    int32 Seed=0;
    FTownIslandRecord Island;

    UWorld* World() const { return Game.IsValid() ? Game->GetWorld() : nullptr; }
    ATownController* PC() const { return World() ? Cast<ATownController>(Game->GetFirstLocalPlayerController(World())) : nullptr; }
    ATownPlayerCharacter* Player() const { return PC() ? PC()->GetPawn<ATownPlayerCharacter>() : nullptr; }
    template<typename T> T* Get() const { return World()->GetSubsystem<T>(); }
    UTownSessionSubsystem* Session() const { return Game->GetSubsystem<UTownSessionSubsystem>(); }
    const UTownOrchardSave* Disk() const { return Cast<UTownOrchardSave>(UGameplayStatics::LoadGameFromSlot(Slot,0)); }
    bool AtHome() const
    {
        return Player() && Player()->HasActorBegunPlay() && World()->GetNetMode()!=NM_Client && !World()->bIsTearingDown &&
            World()->GetTimeSeconds()>.6 && !Get<UTownVisitSubsystem>()->IsAway();
    }
    bool Away() const
    {
        return Player() && World()->GetNetMode()==NM_Client && Get<UTownVisitSubsystem>()->IsAway() && !Get<UTownVisitSubsystem>()->IsArriving();
    }
};

struct FParty
{
    FString Slot=TEXT("Visit_")+FGuid::NewGuid().ToString();
    TArray<FWindow> Windows;
    FString Address;
    FString OldCommands;
    FVector Direction=FVector::ZeroVector;
    FKey Key;
    FVector From=FVector::ZeroVector;
    double Since=0;
    double HostFast=0,OtherFast=0;
    FTownFurnishing Chair;
    FWindow& operator[](int32 I) { return Windows[I]; }
};

bool SameIsland(const FTownIslandRecord& A,const FTownIslandRecord& B)
{
    return FTownIslandRecord::StaticStruct()->CompareScriptStruct(&A,&B,0);
}

// The character of somebody else, seen in this window.
ATownPlayerCharacter* See(const FWindow& In,const FWindow& Whom)
{
    const auto* State=Whom.Player() ? Whom.Player()->GetPlayerState() : nullptr;
    for (TActorIterator<ATownPlayerCharacter> It(In.World());State && It;++It)
        if (It->GetPlayerState() && It->GetPlayerState()->GetPlayerId()==State->GetPlayerId()) return *It;
    return nullptr;
}

void Press(const FWindow& Window,FKey Key,bool bDown)
{
    Window.PC()->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),Key,bDown ? IE_Pressed : IE_Released,FPlatformTime::Cycles64()));
}

int32 People(const FWindow& Window)
{
    int32 Count=0;
    for (TActorIterator<ATownPlayerCharacter> It(Window.World());It;++It) ++Count;
    return Count;
}
}

// Repeats a step until it is done. Anything slower than the limit is a failure with that name.
DEFINE_LATENT_AUTOMATION_COMMAND_FOUR_PARAMETER(FTownGuestStep,FAutomationTestBase*,Test,FString,Name,double,Started,TFunction<bool()>,Step);
bool FTownGuestStep::Update()
{
    if (Test->HasAnyErrors()) return true;
    if (Started<=0)
    {
        Started=FPlatformTime::Seconds();
        UE_LOG(LogTemp,Display,TEXT("Visit step: %s"),*Name);
    }
    if (Step()) return true;
    if (FPlatformTime::Seconds()-Started<30) return false;
    Test->AddError(Name+TEXT(" took too long"));
    return true;
}

// Opens this many windows, each at home on an island of its own, and opens the first island to visitors.
static TSharedPtr<TownVisitTest::FParty> OpenWindows(FAutomationTestBase* Test,int32 Count)
{
    using namespace TownVisitTest;
    if (!FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()).Contains(TEXT("/Saved/DecorQA/")))
    {
        Test->AddError(TEXT("Run through Tools/Dev/test.ps1. This test never touches the player's own folder."));
        return nullptr;
    }
    auto Party=MakeShared<FParty>();
    // Never listens to other computers.
    Party->OldCommands=FCommandLine::Get();
    FCommandLine::Append(TEXT(" -multihome=127.0.0.1"));
    UTownOrchardSaveSubsystem::TestSlot=Party->Slot;
    FAutomationEditorCommonUtils::LoadMap(FPaths::ProjectContentDir()/TEXT("SubProject/Town/Orchard/L_Orchard.umap"));
    auto* Settings=DuplicateObject(GetDefault<ULevelEditorPlaySettings>(),GetTransientPackage());
    Settings->SetPlayNetMode(EPlayNetMode::PIE_Standalone);
    Settings->SetRunUnderOneProcess(true);
    Settings->SetPlayNumberOfClients(Count);
    Settings->bLaunchSeparateServer=false;
    FRequestPlaySessionParams Params;
    Params.EditorPlaySettings=Settings;
    GEditor->RequestPlaySession(Params);
    ADD_LATENT_AUTOMATION_COMMAND(FTownGuestStep(Test,TEXT("Opening the windows"),0.,[Party,Count]
    {
        Party->Windows.Reset();
        for (const auto& Context : GEngine->GetWorldContexts())
            if (Context.WorldType==EWorldType::PIE && Context.OwningGameInstance)
                Party->Windows.Add({Context.OwningGameInstance.Get()});
        if (Party->Windows.Num()!=Count) return false;
        for (const auto& Window : Party->Windows) if (!Window.AtHome()) return false;
        return true;
    }));
    ADD_LATENT_AUTOMATION_COMMAND(FTownGuestStep(Test,TEXT("Settling in"),0.,[Test,Party,Count]
    {
        auto& P=*Party;
        for (int32 I=0;I<Count;++I)
        {
            auto& Window=P[I];
            Window.Slot=Window.Game->GetSubsystem<UTownSaveClaims>()->Claim(P.Slot);
            Window.Player()->Wallet->Restore(100+I);
            Window.Player()->Inventory->TryAdd(TownItems::Apple,3);
            // Everybody's own island and calendar are different.
            Test->TestTrue(TEXT("Island"),Window.Get<UTownIslandSubsystem>()->Restore(2027+I));
            Window.Get<UTownClockSubsystem>()->Restore(I ? 1300.+I : 20000.,I ? UTownClockSubsystem::LegacyDate() : FDateTime(2026,10,5));
            Window.Seed=2027+I;
        }
        TSet<FString> Names;
        for (const auto& Window : P.Windows) Names.Add(Window.Slot);
        Test->TestTrue(TEXT("Every window has its own file"),Names.Num()==Count && P[0].Slot==P.Slot);
        // Furniture and a path, so that guests have something to see.
        auto& Host=P[0];
        auto* Layout=Host.Get<UTownDecorationSubsystem>();
        Host.Player()->Inventory->TryAdd(TownItems::Chair,2);
        const auto* Grid=Layout->IslandGrid();
        const FIntPoint First=Grid->EditableStart();
        int32 Put=0;
        for (int32 Cell=0;Cell<Grid->Editable.X*Grid->Editable.Y && Put<2;++Cell)
        {
            const FIntPoint At=First+FIntPoint(Cell%Grid->Editable.X,Cell/Grid->Editable.X);
            if (!Put)
            {
                P.Chair={TownItems::Chair,At,1};
                Put+=Layout->Place(Host.Player(),Host.Player()->Inventory->FindSlot(TownItems::Chair),P.Chair)==ETownEditResult::Ok;
            }
            else Put+=Layout->IslandPiece(At).Item.IsNone() && Layout->Paint(At,ETownPath::Deck)==ETownEditResult::Ok;
        }
        Test->TestEqual(TEXT("Chair and path"),Put,2);
        Test->TestTrue(TEXT("Opened"),Host.Session()->Open(17777) && Host.Session()->IsOpen() && Host.Session()->Port()>0);
        Test->TestFalse(TEXT("Opened once"),Host.Session()->Open(17777));
        P.Address=FString::Printf(TEXT("127.0.0.1:%d"),Host.Session()->Port());
        P.Since=FPlatformTime::Seconds();
        return true;
    }));
    return Party;
}

static void CloseWindows(FAutomationTestBase* Test,TSharedPtr<TownVisitTest::FParty> Party)
{
    ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
    ADD_LATENT_AUTOMATION_COMMAND(FDelayedFunctionLatentCommand([Party]
    {
        UTownOrchardSaveSubsystem::TestSlot.Reset();
        FCommandLine::Set(*Party->OldCommands);
    },.5f));
}

// Sends a guest over. The island on disk is remembered as it was on the way out.
static bool Visit(TownVisitTest::FParty& P,int32 Who)
{
    return P[Who].Session()->Join(P.Address);
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTownGuestTest,"SubProject.Multiplayer.VisitPIE",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FTownGuestTest::RunTest(const FString& Parameters)
{
    using namespace TownVisitTest;
    const auto Party=OpenWindows(this,3);
    if (!Party) return false;
    auto& P=*Party;
    const auto Step=[this](const TCHAR* Name,TFunction<bool()> Do){ ADD_LATENT_AUTOMATION_COMMAND(FTownGuestStep(this,Name,0.,MoveTemp(Do))); };
    Step(TEXT("Leaving home"),[this,Party,&P]
    {
        // The first saves are written within half a second.
        if (FPlatformTime::Seconds()-P.Since<1.) return false;
        TestFalse(TEXT("Not an address"),P[1].Session()->Join(TEXT("L_Orchard?listen")) || P[1].Session()->Join(TEXT("")) ||
            P[1].Session()->Join(TEXT("L_Orchard")));
        TestTrue(TEXT("On the way"),Visit(P,1) && Visit(P,2));
        return true;
    });
    Step(TEXT("Arriving"),[Party,&P]{ return P[1].Away() && P[2].Away() && See(P[0],P[1]) && See(P[2],P[1]) && See(P[1],P[0]); });
    Step(TEXT("The host's island"),[this,Party,&P]
    {
        auto* HostClock=P[0].Get<UTownClockSubsystem>();
        for (int32 I=1;I<3;++I)
        {
            auto& Guest=P[I];
            TestEqual(TEXT("Seed"),Guest.Get<UTownIslandSubsystem>()->Seed(),2027);
            const auto* Clock=Guest.Get<UTownClockSubsystem>();
            TestTrue(TEXT("The host's date and time"),Clock->Epoch()==HostClock->Epoch() && FMath::Abs(Clock->Elapsed()-HostClock->Elapsed())<1.);
            // Scenery of a seeded island stands in the same places.
            const auto& Mine=Guest.Get<UTownIslandSubsystem>()->Plan().Sites;
            TestTrue(TEXT("The same places"),!Mine.IsEmpty() && Mine.OrderIndependentCompareEqual(P[0].Get<UTownIslandSubsystem>()->Plan().Sites));
            TestTrue(TEXT("Furniture"),Guest.Get<UTownDecorationSubsystem>()->IslandPiece(P.Chair.Cell)==P.Chair);
            TestTrue(TEXT("Path"),Guest.Get<UTownDecorationSubsystem>()->Snapshot().Paths.OrderIndependentCompareEqual(P[0].Get<UTownDecorationSubsystem>()->Snapshot().Paths));
            TestTrue(TEXT("Own belongings"),Guest.Player()->Wallet->Balance()==100+I && Guest.Player()->Inventory->Count(TownItems::Apple)==3);
            TestTrue(TEXT("Away from the others"),FVector::Dist2D(Guest.Player()->GetActorLocation(),P[0].Player()->GetActorLocation())>60. &&
                FVector::Dist2D(P[1].Player()->GetActorLocation(),P[2].Player()->GetActorLocation())>60.);
            // The way home was written just before the trip.
            Guest.Island=Guest.Disk()->Island;
            TestTrue(TEXT("Our own island is in the file"),Guest.Island.IslandSeed==Guest.Seed && Guest.Island.FirstDate==UTownClockSubsystem::LegacyDate());
            // Residents stand where the host has them.
            TMap<FString,FVector> There;
            for (TActorIterator<ATownNPCCharacter> It(P[0].World());It;++It) There.Add(It->GetName(),It->GetActorLocation());
            int32 Strays=0;
            for (TActorIterator<ATownNPCCharacter> It(Guest.World());It;++It)
                Strays+=!There.Contains(It->GetName()) || FVector::Dist2D(There[It->GetName()],It->GetActorLocation())>30.;
            TestEqual(TEXT("Residents out of place"),Strays,0);
        }
        // A straight way of eight tiles for the run.
        FTownWalkMap Map;
        Map.Build(*P[0].World(),*P[0].Get<UTownDecorationSubsystem>()->IslandGrid(),*P[0].Get<UTownDecorationSubsystem>());
        const FIntPoint Cell=Map.CellAt(P[1].Player()->GetActorLocation());
        struct FWay { FKey Key; FIntPoint Tile; FVector Direction; };
        const FWay Ways[]={{EKeys::W,{0,-1},{1,0,0}},{EKeys::S,{0,1},{-1,0,0}},{EKeys::D,{1,0},{0,1,0}},{EKeys::A,{-1,0},{0,-1,0}}};
        for (const auto& Way : Ways)
        {
            bool bClear=true;
            for (int32 I=1;I<=8;++I)
            {
                const FIntPoint Next=Cell+Way.Tile*I;
                bClear=bClear && Map.IsOpen(Next) && !P[0].World()->OverlapAnyTestByObjectType(Map.Center(Next)+FVector(0,0,95),FQuat::Identity,ECC_Pawn,FCollisionShape::MakeSphere(45));
            }
            if (!bClear) continue;
            P.Key=Way.Key;
            P.Direction=Way.Direction;
            break;
        }
        return TestTrue(TEXT("Room to run"),P.Key.IsValid());
    });
    for (const bool bRun : {false,true})
    {
        Step(bRun ? TEXT("Running") : TEXT("Walking"),[this,Party,&P,bRun]
        {
            if (bRun) Press(P[1],EKeys::LeftShift,true);
            Press(P[1],P.Key,true);
            P.From=P[1].Player()->GetActorLocation();
            P.Since=FPlatformTime::Seconds();
            P.HostFast=P.OtherFast=0;
            return true;
        });
        Step(TEXT("On the move"),[this,Party,&P,bRun]
        {
            P.HostFast=FMath::Max(P.HostFast,See(P[0],P[1])->GetVelocity().Size2D());
            P.OtherFast=FMath::Max(P.OtherFast,See(P[2],P[1])->GetVelocity().Size2D());
            if (FPlatformTime::Seconds()-P.Since<(bRun ? .7 : .8)) return false;
            Press(P[1],P.Key,false);
            if (bRun) Press(P[1],EKeys::LeftShift,false);
            P.Since=FPlatformTime::Seconds();
            return true;
        });
        Step(TEXT("Standing still"),[this,Party,&P,bRun]
        {
            if (FPlatformTime::Seconds()-P.Since<.8) return false;
            const double Pace=bRun ? 340.*1.56 : 340.;
            AddInfo(FString::Printf(TEXT("%s: host saw %.0f, the other guest %.0f"),bRun ? TEXT("Run") : TEXT("Walk"),P.HostFast,P.OtherFast));
            TestTrue(TEXT("The host sees the pace"),FMath::Abs(P.HostFast-Pace)<30.);
            TestTrue(TEXT("The other guest sees the pace"),FMath::Abs(P.OtherFast-Pace)<30.);
            const FVector Here=P[1].Player()->GetActorLocation();
            TestTrue(TEXT("Moved"),FVector::DotProduct(Here-P.From,P.Direction)>150.);
            TestTrue(TEXT("In the same place everywhere"),FVector::Dist2D(Here,See(P[0],P[1])->GetActorLocation())<15. &&
                FVector::Dist2D(Here,See(P[2],P[1])->GetActorLocation())<25.);
            return true;
        });
    }
    Step(TEXT("The host walks"),[Party,&P]
    {
        P.From=P[0].Player()->GetActorLocation();
        P[0].Player()->AddMovementInput(-P.Direction);
        P[0].Player()->AddMovementInput(P.Direction*2.);
        P.Since=FPlatformTime::Seconds();
        return true;
    });
    Step(TEXT("Guests see the host"),[this,Party,&P]
    {
        if (FPlatformTime::Seconds()-P.Since<.5) { P[0].Player()->AddMovementInput(P.Direction); return false; }
        if (FPlatformTime::Seconds()-P.Since<1.3) return false;
        const FVector Here=P[0].Player()->GetActorLocation();
        TestTrue(TEXT("The host moved"),FVector::Dist2D(Here,P.From)>40.);
        for (int32 I=1;I<3;++I) TestTrue(TEXT("Seen by a guest"),FVector::Dist2D(Here,See(P[I],P[0])->GetActorLocation())<25.);
        return true;
    });
    Step(TEXT("Hands off"),[this,Party,&P]
    {
        auto& Guest=P[1];
        auto* User=Guest.Player();
        auto* Actions=Guest.Get<UTownInteractionSubsystem>();
        const auto Before=User->Inventory->Snapshot();
        const auto Stand=[&](const FWindow& In,ATownCharacterBase* Who)
        {
            // Close to everything on the island, one thing after another.
            int32 Usable=0;
            for (TObjectIterator<UTownInteractionPoint> It;It;++It)
                if (It->GetWorld()==In.World()) Usable+=In.Get<UTownInteractionSubsystem>()->CheckInteraction(Who,*It)==ETownInteractionResult::Available ||
                    In.Get<UTownInteractionSubsystem>()->StartInteraction(Who,*It).IsValid();
            return Usable;
        };
        TestTrue(TEXT("A visitor on both sides"),User->IsVisitor() && See(P[0],P[1])->IsVisitor() && !P[0].Player()->IsVisitor());
        User->InteractionRange=See(P[0],P[1])->InteractionRange=100000;
        TestEqual(TEXT("Nothing to use here"),Stand(Guest,User),0);
        TestEqual(TEXT("Nothing to use on the host"),Stand(P[0],See(P[0],P[1])),0);
        TestTrue(TEXT("No prompt"),Actions->GetPrompt(User).IsEmpty() && !Actions->FindNearest(User));
        TestFalse(TEXT("Cannot drop"),Guest.Get<UTownHarvestSubsystem>()->PutDown(User,User->Inventory->FindSlot(TownItems::Apple)));
        TestTrue(TEXT("Cannot order"),Guest.Get<UTownShopSubsystem>()->Order(User,TownItems::Chair)==ETownTradeResult::Closed);
        TestTrue(TEXT("Cannot donate"),Guest.Get<UTownMuseumSubsystem>()->Donate(User,TownItems::Apple)!=ETownDonation::Ok);
        auto* Layout=Guest.Get<UTownDecorationSubsystem>();
        TestTrue(TEXT("Cannot edit"),Layout->Take(User,P.Chair.Cell)==ETownEditResult::Unavailable && Layout->Rotate(P.Chair.Cell)==ETownEditResult::Unavailable &&
            Layout->Paint(P.Chair.Cell+FIntPoint(1,0),ETownPath::Stone)==ETownEditResult::Unavailable);
        Press(Guest,EKeys::B,true); Press(Guest,EKeys::B,false);
        Press(Guest,EKeys::F,true); Press(Guest,EKeys::F,false);
        TestFalse(TEXT("No decorating"),Guest.PC()->Decorator()->Begin(Guest.PC()) || Guest.PC()->IsDecorating());
        TestTrue(TEXT("The bag is as it was"),User->Inventory->Snapshot()==Before);
        TestTrue(TEXT("The host's chair stands"),P[0].Get<UTownDecorationSubsystem>()->IslandPiece(P.Chair.Cell)==P.Chair);
        // The host goes on as always, and something of the guest's own changes.
        auto* HostLayout=P[0].Get<UTownDecorationSubsystem>();
        TestTrue(TEXT("The host still edits"),HostLayout->Take(P[0].Player(),P.Chair.Cell)==ETownEditResult::Ok);
        P[0].Get<UTownClockSubsystem>()->SkipTo(ETownPhase::Morning);
        User->Wallet->Earn(5000);
        P.Since=FPlatformTime::Seconds();
        return true;
    });
    Step(TEXT("News"),[this,Party,&P]
    {
        if (FPlatformTime::Seconds()-P.Since<1.2) return false;
        const auto* Clock=P[0].Get<UTownClockSubsystem>();
        for (int32 I=1;I<3;++I)
        {
            TestTrue(TEXT("Guests follow a skip"),FMath::Abs(P[I].Get<UTownClockSubsystem>()->Elapsed()-Clock->Elapsed())<1. &&
                P[I].Get<UTownClockSubsystem>()->Phase()==ETownPhase::Morning);
            TestTrue(TEXT("Guests see the change"),P[I].Get<UTownDecorationSubsystem>()->IslandPiece(P.Chair.Cell).Item.IsNone());
        }
        const auto* Disk=P[1].Disk();
        TestTrue(TEXT("The guest's money is saved"),Disk && Disk->Personal.Coins==5101 && Disk->Version==UTownOrchardSave::CurrentVersion);
        TestTrue(TEXT("The guest's island is untouched"),Disk && SameIsland(Disk->Island,P[1].Island));
        const auto* Host=P[0].Disk();
        TestTrue(TEXT("The host keeps its own"),Host && Host->Personal.Coins==100 && Host->Island.IslandSeed==2027);
        // The host goes inside. Only one house is open at a time, and guests stay out.
        auto& Home=P[0];
        for (TActorIterator<ATownDoor> It(Home.World());It;++It)
            if (!It->bExit && It->Address==TEXT("Player"))
            {
                P.From=It->Landing();
                P.From.Z=Home.Player()->GetActorLocation().Z;
                Home.Player()->TeleportTo(P.From,FRotator::ZeroRotator);
                auto* Actions=Home.Get<UTownInteractionSubsystem>();
                TestTrue(TEXT("In through the door"),Actions->CompleteInteraction(Actions->StartInteraction(Home.Player(),It->Point)));
            }
        return true;
    });
    Step(TEXT("The host at home"),[Party,&P]
    {
        const auto* Rooms=P[0].Get<UTownRoomSubsystem>();
        return Rooms->CurrentAddress()==TEXT("Player") && !Rooms->IsChangingRooms();
    });
    Step(TEXT("The guests outside"),[this,Party,&P]
    {
        for (int32 I=1;I<3;++I)
        {
            const auto* Host=See(P[I],P[0]);
            // Leaving view takes the engine a few seconds.
            if (Host && FVector::Dist2D(Host->GetActorLocation(),P.From)<5000.) return false;
        }
        for (int32 I=1;I<3;++I)
            TestTrue(TEXT("Still on the island"),P[I].Away() && See(P[0],P[I]) && P[I].Get<UTownRoomSubsystem>()->CurrentAddress().IsNone() &&
                P[I].PC()->GetViewTarget()==P[I].Player());
        P.From=P[2].Player()->GetActorLocation();
        Press(P[2],P.Key,true);
        P.Since=FPlatformTime::Seconds();
        return true;
    });
    Step(TEXT("A walk without the host"),[this,Party,&P]
    {
        if (FPlatformTime::Seconds()-P.Since<.5) return false;
        Press(P[2],P.Key,false);
        if (FPlatformTime::Seconds()-P.Since<1.2) return false;
        const FVector Here=P[2].Player()->GetActorLocation();
        TestTrue(TEXT("Walks"),FVector::Dist2D(Here,P.From)>60. && FVector::Dist2D(Here,See(P[0],P[2])->GetActorLocation())<15.);
        // Money from the last moment, and no time to save it.
        P[1].Player()->Wallet->Earn(7);
        P[1].Session()->Leave();
        return true;
    });
    Step(TEXT("Home again"),[Party,&P]{ return P[1].AtHome(); });
    Step(TEXT("Everything as it was"),[this,Party,&P]
    {
        const auto& Guest=P[1];
        const auto* Clock=Guest.Get<UTownClockSubsystem>();
        TestEqual(TEXT("Own island"),Guest.Get<UTownIslandSubsystem>()->Seed(),2028);
        TestTrue(TEXT("Own calendar"),Clock->Epoch()==UTownClockSubsystem::LegacyDate() && Clock->Elapsed()>=Guest.Island.Clock && Clock->Elapsed()<Guest.Island.Clock+60.);
        TestEqual(TEXT("Own money"),Guest.Player()->Wallet->Balance(),5108);
        TestTrue(TEXT("Hands on"),!Guest.Player()->IsVisitor());
        TestEqual(TEXT("The host sees one guest less"),P[0].World()->GetGameState()->PlayerArray.Num(),2);
        return true;
    });
    CloseWindows(this,Party);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTownGuestFullTest,"SubProject.Multiplayer.FullPIE",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FTownGuestFullTest::RunTest(const FString& Parameters)
{
    using namespace TownVisitTest;
    // The engine reports every refused and broken connection as an error.
    AddExpectedError(TEXT("BroadcastNetworkFailure"),EAutomationExpectedErrorFlags::Contains,0);
    const auto Party=OpenWindows(this,5);
    if (!Party) return false;
    auto& P=*Party;
    const auto Step=[this](const TCHAR* Name,TFunction<bool()> Do){ ADD_LATENT_AUTOMATION_COMMAND(FTownGuestStep(this,Name,0.,MoveTemp(Do))); };
    Step(TEXT("Three guests"),[this,Party,&P]
    {
        if (FPlatformTime::Seconds()-P.Since<1.) return false;
        return TestTrue(TEXT("On the way"),Visit(P,1) && Visit(P,2) && Visit(P,3));
    });
    Step(TEXT("A full island"),[Party,&P]
    {
        for (int32 I=1;I<4;++I) if (!P[I].Away()) return false;
        for (int32 I=0;I<4;++I) if (People(P[I])!=4) return false;
        return true;
    });
    Step(TEXT("A fifth person"),[this,Party,&P]
    {
        for (int32 I=0;I<4;++I)
            for (int32 J=0;J<I;++J)
                TestTrue(TEXT("Nobody stands in somebody else"),FVector::Dist2D(P[I].Player()->GetActorLocation(),P[J].Player()->GetActorLocation())>60.);
        for (int32 I=1;I<5;++I) P[I].Island=P[I].Disk()->Island;
        return TestTrue(TEXT("Knocks"),Visit(P,4));
    });
    Step(TEXT("Turned away"),[Party,&P]{ return !P[4].Session()->Notice().IsEmpty() && P[4].AtHome(); });
    Step(TEXT("Still four"),[this,Party,&P]
    {
        TestTrue(TEXT("The reason"),P[4].Session()->TakeNotice().ToString().Contains(TEXT("꽉")) && P[4].Session()->Notice().IsEmpty());
        TestEqual(TEXT("At home"),P[4].Get<UTownIslandSubsystem>()->Seed(),2031);
        TestEqual(TEXT("Guests and host"),P[0].World()->GetGameState()->PlayerArray.Num(),4);
        P[3].Session()->Leave();
        return true;
    });
    Step(TEXT("One leaves"),[Party,&P]{ return P[3].AtHome() && P[0].World()->GetGameState()->PlayerArray.Num()==3; });
    Step(TEXT("A place for the fifth"),[this,Party,&P]{ return TestTrue(TEXT("Knocks again"),Visit(P,4)); });
    Step(TEXT("Let in"),[Party,&P]{ return P[4].Away() && People(P[4])==4; });
    Step(TEXT("Leaves again"),[this,Party,&P]{ P[4].Session()->Leave(); return true; });
    Step(TEXT("Back home"),[Party,&P]{ return P[4].AtHome() && P[0].World()->GetGameState()->PlayerArray.Num()==3; });
    Step(TEXT("The first one returns"),[this,Party,&P]{ return TestTrue(TEXT("Knocks"),Visit(P,3)); });
    Step(TEXT("Together again"),[this,Party,&P]
    {
        if (!P[3].Away() || People(P[3])!=4) return false;
        TestEqual(TEXT("The host's island again"),P[3].Get<UTownIslandSubsystem>()->Seed(),2027);
        TestEqual(TEXT("With the same money"),P[3].Player()->Wallet->Balance(),103);
        // The host is gone from one moment to the next.
        P[1].Player()->Wallet->Earn(9);
        P[0].Session()->Close();
        return true;
    });
    Step(TEXT("The host is gone"),[Party,&P]{ return P[1].AtHome() && P[2].AtHome() && P[3].AtHome(); });
    Step(TEXT("Everybody at home"),[this,Party,&P]
    {
        for (int32 I=1;I<5;++I)
        {
            TestEqual(TEXT("Own island"),P[I].Get<UTownIslandSubsystem>()->Seed(),2027+I);
            TestTrue(TEXT("Own calendar"),P[I].Get<UTownClockSubsystem>()->Epoch()==UTownClockSubsystem::LegacyDate() && P[I].Get<UTownClockSubsystem>()->Elapsed()<1500.);
            TestEqual(TEXT("Own money"),P[I].Player()->Wallet->Balance(),I==1 ? 110 : 100+I);
            TestEqual(TEXT("Own apples"),P[I].Player()->Inventory->Count(TownItems::Apple),3);
            const auto* Disk=P[I].Disk();
            TestTrue(TEXT("Own file"),Disk && Disk->Island.IslandSeed==2027+I && Disk->Island.FirstDate==UTownClockSubsystem::LegacyDate());
            if (I<4) TestFalse(TEXT("They hear why"),P[I].Session()->TakeNotice().IsEmpty());
        }
        TestTrue(TEXT("The host plays on"),P[0].AtHome() && !P[0].Session()->IsOpen() && People(P[0])==1 &&
            P[0].Get<UTownIslandSubsystem>()->Seed()==2027 && P[0].Player()->Wallet->Balance()==100);
        return true;
    });
    CloseWindows(this,Party);
    return true;
}
#endif
