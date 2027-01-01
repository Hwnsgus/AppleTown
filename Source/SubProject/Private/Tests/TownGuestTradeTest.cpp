#include "TownGuestFinds.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
#include "Business/Cafe/TownCafeStaffSubsystem.h"
#include "Business/Cafe/TownCafeSubsystem.h"
#include "Business/Startup/TownBusinessSubsystem.h"
#include "Business/Startup/TownLedgerComponent.h"
#include "Business/Startup/TownTrades.h"
#include "Core/Crafting/TownCraftingSubsystem.h"
#include "Core/Crafting/TownRecipeBookComponent.h"
#include "Core/Interaction/TownGuestSubsystem.h"
#include "Core/Trade/TownDealSubsystem.h"
#include "NPC/Personality/TownResidentData.h"
#include "NPC/Schedule/TownRoutineSubsystem.h"
#include "NPC/Service/TownServiceNPC.h"
#include "NPC/TownNeighborSubsystem.h"
#include "Object/Building/TownCafe.h"
#include "Object/Building/TownCounter.h"
#include "Player/Crafting/TownCraftTable.h"
#include "Player/Friendship/TownFriendshipComponent.h"
#include "Player/Shopping/TownShopVisit.h"
#include "Player/Working/TownCafeShift.h"

namespace TownGuestTradeTest
{
using namespace TownVisitTest;

int32 Coins(const FWindow& In) { return In.Player()->Wallet->Balance(); }
bool Waiting(const FWindow& In) { return In.Get<UTownDealSubsystem>()->Asking()!=nullptr; }
int32 Line(const FWindow& In,FName Item,bool bRecipe=false)
{
    return In.Get<UTownShopSubsystem>()->Offers(In.Player()).IndexOfByPredicate([&](const FTownOffer& O){ return O.Item==Item && O.bRecipe==bRecipe; });
}
int32 Stock(const FWindow& In,int32 Index) { return In.Get<UTownShopSubsystem>()->Offers(In.Player())[Index].Stock; }
// Through the same button as the player.
void Click(const FWindow& In,const TCHAR* Button,int32 Index) { In.PC()->ClickBag(FName(Button,Index+1)); }

// What everybody needs: a quiet afternoon on the host's island with every message taking 0.2 seconds each way.
struct FTrip
{
    TFunction<void(const TCHAR*,TFunction<bool()>)> Step;
    TFunction<void()> Settle;
};

FTrip Begin(FAutomationTestBase& Test,TSharedPtr<FParty> Party)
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

bool Free(const FWindow& In) { return !In.PC()->IsInputKeyDown(EKeys::F) && !In.Get<UTownInteractionSubsystem>()->ActivePoint(In.Player()); }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTownGuestStallTest,"SubProject.Multiplayer.StallPIE",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

// The stall, where every kind is counted for the whole island, and the bench.
bool FTownGuestStallTest::RunTest(const FString& Parameters)
{
    using namespace TownGuestTradeTest;
    const auto Party=OpenWindows(this,3);
    if (!Party) return false;
    auto& P=*Party;
    struct FScene
    {
        int32 Bench=0,Cloth=0,Card=INDEX_NONE,Bundle=0;
        int32 Price=0,Total=0,Before=0;
        FName Lesson;
        FName Good;
        FIntPoint Cell;
    };
    const auto Scene=MakeShared<FScene>();
    auto& S=*Scene;
    const auto Trip=Begin(*this,Party);
    const auto& Step=Trip.Step;
    const auto& Settle=Trip.Settle;
    const auto Shop=[&P](int32 Who){ return P[Who].Get<UTownShopSubsystem>(); };
    const auto AtStall=[&](TArray<int32> Who)
    {
        Step(TEXT("At the stall"),[this,Party,Who,&P]
        {
            for (int32 I=0;I<Who.Num();++I)
                if (!TestNotNull(TEXT("A place at the stall"),Stand(P,Who[I],ETownAction::Shop,[](const AActor&){ return true; },I))) return true;
            return true;
        });
        Settle();
        Step(TEXT("Everybody looks"),[Party,Who,&P]
        {
            for (int32 I : Who) if (!Free(P[I])) return false;
            for (int32 I : Who) Tap(P[I],EKeys::F);
            return true;
        });
        Step(TEXT("At the same time"),[Party,Who,Shop,&P]
        {
            for (int32 I : Who) if (!Shop(I)->IsTrading(P[I].Player()) || P[I].PC()->IsInputKeyDown(EKeys::F)) return false;
            return true;
        });
    };
    AtStall({0,1,2});
    Step(TEXT("The same goods for everybody"),[this,Party,Scene,Shop,&P,&S]
    {
        const auto& Mine=Shop(0)->Offers(P[0].Player());
        for (int32 I=1;I<3;++I)
        {
            const auto& Theirs=Shop(I)->Offers(P[I].Player());
            bool bSame=Mine.Num()==Theirs.Num();
            for (int32 N=0;N<Mine.Num() && bSame;++N) bSame=FTownOffer::StaticStruct()->CompareScriptStruct(&Mine[N],&Theirs[N],0);
            TestTrue(TEXT("The host's counter"),bSame && Mine.Num()>=7);
        }
        S.Bench=Line(P[0],TownItems::Workbench);
        S.Cloth=Line(P[0],TownItems::Cloth);
        S.Card=Mine.IndexOfByPredicate([](const FTownOffer& O){ return O.bRecipe; });
        if (!TestTrue(TEXT("A recipe card"),S.Card!=INDEX_NONE)) return true;
        S.Lesson=Mine[S.Card].Item;
        TestEqual(TEXT("One left"),Stock(P[0],S.Bench),1);
        S.Price=Mine[S.Bench].Price;
        // Both in the same moment.
        Click(P[1],TEXT("ShopOffer"),S.Bench);
        Click(P[2],TEXT("ShopOffer"),S.Bench);
        TestTrue(TEXT("Nothing paid yet"),Coins(P[1])==5000 && Coins(P[2])==5000 && Waiting(P[1]) && Waiting(P[2]));
        return true;
    });
    Step(TEXT("One of them has it"),[this,Party,Scene,Shop,&P,&S]
    {
        if (Waiting(P[1]) || Waiting(P[2]) || P[0].Get<UTownDealSubsystem>()->Underway() || Stock(P[1],S.Bench) || Stock(P[2],S.Bench)) return false;
        const int32 A=Held(P[1],TownItems::Workbench),B=Held(P[2],TownItems::Workbench);
        TestEqual(TEXT("Exactly one"),A+B,1);
        TestTrue(TEXT("Only that one has paid"),Coins(P[A ? 1 : 2])==5000-S.Price && Coins(P[A ? 2 : 1])==5000);
        TestTrue(TEXT("The other is told"),Said(P[A ? 2 : 1]).Contains(TEXT("다 팔렸어요")));
        TestEqual(TEXT("Sold once"),Shop(0)->Snapshot().Sold[S.Bench],1);
        // The host is the third to come.
        Click(P[0],TEXT("ShopOffer"),S.Bench);
        TestTrue(TEXT("Nor can the host have it"),!Held(P[0],TownItems::Workbench) && Coins(P[0])==5000);
        // The host buys at once, and a guest sees one less.
        S.Price=Shop(0)->Offers(P[0].Player())[S.Cloth].Price;
        S.Before=Stock(P[0],S.Cloth);
        Click(P[0],TEXT("ShopOffer"),S.Cloth);
        TestTrue(TEXT("The host has paid"),Coins(P[0])==5000-S.Price && Held(P[0],TownItems::Cloth)==1);
        for (const auto& Window : P.Windows) Window.Player()->Wallet->Restore(5000);
        // A lesson for one is no lesson for the others.
        Click(P[1],TEXT("ShopOffer"),S.Card);
        Click(P[2],TEXT("ShopOffer"),S.Cloth);
        return true;
    });
    Step(TEXT("A lesson and some cloth"),[this,Party,Scene,Shop,&P,&S]
    {
        if (Waiting(P[1]) || Waiting(P[2]) || P[0].Get<UTownDealSubsystem>()->Underway() || Stock(P[1],S.Cloth)!=S.Before-2) return false;
        TestTrue(TEXT("Learned"),P[1].Player()->Recipes->Knows(S.Lesson) && !P[2].Player()->Recipes->Knows(S.Lesson) && !P[0].Player()->Recipes->Knows(S.Lesson));
        TestTrue(TEXT("Both have paid their own"),Coins(P[1])==5000-Shop(0)->Offers(P[0].Player())[S.Card].Price && Coins(P[2])==5000-S.Price);
        TestTrue(TEXT("In the right bag"),Held(P[2],TownItems::Cloth)==1 && !Held(P[1],TownItems::Cloth));
        // Too little money, known at once.
        P[1].Player()->Wallet->Restore(3);
        Click(P[1],TEXT("ShopOffer"),S.Cloth);
        TestTrue(TEXT("Not even asked"),!Waiting(P[1]) && Said(P[1]).Contains(TEXT("모자라요")) && Coins(P[1])==3);
        // The money is gone, and the bag is full, before the answer comes.
        P[1].Player()->Wallet->Restore(5000);
        Click(P[1],TEXT("ShopOffer"),S.Cloth);
        Click(P[2],TEXT("ShopOffer"),S.Cloth);
        Click(P[2],TEXT("ShopOffer"),S.Cloth);
        P[1].Player()->Wallet->Restore(4);
        while (P[2].Player()->Inventory->TryAdd(TownItems::Workbench)) {}
        S.Total=Held(P[2],TownItems::Cloth);
        const auto* Cloth=TownItems::Find(TownItems::Cloth);
        if (S.Total<Cloth->StackLimit) P[2].Player()->Inventory->TryAdd(TownItems::Cloth,Cloth->StackLimit-S.Total);
        S.Total=Held(P[2],TownItems::Cloth);
        return true;
    });
    Step(TEXT("Put aside for them"),[Party,Scene,&P,&S]{ return P[0].Get<UTownDealSubsystem>()->Underway()==2; });
    Step(TEXT("Neither can be had"),[this,Party,Scene,&P,&S]
    {
        if (Waiting(P[1]) || Waiting(P[2]) || P[0].Get<UTownDealSubsystem>()->Underway()) return false;
        TestTrue(TEXT("No coin and no cloth"),Coins(P[1])==4 && Coins(P[2])==5000-S.Price && !Held(P[1],TownItems::Cloth) && Held(P[2],TownItems::Cloth)==S.Total);
        TestTrue(TEXT("Both are told why"),Said(P[1]).Contains(TEXT("모자라요")) && Said(P[2]).Contains(TEXT("자리가 없어요")));
        TestEqual(TEXT("Back on the counter"),Stock(P[0],S.Cloth),S.Before-2);
        // Selling changes nothing on the island.
        P[1].Player()->Wallet->Restore(0);
        auto* Bag=P[1].Player()->Inventory.Get();
        S.Total=Bag->Count(TownItems::Apple);
        P[1].PC()->ClickBag(TEXT("ShopSellTab"));
        Click(P[1],TEXT("ShopSlot"),Bag->FindSlot(TownItems::Apple));
        P[1].PC()->ClickBag(TEXT("ShopSellOne"));
        TestTrue(TEXT("Sold an apple"),Bag->Count(TownItems::Apple)==S.Total-1 && Coins(P[1])==TownItems::Find(TownItems::Apple)->SalePrice());
        P[1].PC()->ClickBag(TEXT("ShopBuyTab"));
        return true;
    });
    Step(TEXT("The host's copy follows"),[Party,Scene,&P,&S]{ return See(P[0],P[1])->Inventory->Count(TownItems::Apple)==S.Total-1; });

    // At the bench: a guest's own materials, into their own bag.
    Step(TEXT("A bench outdoors"),[this,Party,Scene,&P,&S]
    {
        for (int32 I=0;I<3;++I) P[I].Get<UTownInteractionSubsystem>()->CancelFor(P[I].Player());
        auto& Host=P[0];
        auto* Layout=Host.Get<UTownDecorationSubsystem>();
        const auto* Grid=Layout->IslandGrid();
        Host.Player()->Inventory->TryAdd(TownItems::Workbench);
        const int32 Slot=Host.Player()->Inventory->FindSlot(TownItems::Workbench);
        bool bPut=false;
        for (int32 Cell=0;Cell<Grid->Editable.X*Grid->Editable.Y && !bPut;Cell+=3)
        {
            S.Cell=Grid->EditableStart()+FIntPoint(Cell%Grid->Editable.X,Cell/Grid->Editable.X);
            bPut=Layout->Place(Host.Player(),Slot,{TownItems::Workbench,S.Cell,0})==ETownEditResult::Ok;
            // Somewhere a person can stand.
            if (bPut && !StandAt(Host,*Host.Player(),ETownAction::Craft,[](const AActor&){ return true; }))
                bPut=Layout->Take(Host.Player(),S.Cell)!=ETownEditResult::Ok;
        }
        return TestTrue(TEXT("Placed"),bPut);
    });
    Settle();
    Step(TEXT("At the bench"),[this,Party,Scene,&P,&S]
    {
        P[1].Player()->Inventory->TryAdd(TownItems::Branch,5);
        return TestNotNull(TEXT("A place at the bench"),Stand(P,1,ETownAction::Craft,[](const AActor&){ return true; },1));
    });
    Settle();
    Step(TEXT("Opens the bench"),[Party,&P]{ if (!Free(P[1])) return false; Tap(P[1],EKeys::F); return true; });
    Step(TEXT("Lays out a plank"),[this,Party,Scene,&P,&S]
    {
        auto* Table=P[1].PC()->GetLocalPlayer()->GetSubsystem<UTownCraftTable>();
        if (!Table->IsOpen() || P[1].PC()->IsInputKeyDown(EKeys::F)) return false;
        S.Before=Held(P[1],TownItems::Branch);
        S.Total=Held(P[1],TownItems::Plank);
        TestTrue(TEXT("Known shape"),Table->Show(TownItems::Plank));
        P[1].PC()->ClickBag(TEXT("CraftMake"));
        TestTrue(TEXT("At work"),P[1].Get<UTownCraftingSubsystem>()->IsWorking(P[1].Player()) && Held(P[1],TownItems::Branch)==S.Before);
        return true;
    });
    Step(TEXT("Made"),[this,Party,Scene,&P,&S]
    {
        if (Held(P[1],TownItems::Plank)==S.Total) return false;
        TestTrue(TEXT("Two branches, three planks"),Held(P[1],TownItems::Branch)==S.Before-2 && Held(P[1],TownItems::Plank)==S.Total+3);
        return true;
    });
    Step(TEXT("Known to the host"),[this,Party,Scene,&P,&S]
    {
        if (See(P[0],P[1])->Inventory->Count(TownItems::Plank)!=S.Total+3) return false;
        TestTrue(TEXT("Not in the host's own bag"),!Held(P[0],TownItems::Plank) && !Held(P[2],TownItems::Plank));
        // Second thoughts.
        auto* Table=P[1].PC()->GetLocalPlayer()->GetSubsystem<UTownCraftTable>();
        TestTrue(TEXT("Once more"),Table->IsOpen() && Table->Craft());
        P[1].PC()->LeaveVisit();
        return true;
    });
    Settle();
    Step(TEXT("Nothing spent"),[this,Party,Scene,&P,&S]
    {
        TestTrue(TEXT("Walked away in time"),Held(P[1],TownItems::Branch)==S.Before-2 && Held(P[1],TownItems::Plank)==S.Total+3);
        return true;
    });

    // Leaves while the host is still thinking, and right after paying.
    AtStall({1,2});
    Step(TEXT("Buys and runs"),[this,Party,Scene,&P,&S]
    {
        for (int32 I=1;I<3;++I)
        {
            P[I].Player()->Wallet->Restore(5000);
            auto* Bag=P[I].Player()->Inventory.Get();
            const int32 Slot=Bag->FindSlot(I==1 ? TownItems::Apple : TownItems::Workbench);
            Bag->RemoveAt(Slot,Bag->GetSlot(Slot).Quantity);
        }
        S.Before=Stock(P[0],S.Cloth);
        S.Total=Held(P[1],TownItems::Cloth);
        Click(P[1],TEXT("ShopOffer"),S.Cloth);
        Click(P[2],TEXT("ShopOffer"),S.Cloth);
        TestTrue(TEXT("Asked"),Waiting(P[1]) && Waiting(P[2]));
        P[1].Session()->Leave();
        return true;
    });
    Step(TEXT("The other one pays first"),[this,Party,Scene,&P,&S]
    {
        if (Waiting(P[2])) return false;
        TestTrue(TEXT("Paid"),Coins(P[2])==5000-S.Price && P[2].Get<UTownDealSubsystem>()->IsTelling());
        P[2].Session()->Leave();
        return true;
    });
    Step(TEXT("Both at home"),[Party,&P]{ return P[1].AtHome() && P[2].AtHome() && People(P[0])==1; });
    Step(TEXT("Counted"),[this,Party,Scene,&P,&S]
    {
        TestTrue(TEXT("Nothing bought, nothing paid"),Coins(P[1])==5000 && Held(P[1],TownItems::Cloth)==S.Total);
        TestEqual(TEXT("The one who paid has it"),Coins(P[2]),5000-S.Price);
        TestEqual(TEXT("One sold, one back on the counter"),Stock(P[0],S.Cloth),S.Before-1);
        TestEqual(TEXT("Nobody is waited for"),P[0].Get<UTownDealSubsystem>()->Underway(),0);
        return true;
    });
    CloseWindows(this,Party);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTownGuestCafeTest,"SubProject.Multiplayer.CafePIE",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

// The cafe and the host's own shop.
bool FTownGuestCafeTest::RunTest(const FString& Parameters)
{
    using namespace TownGuestTradeTest;
    AddExpectedError(TEXT("BroadcastNetworkFailure"),EAutomationExpectedErrorFlags::Contains,0);
    const auto Party=OpenWindows(this,2);
    if (!Party) return false;
    auto& P=*Party;
    struct FScene
    {
        TWeakObjectPtr<ATownNPCCharacter> Bomi;
        int32 Left=0,Till=0,Price=0,Sales=0;
        bool bPoured=false;
        FName Good;
    };
    const auto Scene=MakeShared<FScene>();
    auto& S=*Scene;
    const auto Trip=Begin(*this,Party);
    const auto& Step=Trip.Step;
    const auto& Settle=Trip.Settle;
    const auto Cafe=[&P](int32 Who){ return P[Who].Get<UTownCafeSubsystem>(); };
    const auto Store=[&P](int32 Who){ return P[Who].Get<UTownBusinessSubsystem>(); };
    const auto Book=[&P]{ return P[0].Player()->FindComponentByClass<UTownLedgerComponent>()->Get(); };
    const auto Shift=[&P]{ return P[1].PC()->GetLocalPlayer()->GetSubsystem<UTownCafeShift>(); };
    const auto Ask=[&](ETownAction What)
    {
        Step(TEXT("In front"),[this,Party,What,&P]{ return TestNotNull(TEXT("A place"),Stand(P,1,What,[](const AActor&){ return true; })); });
        Settle();
        Step(TEXT("Speaks up"),[Party,&P]{ if (!Free(P[1])) return false; Tap(P[1],EKeys::F); return true; });
    };

    Step(TEXT("Nobody at the counter"),[this,Party,Cafe,&P]
    {
        TestTrue(TEXT("Closed on both sides"),!Cafe(0)->Building()->OrderPoint->bEnabled && !Cafe(1)->Building()->OrderPoint->bEnabled);
        auto* User=P[1].Player();
        FVector Place=Cafe(1)->Building()->CustomerSpot(1)+Cafe(1)->Building()->GetActorForwardVector()*20.;
        Place.Z=User->GetActorLocation().Z;
        User->TeleportTo(Place,FRotator::ZeroRotator);
        Follow(P,1);
        return true;
    });
    Settle();
    Step(TEXT("Wants a job"),[Party,&P]{ Tap(P[1],EKeys::F); return true; });
    Step(TEXT("Told who may"),[this,Party,Cafe,&P]
    {
        if (!Said(P[1]).Contains(TEXT("알바는 섬 주인만"))) return false;
        TestTrue(TEXT("Not on the host's computer either"),!Cafe(0)->IsVisiting(See(P[0],P[1])) && !Cafe(0)->Begin(See(P[0],P[1])));
        // The keeper of the museum says it differently.
        int32 Keepers=0;
        for (TObjectIterator<ATownServiceNPC> It;It;++It)
            if (It->GetWorld()==P[1].World() && It->Services.Contains(ETownService::Museum))
            {
                ++Keepers;
                TestTrue(TEXT("About gifts"),It->TalkPoint->bHostOnly && It->TalkPoint->HostOnlyReason.ToString().Contains(TEXT("기증은 섬 주인만")));
            }
        UE_LOG(LogTemp,Display,TEXT("%d keepers"),Keepers);
        See(P[0],P[1])->Inventory->TryAdd(TownItems::Stone);
        TestTrue(TEXT("No gift"),P[0].Get<UTownMuseumSubsystem>()->Donate(See(P[0],P[1]),TownItems::Stone)==ETownDonation::Missing);
        return true;
    });
    Step(TEXT("Bomi comes to work"),[this,Party,Scene,&P,&S]
    {
        auto& Host=P[0];
        // Out of the way.
        auto* User=P[1].Player();
        User->TeleportTo(User->GetActorLocation()+Host.Get<UTownCafeSubsystem>()->Building()->GetActorForwardVector()*300.,FRotator::ZeroRotator);
        Follow(P,1);
        S.Bomi=Host.Get<UTownNeighborSubsystem>()->ResidentAt(TEXT("Bomi"));
        auto* Staff=Host.Get<UTownCafeStaffSubsystem>();
        Staff->Restore(TEXT("Bomi"),0);
        Staff->Start();
        return TestTrue(TEXT("Sent"),Host.Get<UTownRoutineSubsystem>()->SendTo(*S.Bomi,ETownErrand::Trade,Host.Get<UTownCafeSubsystem>()->Building()->CustomerSpot(1),true));
    });
    Step(TEXT("The same person behind both counters"),[this,Party,Scene,Cafe,&P,&S]
    {
        const auto* Seen=Cast<ATownNPCCharacter>(Cafe(1)->Staff());
        if (!P[0].Get<UTownCafeStaffSubsystem>()->IsOnShift() || !Seen || !Cafe(1)->Building()->OrderPoint->bEnabled) return false;
        if (FVector::Dist2D(Seen->GetActorLocation(),Cafe(1)->Building()->StaffSpot())>10.) return false;
        TestTrue(TEXT("Bomi"),Seen->Resident->Id==TEXT("Bomi") && !Seen->IsHidden());
        TestEqual(TEXT("As many cups"),Cafe(1)->CupsLeft(),Cafe(0)->CupsLeft());
        // Nobody else to serve.
        S.Left=Cafe(0)->CupsLeft();
        return true;
    });
    Ask(ETownAction::Work);
    Step(TEXT("The menu"),[this,Party,Scene,Shift,Cafe,&P,&S]
    {
        if (!Shift()->IsOrdering() || P[1].PC()->IsInputKeyDown(EKeys::F)) return false;
        S.Left=Cafe(0)->CupsLeft();
        P[1].PC()->ClickBag(TEXT("CafeSwap"));
        P[1].Player()->Wallet->Restore(10);
        Click(P[1],TEXT("CafeBuy"),0);
        TestTrue(TEXT("Too few coins"),!Waiting(P[1]) && Said(P[1]).Contains(TEXT("모자라요")));
        P[1].Player()->Wallet->Restore(5000);
        Click(P[1],TEXT("CafeBuy"),0);
        Click(P[1],TEXT("CafeBuy"),1);
        return TestTrue(TEXT("Asked, nothing paid"),Waiting(P[1]) && Coins(P[1])==5000);
    });
    Step(TEXT("Bomi makes it"),[this,Party,Scene,Shift,Cafe,&P,&S]
    {
        const auto* Mine=Cafe(1)->OrderOf(P[1].Player());
        if (!Mine || Mine->Stage!=ETownOrderStage::Pouring || Cafe(1)->Fill(Cafe(1)->Staff())<=.1f) return false;
        TestTrue(TEXT("Still at work"),P[0].Get<UTownCafeStaffSubsystem>()->IsOnShift() && Mine->Drink==TownCafe::Menu()[0].Id && Cafe(1)->CupsLeft()==S.Left-1);
        // Second thoughts.
        TestTrue(TEXT("Walks away"),P[1].PC()->LeaveVisit() && !Shift()->IsOrdering());
        return true;
    });
    Step(TEXT("No drink, no coin"),[this,Party,Scene,Cafe,&P,&S]
    {
        if (Waiting(P[1]) || Cafe(0)->OrderOf(See(P[0],P[1])) || Cafe(1)->CupsLeft()!=S.Left) return false;
        TestTrue(TEXT("Nothing paid"),Coins(P[1])==5000 && P[0].Get<UTownCafeStaffSubsystem>()->Till()==0);
        return true;
    });
    Settle();
    Ask(ETownAction::Work);
    Step(TEXT("Orders again"),[this,Party,Scene,Shift,&P,&S]
    {
        if (!Shift()->IsOrdering() || P[1].PC()->IsInputKeyDown(EKeys::F)) return false;
        Click(P[1],TEXT("CafeBuy"),1);
        return true;
    });
    Step(TEXT("Drinks it"),[this,Party,Scene,Shift,Cafe,&P,&S]
    {
        if (Waiting(P[1]) || P[0].Get<UTownDealSubsystem>()->Underway() || Shift()->IsOrdering() || P[1].Get<UTownDealSubsystem>()->IsTelling()) return false;
        const int32 Price=TownCafe::Menu()[1].Price;
        TestEqual(TEXT("Paid once"),Coins(P[1]),5000-Price);
        TestEqual(TEXT("All of it in the till"),P[0].Get<UTownCafeStaffSubsystem>()->Till(),Price);
        TestEqual(TEXT("One cup less"),Cafe(0)->CupsLeft(),S.Left-1);
        TestTrue(TEXT("Friends over a cup"),P[1].Player()->Friendship->Points(TEXT("Bomi"))>0 && !P[0].Player()->Friendship->Points(TEXT("Bomi")));
        TestTrue(TEXT("The host's own purse is as it was"),Coins(P[0])==5000);
        return true;
    });

    // The host's own shop.
    Step(TEXT("A new shop"),[this,Party,Store,&P]
    {
        return TestTrue(TEXT("Founded"),Store(0)->Found(P[0].Player(),TEXT("Bakery"),TEXT("몽실 빵집"))==ETownBusinessResult::Ok);
    });
    Settle();
    Step(TEXT("At its door"),[this,Party,&P]
    {
        for (int32 I=0;I<2;++I)
            TestNotNull(TEXT("A door"),Stand(P,I,ETownAction::Door,[](const AActor& Owner)
                { const auto* Door=Cast<ATownDoor>(&Owner); return Door && !Door->bExit && Door->Address==UTownBusinessSubsystem::Hall; },I));
        return true;
    });
    Settle();
    Step(TEXT("In they go"),[Party,&P]
    {
        if (!Free(P[0]) || !Free(P[1])) return false;
        Tap(P[0],EKeys::F);
        Tap(P[1],EKeys::F);
        return true;
    });
    Step(TEXT("Inside"),[Party,Store,&P]
    {
        for (int32 I=0;I<2;++I)
            if (P[I].Get<UTownRoomSubsystem>()->CurrentAddress()!=UTownBusinessSubsystem::Hall || P[I].Get<UTownRoomSubsystem>()->IsChangingRooms() || !Store(I)->Counter()) return false;
        return true;
    });
    Settle();
    Ask(ETownAction::Counter);
    Step(TEXT("Not open yet"),[this,Party,Store,&P]
    {
        if (!Store(1)->IsBrowsing(P[1].Player()) || P[1].PC()->IsInputKeyDown(EKeys::F)) return false;
        TestEqual(TEXT("The name over the counter"),Store(1)->Sign().ToString(),FString(TEXT("몽실 빵집")));
        TestTrue(TEXT("Nothing for sale"),!Store(1)->Seen().bOpen && Store(1)->Buy(P[1].Player(),TEXT("Pie"))==ETownBusinessResult::Closed);
        TestTrue(TEXT("The owner has no use for this side"),P[0].Get<UTownInteractionSubsystem>()->CheckInteraction(P[0].Player(),Store(0)->Counter()->Point)!=ETownInteractionResult::Available);
        TestTrue(TEXT("Only the host opens"),Store(0)->Open(See(P[0],P[1]))==ETownBusinessResult::NotHere && Store(0)->Open(P[0].Player())==ETownBusinessResult::Ok);
        auto* Toto=P[0].Get<UTownNeighborSubsystem>()->ResidentAt(TEXT("Toto"));
        return TestTrue(TEXT("A customer"),Store(0)->Seat(*Toto,TEXT("Loaf"))>0);
    });
    Step(TEXT("Toto stands in line, on both computers"),[this,Party,Store,&P]
    {
        auto* Toto=P[1].Get<UTownNeighborSubsystem>()->ResidentAt(TEXT("Toto"));
        if (!Store(1)->Seen().bOpen || !Toto || Toto->IsHidden()) return false;
        bool bThere=false;
        for (int32 I=0;I<3;++I) bThere|=FVector::Dist2D(Toto->GetActorLocation(),Store(1)->Counter()->CustomerSpot(I))<15.;
        if (!bThere) return false;
        for (const auto& Sale : TArray<FTownSale>(Store(0)->Sales())) if (Sale.Stage==ETownSaleStage::Waiting) Store(0)->Serve(P[0].Player(),Sale.Id);
        return true;
    });
    Step(TEXT("Bread on the counter"),[Party,Store,&P]{ return Store(1)->Seen().Goods.Contains(TEXT("Loaf")); });
    Step(TEXT("Cleared again"),[this,Party,Scene,Store,Book,&P,&S]
    {
        if (Store(1)->Seen().Goods.Contains(TEXT("Loaf")) || !Store(0)->Sales().IsEmpty() || Store(1)->Seen().Left!=Store(0)->StockLeft()) return false;
        // Nobody else comes in while we count.
        for (auto* Resident : P[0].Get<UTownNeighborSubsystem>()->Residents())
            if (!Resident->Routine->IsInside()) P[0].Get<UTownRoutineSubsystem>()->Send(*Resident,ETownErrand::Home,true);
        S.Good=TEXT("Pie");
        S.Price=TownTrades::FindGood(TEXT("Bakery"),S.Good)->Price;
        S.Sales=Book().Sales;
        S.Till=Book().Till;
        S.Left=Store(0)->StockLeft();
        P[1].Player()->Wallet->Restore(5000);
        const int32 Index=Store(1)->Seen().Menu.Find(S.Good);
        Click(P[1],TEXT("GuestBuy"),Index);
        Click(P[1],TEXT("GuestBuy"),Index);
        return TestTrue(TEXT("Asked once"),Waiting(P[1]) && Coins(P[1])==5000);
    });
    Step(TEXT("A pie"),[this,Party,Scene,Book,Store,&P,&S]
    {
        if (Waiting(P[1]) || P[0].Get<UTownDealSubsystem>()->Underway() || Book().Sales==S.Sales) return false;
        TestEqual(TEXT("Paid"),Coins(P[1]),5000-S.Price);
        TestTrue(TEXT("In the host's book"),Book().Sales==S.Sales+S.Price && Book().Till==S.Till+S.Price-TownTrades::Cost(S.Price));
        TestEqual(TEXT("One less for everybody"),Store(0)->StockLeft(),S.Left-1);
        TestEqual(TEXT("Not in the host's purse yet"),Coins(P[0]),5000);
        // The shop closes while a guest is buying.
        Click(P[1],TEXT("GuestBuy"),Store(1)->Seen().Menu.Find(S.Good));
        return true;
    });
    Step(TEXT("Closes at that moment"),[this,Party,Scene,Store,Book,&P,&S]
    {
        if (!P[0].Get<UTownDealSubsystem>()->Underway()) return false;
        TestTrue(TEXT("Closed"),Store(0)->Close(P[0].Player())==ETownBusinessResult::Ok && Book().Till==0);
        S.Sales=Coins(P[0])-5000;
        return true;
    });
    Step(TEXT("Still paid for"),[this,Party,Scene,Store,Book,&P,&S]
    {
        if (Waiting(P[1]) || P[0].Get<UTownDealSubsystem>()->Underway()) return false;
        TestEqual(TEXT("Paid twice in all"),Coins(P[1]),5000-2*S.Price);
        TestEqual(TEXT("The rest waits in the till"),Book().Till,S.Price-TownTrades::Cost(S.Price));
        TestTrue(TEXT("For the host to collect"),Store(0)->Collect(P[0].Player())==ETownBusinessResult::Ok && Coins(P[0])==5000+S.Sales+S.Price-TownTrades::Cost(S.Price));
        TestTrue(TEXT("Open again"),Store(0)->Open(P[0].Player())==ETownBusinessResult::Ok);
        S.Sales=Book().Sales;
        S.Left=Store(0)->StockLeft();
        return true;
    });
    // The host sends everybody home while a guest is buying.
    Step(TEXT("One more"),[Party,Scene,Store,&P,&S]
    {
        if (!Store(1)->Seen().bOpen || Store(1)->Seen().Left!=S.Left) return false;
        Click(P[1],TEXT("GuestBuy"),Store(1)->Seen().Menu.Find(S.Good));
        return true;
    });
    Step(TEXT("The island closes"),[Party,&P]
    {
        if (!P[0].Get<UTownDealSubsystem>()->Underway()) return false;
        P[0].Session()->Close();
        return true;
    });
    Step(TEXT("Home"),[Party,&P]{ return !P[0].Session()->IsOpen() && P[1].AtHome(); });
    Step(TEXT("Counted"),[this,Party,Scene,Book,&P,&S]
    {
        const int32 Paid=5000-2*S.Price-Coins(P[1]),Sold=Book().Sales-S.Sales;
        TestEqual(TEXT("What the guest paid is what the host sold"),Paid,S.Price);
        TestEqual(TEXT("In the book"),Sold,S.Price);
        return true;
    });
    CloseWindows(this,Party);
    return true;
}
#endif
