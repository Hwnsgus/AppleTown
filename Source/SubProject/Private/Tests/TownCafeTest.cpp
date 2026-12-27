#include "Business/Cafe/TownCafeSubsystem.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
#include "AbilitySystemComponent.h"
#include "Business/Cafe/TownBrewAbility.h"
#include "Business/Cafe/TownCafeStockComponent.h"
#include "Business/Employment/TownWorkRecordComponent.h"
#include "Core/GAS/TownInteractAbility.h"
#include "Core/Interaction/TownInteractionPoint.h"
#include "Core/Interaction/TownInteractionSubsystem.h"
#include "Core/Inventory/TownInventoryComponent.h"
#include "Core/Time/TownClockSubsystem.h"
#include "Core/Wallet/TownWalletComponent.h"
#include "Editor.h"
#include "Engine/LocalPlayer.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/AutomationTest.h"
#include "NPC/Character/TownNPCCharacter.h"
#include "NPC/Dialogue/TownDialogue.h"
#include "NPC/Schedule/TownRoutineSubsystem.h"
#include "NPC/TownNeighborSubsystem.h"
#include "Object/Building/TownCafe.h"
#include "Player/Character/TownPlayerCharacter.h"
#include "Player/Friendship/TownFriendshipComponent.h"
#include "Player/Input/TownController.h"
#include "Player/Working/TownCafeShift.h"
#include "Tests/AutomationEditorCommon.h"
#include "Town/Decoration/TownDecorationSubsystem.h"
#include "Town/Environment/TownGrid.h"
#include "Town/Save/TownOrchardSave.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTownCafeMenuTest,"SubProject.Cafe.Menu",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FTownCafeMenuTest::RunTest(const FString& Parameters)
{
    TArray<FName> Pictures{TEXT("DrinkOdd"),TEXT("CafeMug"),TEXT("CafeGlass"),TEXT("CafeCoffee"),TEXT("CafeTea"),
        TEXT("CafeApple"),TEXT("CafeMilk"),TEXT("CafeHoney"),TEXT("CafePetal")};
    for (const auto& Drink : TownCafe::Menu())
    {
        const FString Name=Drink.Id.ToString();
        TestTrue(Name+TEXT(" can be made one way"),Drink.Mix.IsReady() && TownCafe::Match(Drink.Mix)==&Drink && TownCafe::Find(Drink.Id)==&Drink);
        const FString Art=TownCafe::Art(Drink.Mix).ToString();
        Pictures.Add(*Art);
        TestNotNull(Name+TEXT(" has a cup"),LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/SubProject/Business/Cafe/SM_%s.SM_%s"),*Art,*Art)));
        TestTrue(Name+TEXT(" pays"),TownCafe::Pay(Drink,Drink.Mix,0)==Drink.Price && TownCafe::Pay(Drink,Drink.Mix,.8f)==Drink.Price+TownCafe::Tip);
        const FTownMix Odd{ETownCup::Glass,ETownBrew::Milk,ETownTopping::Petal};
        TestTrue(Name+TEXT(" may be replaced by a surprise"),TownCafe::Pay(Drink,Odd,1)==Drink.Price/2 && Drink.Price/2>0);
    }
    for (const FName Art : Pictures)
        TestNotNull(Art.ToString()+TEXT(" has a picture"),LoadObject<UTexture2D>(nullptr,*FString::Printf(TEXT("/Game/SubProject/Player/UI/Icons/T_%s.T_%s"),*Art.ToString(),*Art.ToString())));
    TestTrue(TEXT("Neat range"),!TownCafe::IsNeat(0) && !TownCafe::IsNeat(.69f) && TownCafe::IsNeat(.8f) && !TownCafe::IsNeat(1));

    auto* Stock=NewObject<UTownCafeStockComponent>();
    Stock->Refill(3);
    TestTrue(TEXT("Hold one cup once"),Stock->Reserve(1) && !Stock->Reserve(1) && Stock->Left()==11);
    TestTrue(TEXT("Give it back once"),Stock->Release(1) && !Stock->Release(1) && !Stock->Commit(1) && Stock->Left()==12);
    for (int32 I=0;I<12;++I) TestTrue(TEXT("Use a cup"),Stock->Reserve(I) && Stock->Commit(I) && !Stock->Commit(I));
    Stock->Refill(3);
    TestTrue(TEXT("Empty until the next quarter"),!Stock->Reserve(20) && Stock->Left()==0);
    Stock->Refill(4);
    TestTrue(TEXT("Fresh ingredients"),Stock->Left()==12);
    TestFalse(TEXT("Broken stock refused"),Stock->Restore({1,13}) || Stock->Restore({1,-1}));

    auto* Work=NewObject<UTownWorkRecordComponent>();
    for (int32 I=0;I<3;++I) Work->Served(TEXT("Miso"),I==0);
    TestTrue(TEXT("A regular after three cups"),Work->IsRegular(TEXT("Miso")) && !Work->IsRegular(TEXT("Toto")) && Work->Total()==3 && Work->Neat()==1);
    FTownWorkHistory Broken;
    Broken.Cups.Add(TEXT("Miso"),-1);
    TestFalse(TEXT("Broken record refused"),Work->Restore(Broken));
    return true;
}

namespace TownCafeTest
{
struct FVisit
{
    double Deadline=FPlatformTime::Seconds()+100;
    double Next=.4;
    int32 Phase=0;
    int32 Order=0;
    int32 Second=0;
    int32 Coins=0;
    int32 Left=0;
};
}

DEFINE_LATENT_AUTOMATION_COMMAND_TWO_PARAMETER(FTownCafeRoute,FAutomationTestBase*,Test,TSharedPtr<TownCafeTest::FVisit>,Visit);

bool FTownCafeRoute::Update()
{
    using E=ETownCafeResult;
    using S=ETownOrderStage;
    if (FPlatformTime::Seconds()>Visit->Deadline)
    {
        Test->AddError(FString::Printf(TEXT("Cafe timed out in phase %d"),Visit->Phase));
        return true;
    }
    UWorld* World=GEditor->PlayWorld;
    if (!World || !World->HasBegunPlay() || World->GetTimeSeconds()<Visit->Next) return false;
    auto* PC=Cast<ATownController>(World->GetFirstPlayerController());
    auto* Player=PC ? PC->GetPawn<ATownPlayerCharacter>() : nullptr;
    if (!Test->TestNotNull(TEXT("Player"),Player)) return true;
    auto* Cafe=World->GetSubsystem<UTownCafeSubsystem>();
    auto* Building=Cafe->Building();
    if (!Test->TestNotNull(TEXT("The cafe stands on the island"),Building)) return true;
    auto* Stock=Building->Stock.Get();
    auto* Wallet=Player->Wallet.Get();
    auto* Work=Player->Work.Get();
    auto* Actions=World->GetSubsystem<UTownInteractionSubsystem>();
    auto* Routines=World->GetSubsystem<UTownRoutineSubsystem>();
    auto* Neighbors=World->GetSubsystem<UTownNeighborSubsystem>();
    auto* Layout=World->GetSubsystem<UTownDecorationSubsystem>();
    auto* Clock=World->GetSubsystem<UTownClockSubsystem>();
    auto* Saves=World->GetSubsystem<UTownOrchardSaveSubsystem>();
    auto* Shift=PC->GetLocalPlayer()->GetSubsystem<UTownCafeShift>();
    const auto Who=[&](const TCHAR* Name){ return Neighbors->ResidentAt(Name); };
    const auto Stage=[&](int32 Id){ const auto* Order=Cafe->Find(Id); return Order ? int32(Order->Stage) : -1; };
    const auto Brewing=[&](const ATownCharacterBase* User){ return User->GetAbilitySystemComponent()->HasMatchingGameplayTag(TownTags::Brewing); };
    const auto Press=[&]{ return Player->GetAbilitySystemComponent()->TryActivateAbilityByClass(UTownInteractAbility::StaticClass()); };
    const auto Start=[&]
    {
        // From the front the first time. Later a guest may still stand there, so walk in from the side.
        FVector Place=Visit->Phase ? Building->StaffSpot() : Building->CustomerSpot(1)+Building->GetActorForwardVector()*20.;
        Place.Z=92;
        Player->SetActorLocation(Place,false,nullptr,ETeleportType::TeleportPhysics);
        // Looking at the notice is free. Only the button starts the shift.
        if (!Press() || Cafe->IsWorking(Player) || !Shift->IsReading()) return false;
        PC->ClickBag(TEXT("CafeBegin"));
        return Cafe->IsWorking(Player);
    };
    const auto Wait=[&](float Seconds)
    {
        ++Visit->Phase;
        Visit->Next=World->GetTimeSeconds()+Seconds;
        return false;
    };
    const FTownMix Latte=TownCafe::Find(TEXT("Latte"))->Mix;
    const float ToNeat=UTownBrewAbility::PourSeconds*.78f;
    switch (Visit->Phase)
    {
    case 0:
    {
        Test->TestTrue(TEXT("Open moving parcel"),Saves->OfferFurniture(Player));
        const auto Blocked=[&](FVector Place)
        {
            FTownFurnishing Piece{TownItems::Chair,{},0};
            Layout->IslandGrid()->WorldToCell(Place,Piece.Cell);
            return Layout->Place(Player,Player->Inventory->FindSlot(TownItems::Chair),Piece)==ETownEditResult::Reserved;
        };
        Test->TestTrue(TEXT("Customers keep their place"),Blocked(Building->CustomerSpot(0)) && Blocked(Building->CustomerSpot(2)));
        for (const FVector& Place : Building->StaffLane()) Test->TestTrue(TEXT("The lane stays free"),Blocked(Place));
        Test->TestTrue(TEXT("Not from afar"),Cafe->Brew(Player,1,Latte)==E::Closed && !Shift->IsOpen());
        // Everybody goes home, so only invited guests take part.
        Routines->Start();
        for (auto* Resident : Neighbors->Residents()) Routines->Send(*Resident,ETownErrand::Home,true);
        if (!Test->TestTrue(TEXT("Start to work"),Start() && Shift->IsOpen())) return true;
        Test->TestTrue(TEXT("Behind the counter"),FVector::Dist2D(Player->GetActorLocation(),Building->StaffSpot())<5.);
        Test->TestTrue(TEXT("Nobody around"),Cafe->IsQuiet() && !Shift->Ticket() && Cafe->CupsLeft()==12);
        Visit->Order=Cafe->Seat(*Who(TEXT("Miso")),TEXT("Latte"));
        Visit->Second=Cafe->Seat(*Who(TEXT("Toto")),TEXT("Coffee"));
        Test->TestTrue(TEXT("Two orders"),Visit->Order>0 && Visit->Second>Visit->Order && Cafe->Orders().Num()==2 && Shift->Ticket()->Id==Visit->Order && !Cafe->Words().IsEmpty());
        PC->ClickBag(TEXT("CafeMain"));
        Test->TestTrue(TEXT("An empty cup is not poured"),Stage(Visit->Order)==int32(S::Waiting) && !Brewing(Player));
        PC->ClickBag(FName(TEXT("CafeCup"),2));
        PC->ClickBag(FName(TEXT("CafeBase"),2));
        PC->ClickBag(FName(TEXT("CafeTop"),2));
        Test->TestTrue(TEXT("Put together by hand"),Shift->Mix()==Latte);
        Test->TestTrue(TEXT("Nothing to hand over yet"),Cafe->Serve(Player,Visit->Order)==E::NoOrder);
        PC->ClickBag(TEXT("CafeMain"));
        Test->TestTrue(TEXT("Pouring holds one cup"),Brewing(Player) && Stage(Visit->Order)==int32(S::Pouring) && Cafe->CupsLeft()==11);
        Test->TestTrue(TEXT("One cup at a time"),Cafe->Brew(Player,Visit->Second,Latte)==E::Busy);
        return Wait(ToNeat);
    }
    case 1:
    {
        PC->ClickBag(TEXT("CafeMain"));
        const auto* Order=Cafe->Find(Visit->Order);
        Test->TestTrue(TEXT("A neat cup"),Order && Order->Stage==S::Ready && TownCafe::IsNeat(Order->Fill) && !Brewing(Player) && Stock->Snapshot().Used==1);
        Visit->Coins=Wallet->Balance();
        PC->ClickBag(TEXT("CafeMain"));
        Test->TestTrue(TEXT("Paid with a tip"),Wallet->Balance()==Visit->Coins+85 && !Cafe->Find(Visit->Order) && Work->Cups(TEXT("Miso"))==1 && Work->Neat()==1);
        Test->TestTrue(TEXT("Never paid twice"),Cafe->Serve(Player,Visit->Order)==E::NoOrder && Wallet->Balance()==Visit->Coins+85 && Work->Total()==1);
        Test->TestTrue(TEXT("Friends over a cup"),Player->Friendship->Points(TEXT("Miso"))>0);
        // A surprise for Toto, filled to the brim.
        Test->TestTrue(TEXT("Something else entirely"),Cafe->Brew(Player,Visit->Second,{ETownCup::Glass,ETownBrew::Milk,ETownTopping::Petal})==E::Ok);
        return Wait(UTownBrewAbility::PourSeconds+.2f);
    }
    case 2:
    {
        const auto* Order=Cafe->Find(Visit->Second);
        Test->TestTrue(TEXT("Full cup stops by itself"),Order && Order->Stage==S::Ready && Order->Fill>=.99f);
        Test->TestTrue(TEXT("Still welcome"),Cafe->Serve(Player,Visit->Second)==E::Ok && Wallet->Balance()==Visit->Coins+85+25 && Work->Cups(TEXT("Toto"))==1);
        // Leave in the middle.
        Visit->Coins=Wallet->Balance();
        Visit->Left=Cafe->CupsLeft();
        Visit->Order=Cafe->Seat(*Who(TEXT("Nari")),TEXT("Latte"));
        Test->TestTrue(TEXT("Pour for Nari"),Visit->Order>0 && Cafe->Brew(Player,Visit->Order,Latte)==E::Ok);
        return Wait(.5f);
    }
    case 3:
        Actions->CancelFor(Player);
        Test->TestTrue(TEXT("Leaving costs and pays nothing"),!Brewing(Player) && !Cafe->IsWorking(Player) && Cafe->Orders().IsEmpty() &&
            Cafe->CupsLeft()==Visit->Left && Wallet->Balance()==Visit->Coins && Work->Cups(TEXT("Nari"))==0);
        // The customer goes away while the cup is being filled.
        Test->TestTrue(TEXT("Back to work"),Start());
        Visit->Order=Cafe->Seat(*Who(TEXT("Nari")),TEXT("Latte"));
        Test->TestTrue(TEXT("Pour again"),Cafe->Brew(Player,Visit->Order,Latte)==E::Ok);
        Routines->Send(*Who(TEXT("Nari")),ETownErrand::Home,true);
        return Wait(.8f);
    case 4:
        Test->TestTrue(TEXT("A missing customer frees the cup"),!Cafe->Find(Visit->Order) && !Brewing(Player) && Cafe->IsWorking(Player) && Cafe->CupsLeft()==Visit->Left);
        // No room for the pay.
        Wallet->Restore(UTownWalletComponent::Limit);
        Visit->Order=Cafe->Seat(*Who(TEXT("Nari")),TEXT("Latte"));
        Test->TestTrue(TEXT("Pour once more"),Cafe->Brew(Player,Visit->Order,Latte)==E::Ok);
        return Wait(ToNeat);
    case 5:
        Test->TestTrue(TEXT("Stop"),Cafe->StopPouring(Player) && !Cafe->StopPouring(Player));
        Test->TestTrue(TEXT("A full purse keeps the pay waiting"),Cafe->Serve(Player,Visit->Order)==E::PurseFull && Stage(Visit->Order)==int32(S::Unpaid) &&
            Wallet->Balance()==UTownWalletComponent::Limit && Work->Cups(TEXT("Nari"))==1);
        Actions->CancelFor(Player);
        Test->TestTrue(TEXT("Also after leaving"),Cafe->Find(Visit->Order)!=nullptr);
        Wallet->Restore(100);
        Test->TestTrue(TEXT("Only the pay is tried again"),Start() && !Cafe->Find(Visit->Order) && Wallet->Balance()==185 && Work->Cups(TEXT("Nari"))==1);
        // Out of ingredients.
        Stock->Restore({Clock->Quarter(),12});
        Visit->Order=Cafe->Seat(*Who(TEXT("Lumi")),TEXT("Latte"));
        Test->TestTrue(TEXT("The shelf is empty"),Cafe->Brew(Player,Visit->Order,Latte)==E::NoStock && Stage(Visit->Order)==int32(S::Waiting));
        Actions->CancelFor(Player);
        // The same ability serves a neighbour at work.
        Stock->Restore({Clock->Quarter(),4});
        {
            auto* Toto=Who(TEXT("Toto"));
            Routines->Send(*Toto,ETownErrand::Home,true);
            Routines->SendTo(*Toto,ETownErrand::Stroll,Building->CustomerSpot(1)+Building->GetActorForwardVector()*100.,true);
            FVector Place=Building->CustomerSpot(1);
            Place.Z=Toto->GetActorLocation().Z;
            Toto->SetActorLocation(Place,false,nullptr,ETeleportType::TeleportPhysics);
            Player->SetActorLocation(FVector(-300,0,92),false,nullptr,ETeleportType::TeleportPhysics);
            Test->TestTrue(TEXT("A neighbour takes a shift"),Actions->StartInteraction(Toto,Building->Point).IsValid() && Cafe->Begin(Toto) && !Cafe->Begin(Toto) && Cafe->IsWorking(Toto));
            Visit->Order=Cafe->Seat(*Who(TEXT("Miso")),TEXT("Latte"));
            Test->TestTrue(TEXT("And pours"),Cafe->Brew(Toto,Visit->Order,Latte)==E::Ok && Brewing(Toto) && !Brewing(Player));
        }
        return Wait(ToNeat);
    case 6:
    {
        auto* Toto=Who(TEXT("Toto"));
        Test->TestTrue(TEXT("And serves"),Cafe->StopPouring(Toto) && Cafe->Serve(Toto,Visit->Order)==E::Ok && Wallet->Balance()==185 && Work->Cups(TEXT("Miso"))==1);
        Actions->CancelFor(Toto);
        Test->TestTrue(TEXT("And finds the way home"),Routines->Send(*Toto,ETownErrand::Home,true));
        Routines->Send(*Who(TEXT("Miso")),ETownErrand::Home,true);
        Routines->Send(*Who(TEXT("Nari")),ETownErrand::Home,true);
        Routines->Send(*Who(TEXT("Lumi")),ETownErrand::Home,true);
        // Bomi is out for a walk and comes over on foot.
        auto* Bomi=Who(TEXT("Bomi"));
        Test->TestTrue(TEXT("Outside"),Routines->SendTo(*Bomi,ETownErrand::Stroll,Building->CustomerSpot(1)+FVector(-300,100,0),true));
        Test->TestTrue(TEXT("Open for walk-ins"),Start());
        return Wait(.1f);
    }
    case 7:
    {
        const auto* Order=Cafe->Orders().FindByPredicate([](const FTownOrder& O){ return O.Resident==TEXT("Bomi"); });
        if (!Order || Order->Stage!=S::Waiting) return false;
        Test->TestTrue(TEXT("Walked to the counter"),FVector::Dist2D(Who(TEXT("Bomi"))->GetActorLocation(),Building->CustomerSpot(Order->Seat))<60. && Shift->Ticket()==Order);
        PC->ToggleBag();
        Test->TestTrue(TEXT("The bag ends the shift"),!Cafe->IsWorking(Player) && Cafe->Orders().IsEmpty());
        PC->ToggleBag();
        Routines->Stop();

        Stock->Restore({Clock->Quarter(),5});
        auto* State=Saves->Capture(Player);
        TArray<uint8> Bytes;
        UGameplayStatics::SaveGameToMemory(State,Bytes);
        auto* Read=Cast<UTownOrchardSave>(UGameplayStatics::LoadGameFromMemory(Bytes));
        if (!Test->TestTrue(TEXT("Saved"),Read && Read->Version==UTownOrchardSave::CurrentVersion && Read->Cafe.Used==5 && Read->Work.Cups.FindRef(TEXT("Miso"))==1)) return true;
        Stock->Restore({});
        Work->Restore({});
        Test->TestTrue(TEXT("Round trip"),Saves->Restore(Player,Read) && Cafe->CupsLeft()==7 && Work->Total()==3 && Work->Neat()==2);
        Read->Cafe.Used=99;
        Test->TestFalse(TEXT("Broken cafe refused"),Saves->Restore(Player,Read));

        // A village from before the cafe, with furniture where it now stands.
        auto* Old=Saves->Capture(Player);
        FIntPoint Under,Front;
        Layout->IslandGrid()->WorldToCell(Building->GetActorLocation(),Under);
        Layout->IslandGrid()->WorldToCell(Building->CustomerSpot(1),Front);
        Old->Layout.Furniture={{TownItems::Sofa,Under,0},{TownItems::Chair,Front,0},{TownItems::Chair,{58,50},0}};
        Old->Cafe={};
        Old->Work={};
        const int32 Sofas=Player->Inventory->Count(TownItems::Sofa),Chairs=Player->Inventory->Count(TownItems::Chair);
        Test->TestFalse(TEXT("A new save may not overlap the cafe"),Saves->Restore(Player,Old));
        Old->Version=5;
        Test->TestTrue(TEXT("An old save makes room and loses nothing"),Saves->Restore(Player,Old) && Player->Inventory->Count(TownItems::Sofa)==Sofas+1 &&
            Player->Inventory->Count(TownItems::Chair)==Chairs+1 && Layout->At({58,50}).Item==TownItems::Chair && Work->Total()==0 && Cafe->CupsLeft()==12);
        return true;
    }
    default: return true;
    }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTownCafeTest,"SubProject.Cafe.RoutePIE",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FTownCafeTest::RunTest(const FString& Parameters)
{
    FAutomationEditorCommonUtils::LoadMap(FPaths::ProjectContentDir()/TEXT("SubProject/Town/Orchard/L_Orchard.umap"));
    ADD_LATENT_AUTOMATION_COMMAND(FStartPIECommand(false));
    ADD_LATENT_AUTOMATION_COMMAND(FTownCafeRoute(this,MakeShared<TownCafeTest::FVisit>()));
    ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
    return true;
}
#endif
