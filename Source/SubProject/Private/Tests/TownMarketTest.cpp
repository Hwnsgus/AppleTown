#include "Town/Shop/TownShopSubsystem.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
#include "AbilitySystemComponent.h"
#include "Algo/AllOf.h"
#include "Core/Crafting/TownCraftAbility.h"
#include "Core/Crafting/TownCraftingSubsystem.h"
#include "Core/Crafting/TownRecipeBookComponent.h"
#include "Core/GAS/TownInteractAbility.h"
#include "Core/Interaction/TownInteractionPoint.h"
#include "Core/Interaction/TownInteractionSubsystem.h"
#include "Core/Inventory/TownInventoryComponent.h"
#include "Core/Time/TownClockSubsystem.h"
#include "Core/Wallet/TownWalletComponent.h"
#include "Editor.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/AutomationTest.h"
#include "NPC/Character/TownNPCCharacter.h"
#include "NPC/Dialogue/TownDialogue.h"
#include "NPC/Schedule/TownRoutineSubsystem.h"
#include "NPC/TownNeighborSubsystem.h"
#include "Object/Building/TownStall.h"
#include "Object/Collectible/TownPickup.h"
#include "Object/Furniture/TownFurniture.h"
#include "Player/Character/TownPlayerCharacter.h"
#include "Player/Crafting/TownCraftTable.h"
#include "Player/Input/TownController.h"
#include "Player/Shopping/TownShopVisit.h"
#include "Tests/AutomationEditorCommon.h"
#include "Town/Decoration/TownDecorationSubsystem.h"
#include "Town/Environment/TownGrid.h"
#include "Town/Harvest/TownForageSubsystem.h"
#include "Town/Save/TownOrchardSave.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTownRecipeTest,"SubProject.Market.Recipes",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FTownRecipeTest::RunTest(const FString& Parameters)
{
    constexpr int32 N=FTownRecipe::Side;
    TSet<FName> Results;
    for (const auto& Recipe : TownRecipes::All())
    {
        const FString Name=Recipe.Result.ToString();
        const auto* Spec=TownItems::Find(Recipe.Result);
        if (!TestNotNull(Name+TEXT(" exists"),Spec)) continue;
        TestFalse(Name+TEXT(" has one recipe"),Results.Contains(Recipe.Result));
        Results.Add(Recipe.Result);
        TestTrue(Name+TEXT(" matches itself"),TownRecipes::Match(MakeArrayView(Recipe.Shape))==&Recipe);
        TStaticArray<FName,FTownRecipe::Cells> Other;
        for (int32 I=0;I<FTownRecipe::Cells;++I) Other[I]=Recipe.Shape[I/N*N+N-1-I%N];
        TestTrue(Name+TEXT(" may be mirrored"),TownRecipes::Match(MakeArrayView(Other))==&Recipe);

        int32 Worth=0;
        for (const auto& Part : Recipe.Cost())
        {
            const auto* Material=TownItems::Find(Part.Item);
            if (!TestTrue(Name+TEXT(" uses real materials"),Material && Material->Price>0)) return false;
            Worth+=Material->Price*Part.Quantity;
        }
        TestTrue(Name+TEXT(" cannot turn bought materials into free coins"),Spec->SalePrice()*Recipe.Yield<=Worth);
        // One extra item anywhere must not still count as the same thing.
        for (int32 I=0;I<FTownRecipe::Cells;++I)
        {
            if (!Recipe.Shape[I].IsNone()) continue;
            Other=Recipe.Shape;
            Other[I]=TownItems::Cloth;
            TestTrue(Name+TEXT(" is exact"),TownRecipes::Match(MakeArrayView(Other))!=&Recipe);
        }
    }
    for (const auto& Item : TownItems::Catalog())
        if (Item.IsFurniture()) TestTrue(Item.Id.ToString()+TEXT(" can be made"),Results.Contains(Item.Id));
    TStaticArray<FName,FTownRecipe::Cells> Board{InPlace};
    TestNull(TEXT("Empty board"),TownRecipes::Match(MakeArrayView(Board)));
    TestNull(TEXT("Wrong size"),TownRecipes::Match(TConstArrayView<FName>()));
    Board[7]=Board[8]=TownItems::Branch;
    TestTrue(TEXT("Position does not matter"),TownRecipes::Match(MakeArrayView(Board))==TownRecipes::Find(TownItems::Plank));

    auto* Book=NewObject<UTownRecipeBookComponent>();
    TestTrue(TEXT("Basics are known"),Book->Knows(TownItems::Workbench) && Book->KnownCount()==4 && !Book->Knows(TownItems::Sofa));
    TestTrue(TEXT("Learn once"),Book->Learn(TownItems::Sofa) && !Book->Learn(TownItems::Sofa) && !Book->Learn(TownItems::Fence) && !Book->Learn(TownItems::Apple));
    TestFalse(TEXT("Reject unknown pages"),Book->Restore({TownItems::Apple}) || Book->Restore({TownItems::Sofa,TownItems::Sofa}));

    auto* Wallet=NewObject<UTownWalletComponent>();
    TestTrue(TEXT("Never below zero"),Wallet->Balance()==500 && !Wallet->Pay(501) && !Wallet->Pay(-1) && Wallet->Pay(500) && !Wallet->Balance());
    TestTrue(TEXT("Never above the limit"),Wallet->Earn(UTownWalletComponent::Limit) && !Wallet->Earn(1) && !Wallet->Restore(-1));

    auto* Bag=NewObject<UTownInventoryComponent>();
    Bag->TryAdd(TownItems::Plank,31);
    const auto Before=Bag->Snapshot();
    const FTownStack Costs[]={{TownItems::Plank,2},{TownItems::Cloth,1}};
    TestTrue(TEXT("Exchange is all or nothing"),!Bag->TryExchange(Costs,{TownItems::Sofa,1}) && Bag->Snapshot()==Before);
    TestTrue(TEXT("Exchange"),Bag->TryExchange(MakeArrayView(Costs,1),{TownItems::Stool,1}) &&
        Bag->Count(TownItems::Plank)==29 && Bag->Count(TownItems::Stool)==1);

    for (const int32 Seed : {1,77,912345})
    {
        TArray<FName> Last;
        TSet<FName> Seen;
        for (int32 Day=1;Day<=60;++Day)
        {
            const auto Today=UTownShopSubsystem::FurnitureFor(Seed,Day);
            TestTrue(TEXT("Four different pieces"),Today.Num()==4 && TSet<FName>(Today).Num()==4 && !Today.Contains(TownItems::Workbench));
            TestTrue(TEXT("Same day, same goods"),Today==UTownShopSubsystem::FurnitureFor(Seed,Day));
            TestTrue(TEXT("The counter changes every day"),!Algo::AllOf(Today,[&](FName Item){ return Last.Contains(Item); }));
            Last=Today;
            Seen.Append(Today);
        }
        TestEqual(TEXT("Everything comes round"),Seen.Num(),TownItems::Furniture().Num()-1);
    }
    return true;
}

namespace TownMarketTest
{
struct FVisit
{
    double Deadline=FPlatformTime::Seconds()+90;
    double Next=.4;
    int32 Phase=0;
    TArray<FTownStack> Kept;
};
}

DEFINE_LATENT_AUTOMATION_COMMAND_TWO_PARAMETER(FTownMarketRoute,FAutomationTestBase*,Test,TSharedPtr<TownMarketTest::FVisit>,Visit);

bool FTownMarketRoute::Update()
{
    using ECraft=ETownCraftResult;
    using ETrade=ETownTradeResult;
    if (FPlatformTime::Seconds()>Visit->Deadline)
    {
        Test->AddError(FString::Printf(TEXT("Market timed out in phase %d"),Visit->Phase));
        return true;
    }
    UWorld* World=GEditor->PlayWorld;
    if (!World || !World->HasBegunPlay() || World->GetTimeSeconds()<Visit->Next) return false;
    auto* PC=Cast<ATownController>(World->GetFirstPlayerController());
    auto* Player=PC ? PC->GetPawn<ATownPlayerCharacter>() : nullptr;
    if (!Test->TestNotNull(TEXT("Player"),Player)) return true;
    auto* Bag=Player->Inventory.Get();
    auto* Wallet=Player->Wallet.Get();
    auto* Book=Player->Recipes.Get();
    auto* Shop=World->GetSubsystem<UTownShopSubsystem>();
    auto* Crafting=World->GetSubsystem<UTownCraftingSubsystem>();
    auto* Actions=World->GetSubsystem<UTownInteractionSubsystem>();
    auto* Clock=World->GetSubsystem<UTownClockSubsystem>();
    auto* Layout=World->GetSubsystem<UTownDecorationSubsystem>();
    auto* Forage=World->GetSubsystem<UTownForageSubsystem>();
    auto* Saves=World->GetSubsystem<UTownOrchardSaveSubsystem>();
    auto* Table=PC->GetLocalPlayer()->GetSubsystem<UTownCraftTable>();
    auto* Counter=PC->GetLocalPlayer()->GetSubsystem<UTownShopVisit>();
    TActorIterator<ATownStall> Stall(World);
    if (!Test->TestTrue(TEXT("The stall stands on the island"),bool(Stall))) return true;
    const FVector Front=Stall->Landing();
    const auto Stand=[&](FVector Place)
    {
        Place.Z=92;
        Player->SetActorLocation(Place,false,nullptr,ETeleportType::TeleportPhysics);
    };
    const auto Press=[&]{ return Player->GetAbilitySystemComponent()->TryActivateAbilityByClass(UTownInteractAbility::StaticClass()); };
    const auto Empty=[&]
    {
        for (int32 I=0;I<Bag->Capacity;++I) if (const auto Slot=Bag->GetSlot(I); !Slot.IsEmpty()) Bag->RemoveAt(I,Slot.Quantity);
    };
    const auto Wait=[&](float Seconds)
    {
        ++Visit->Phase;
        Visit->Next=World->GetTimeSeconds()+Seconds;
        return false;
    };
    const auto Working=[&]{ return Player->GetAbilitySystemComponent()->HasMatchingGameplayTag(TownTags::Crafting); };
    const auto Lying=[&](FName Item)
    {
        int32 Count=0;
        for (TActorIterator<ATownPickup> It(World);It;++It) Count+=It->ItemId()==Item;
        return Count;
    };
    const FIntPoint Bench(58,50);
    switch (Visit->Phase)
    {
    case 0:
    {
        Test->TestTrue(TEXT("Open moving parcel"),Saves->OfferFurniture(Player));
        Test->TestTrue(TEXT("A gift to begin with"),Bag->Count(TownItems::Workbench)==1 && Wallet->Balance()==500);
        const auto& Today=Shop->Offers(Player);
        Test->TestTrue(TEXT("No shopping from afar"),Shop->Buy(Player,0,Today[0].Item)==ETrade::Closed && Shop->Sell(Player,0,1)==ETrade::Closed);
        Test->TestTrue(TEXT("No furniture in front of the counter"),Layout->Place(Player,Bag->FindSlot(TownItems::Chair),
            [&]{ FTownFurnishing Piece{TownItems::Chair,{},0}; Layout->IslandGrid()->WorldToCell(Front,Piece.Cell); return Piece; }())==ETownEditResult::Reserved);
        Stand(Front);
        auto* Point=Actions->FindNearest(Player);
        if (!Test->TestTrue(TEXT("Counter in reach"),Point==Stall->Point) || !Test->TestTrue(TEXT("Browse"),Press() && Shop->IsTrading(Player) && Counter->IsOpen())) return true;

        Test->TestEqual(TEXT("Eight lines"),Today.Num(),8);
        const int32 Cloth=Today.IndexOfByPredicate([](const auto& O){ return O.Item==TownItems::Cloth; });
        Test->TestTrue(TEXT("Buy by clicking"),[&]{ PC->ClickBag(FName(TEXT("ShopOffer"),Cloth+1)); return Bag->Count(TownItems::Cloth)==1 &&
            Wallet->Balance()==440 && Shop->Offers(Player)[Cloth].Stock==9; }());
        Test->TestTrue(TEXT("A stale click buys nothing"),Shop->Buy(Player,Cloth,TownItems::Sofa)==ETrade::SoldOut && Shop->Buy(Player,99,TownItems::Cloth)==ETrade::SoldOut);
        for (int32 I=0;I<7;++I) Test->TestTrue(TEXT("More cloth"),Shop->Buy(Player,Cloth,TownItems::Cloth)==ETrade::Ok);
        const auto Before=Bag->Snapshot();
        Test->TestTrue(TEXT("Too poor changes nothing"),Wallet->Balance()==20 && Shop->Buy(Player,Cloth,TownItems::Cloth)==ETrade::Poor &&
            Wallet->Balance()==20 && Bag->Snapshot()==Before && Shop->Offers(Player)[Cloth].Stock==2);
        Wallet->Restore(5000);
        Shop->Buy(Player,Cloth,TownItems::Cloth);
        Shop->Buy(Player,Cloth,TownItems::Cloth);
        Test->TestTrue(TEXT("Sold out"),Shop->Buy(Player,Cloth,TownItems::Cloth)==ETrade::SoldOut && Bag->Count(TownItems::Cloth)==10);

        const int32 Card=Today.IndexOfByPredicate([](const auto& O){ return O.bRecipe; });
        const FName Lesson=Today[Card].Item;
        const int32 Coins=Wallet->Balance(),Slots=Bag->OccupiedSlots();
        Test->TestTrue(TEXT("A recipe card teaches"),!Book->Knows(Lesson) && Shop->Buy(Player,Card,Lesson)==ETrade::Ok && Book->Knows(Lesson) &&
            Wallet->Balance()==Coins-Today[Card].Price && Bag->OccupiedSlots()==Slots);
        Test->TestTrue(TEXT("Not twice"),Shop->Buy(Player,Card,Lesson)==ETrade::Known);

        // Sell.
        Bag->TryAdd(TownItems::Koi,2);
        const int32 Koi=Bag->FindSlot(TownItems::Koi),Purse=Wallet->Balance();
        PC->ClickBag(TEXT("ShopSellTab"));
        PC->ClickBag(FName(TEXT("ShopSlot"),Koi+1));
        PC->ClickBag(TEXT("ShopSellOne"));
        Test->TestTrue(TEXT("Half price"),Counter->IsSelling() && Wallet->Balance()==Purse+200 && Bag->Count(TownItems::Koi)==1);
        Test->TestTrue(TEXT("Not more than you have"),Shop->Sell(Player,Koi,2)==ETrade::Unsellable && Shop->Sell(Player,Koi,0)==ETrade::Unsellable);
        Test->TestTrue(TEXT("The rod stays"),Shop->Sell(Player,Bag->FindSlot(TownItems::Rod),1)==ETrade::Unsellable && Bag->Count(TownItems::Rod)==1);
        Wallet->Restore(UTownWalletComponent::Limit);
        Test->TestTrue(TEXT("A full purse keeps the item"),Shop->Sell(Player,Koi,1)==ETrade::NoSpace && Bag->Count(TownItems::Koi)==1);
        Wallet->Restore(5000);

        // Full bag.
        Visit->Kept=Bag->Snapshot();
        Empty();
        for (int32 I=0;I<Bag->Capacity;++I) Bag->TryAdd(TownItems::Apple,10);
        Test->TestTrue(TEXT("A full bag is not charged"),Shop->Buy(Player,0,Today[0].Item)==ETrade::NoSpace && Wallet->Balance()==5000);
        Bag->Restore(Visit->Kept);

        const auto Old=Today;
        const auto Record=Shop->Snapshot();
        Clock->SkipTo(ETownPhase::Night);
        Test->TestEqual(TEXT("Same day, still sold out"),Shop->Offers(Player)[Cloth].Stock,0);
        Clock->SkipTo(ETownPhase::Morning);
        const auto Tomorrow=Shop->Offers(Player);
        int32 Same=0;
        for (int32 I=0;I<4;++I) Same+=Old.ContainsByPredicate([&](const auto& O){ return O.Item==Tomorrow[I].Item; });
        Test->TestTrue(TEXT("New goods in the morning"),Same<4 && Shop->Snapshot().Day==Clock->Day() && Tomorrow[Cloth].Stock==10);
        Test->TestTrue(TEXT("Keep the seed"),Shop->Snapshot().Seed==Record.Seed);

        PC->ToggleBag();
        Test->TestTrue(TEXT("The bag closes the counter"),PC->bBagOpen && !Shop->IsTrading(Player));
        PC->ToggleBag();
        Press();
        Test->TestTrue(TEXT("Browse again"),Shop->IsTrading(Player));
        Press();
        Test->TestFalse(TEXT("The same key leaves"),Shop->IsTrading(Player));

        // Workbench.
        Test->TestTrue(TEXT("Put the workbench down"),Layout->Place(Player,Bag->FindSlot(TownItems::Workbench),{TownItems::Workbench,Bench,0})==ETownEditResult::Ok);
        const auto Where=Layout->PieceTransform(NAME_None,Layout->At(Bench));
        Stand(Where.GetLocation()+Where.GetUnitAxis(EAxis::X)*105.);
        return Wait(.2f);
    }
    case 1:
    {
        TStaticArray<FName,FTownRecipe::Cells> Board{InPlace};
        Board[0]=Board[1]=TownItems::Branch;
        Test->TestTrue(TEXT("Not without a bench"),Crafting->Begin(Player,MakeArrayView(Board))==ECraft::NoBench);
        auto* Point=Actions->FindNearest(Player);
        if (!Test->TestTrue(TEXT("Workbench in reach"),Point && Point->Action==ETownAction::Craft && Press() && Table->IsOpen())) return true;
        Test->TestTrue(TEXT("Missing materials"),Crafting->Begin(Player,MakeArrayView(Board))==ECraft::Missing && !Working());
        Bag->TryAdd(TownItems::Branch,3);
        const int32 Branch=TownItems::Catalog().IndexOfByPredicate([](const auto& I){ return I.Id==TownItems::Branch; });
        PC->ClickBag(FName(TEXT("CraftItem"),Branch+1));
        for (const int32 Cell : {5,6,7}) PC->ClickBag(FName(TEXT("CraftCell"),Cell+1));
        Test->TestTrue(TEXT("Laying out spends nothing"),Table->Left(TownItems::Branch)==0 && Bag->Count(TownItems::Branch)==3);
        PC->ClickBag(FName(TEXT("CraftCell"),9));
        Test->TestTrue(TEXT("Cannot lay out more than the bag holds"),Table->Board()[8].IsNone());
        Test->TestTrue(TEXT("No such shape"),!Table->Craft() && !Working());
        PC->ClickBag(FName(TEXT("CraftCell"),6));
        PC->ClickBag(TEXT("CraftMake"));
        Test->TestTrue(TEXT("Working, materials still in the bag"),Working() && Crafting->IsWorking(Player) && Bag->Count(TownItems::Branch)==3 && !Bag->Count(TownItems::Plank));
        Test->TestTrue(TEXT("One job at a time"),Crafting->Begin(Player,Table->Board())==ECraft::Busy);
        return Wait(.9f);
    }
    case 2:
        Test->TestTrue(TEXT("Two branches, three planks"),!Working() && Bag->Count(TownItems::Branch)==1 && Bag->Count(TownItems::Plank)==3);
        Test->TestTrue(TEXT("Still at the bench"),Table->IsOpen());
        // Walk away in the middle.
        Bag->TryAdd(TownItems::Branch,3);
        Test->TestTrue(TEXT("Start again"),Table->Show(TownItems::Plank) && Table->Craft());
        Actions->CancelFor(Player);
        Test->TestTrue(TEXT("Leaving stops the work"),!Working() && !Crafting->IsWorking(Player));
        return Wait(.9f);
    case 3:
        Test->TestTrue(TEXT("Nothing was spent"),Bag->Count(TownItems::Branch)==4 && Bag->Count(TownItems::Plank)==3);
        // Lose a material in the middle.
        Test->TestTrue(TEXT("Back to work"),Press() && Table->Craft());
        Bag->RemoveAt(Bag->FindSlot(TownItems::Branch),4);
        return Wait(.9f);
    case 4:
        Test->TestTrue(TEXT("No result without materials"),Bag->Count(TownItems::Plank)==3 && !Bag->Count(TownItems::Branch));
        // Take the bench away in the middle.
        Bag->TryAdd(TownItems::Branch,2);
        Test->TestTrue(TEXT("Once more"),Table->Craft());
        Test->TestTrue(TEXT("Collect the bench"),Layout->Take(Player,Bench)==ETownEditResult::Ok && !Working() && !Table->IsOpen());
        Test->TestTrue(TEXT("Put it back"),Layout->Place(Player,Bag->FindSlot(TownItems::Workbench),{TownItems::Workbench,Bench,0})==ETownEditResult::Ok);
        return Wait(.9f);
    case 5:
    {
        Test->TestTrue(TEXT("Branches survived"),Bag->Count(TownItems::Branch)==2 && Bag->Count(TownItems::Plank)==3);
        // Discover something by trying, into a bag with no free slot.
        Book->Restore({});
        Empty();
        Bag->TryAdd(TownItems::Plank,6);
        Bag->TryAdd(TownItems::Stone,2);
        for (int32 I=2;I<Bag->Capacity;++I) Bag->TryAdd(TownItems::Apple,10);
        const auto* Seat=TownRecipes::Find(TownItems::Bench);
        Test->TestTrue(TEXT("Unknown recipes stay hidden"),Press() && !Table->Show(TownItems::Bench));
        Test->TestTrue(TEXT("The emptied slots make room"),Crafting->Check(Player,MakeArrayView(Seat->Shape))==ECraft::Ok);
        Bag->RemoveAt(Bag->FindSlot(TownItems::Apple),10);
        Bag->TryAdd(TownItems::Stone,5);
        Bag->TryAdd(TownItems::Plank,10);
        Bag->TryAdd(TownItems::Apple,10);
        Test->TestTrue(TEXT("No room at all"),Bag->OccupiedSlots()==Bag->Capacity && Crafting->Begin(Player,MakeArrayView(Seat->Shape))==ECraft::NoSpace);
        Bag->RemoveAt(Bag->FindSlot(TownItems::Apple),10);
        Test->TestTrue(TEXT("Try it out"),Crafting->Begin(Player,MakeArrayView(Seat->Shape))==ECraft::Ok);
        return Wait(.9f);
    }
    case 6:
    {
        Test->TestTrue(TEXT("Made and discovered"),Bag->Count(TownItems::Bench)==1 && Book->Knows(TownItems::Bench) && Table->Show(TownItems::Bench));
        PC->LeaveVisit();
        Test->TestFalse(TEXT("Leave the bench"),Table->IsOpen());

        // Foraging.
        Forage->Start();
        for (const FName Item : {TownItems::Branch,TownItems::Stone,TownItems::Flower,TownItems::Shell})
            Test->TestTrue(Item.ToString()+TEXT(" lies on the island"),Lying(Item)>=UTownForageSubsystem::Limit(Item)/2 && Lying(Item)<=UTownForageSubsystem::Limit(Item));
        const auto* Grid=Layout->IslandGrid();
        for (TActorIterator<ATownPickup> It(World);It;++It)
        {
            FIntPoint Cell;
            const bool bOn=Grid->WorldToCell(It->RestLocation(),Cell);
            Test->TestTrue(TEXT("On open ground"),bOn && Layout->At(Cell).Item.IsNone());
            Test->TestTrue(TEXT("Shells on the sand, the rest inland"),bOn && (It->ItemId()!=TownItems::Shell || !Grid->IsInEditableBounds(Cell,{1,1})));
        }
        for (int32 I=0;I<9;++I) Clock->SkipTo(ETownPhase((int32(Clock->Phase())+1)%4));
        for (const FName Item : {TownItems::Branch,TownItems::Stone,TownItems::Flower,TownItems::Shell})
            Test->TestTrue(Item.ToString()+TEXT(" never piles up"),Lying(Item)<=UTownForageSubsystem::Limit(Item));
        Test->TestEqual(TEXT("Remember the quarter"),Forage->LastQuarter(),Clock->Quarter());
        ATownPickup* Found=nullptr;
        for (TActorIterator<ATownPickup> It(World);It && !Found;++It) if (It->ItemId()==TownItems::Branch) Found=*It;
        if (!Test->TestNotNull(TEXT("A branch to pick up"),Found)) return true;
        Empty();
        Stand(Found->GetActorLocation()+FVector(-60,0,0));
        Test->TestTrue(TEXT("Pick up a branch"),Press() && Bag->Count(TownItems::Branch)==1);
        Forage->Stop();

        // Neighbours browse, too.
        auto* Miso=World->GetSubsystem<UTownNeighborSubsystem>()->ResidentAt(TEXT("Miso"));
        World->GetSubsystem<UTownRoutineSubsystem>()->Start();
        bool bCame=false;
        for (int32 I=0;I<20 && !bCame;++I) bCame=World->GetSubsystem<UTownRoutineSubsystem>()->Send(*Miso,ETownErrand::Market,true);
        Test->TestTrue(TEXT("A neighbour at the stall"),bCame && Miso->Routine->Topic()==TownTopics::Market && FVector::Dist2D(Miso->GetActorLocation(),Front)<330.);
        World->GetSubsystem<UTownRoutineSubsystem>()->Stop();
        return Wait(.2f);
    }
    case 7:
    {
        Bag->Restore(Visit->Kept);
        Wallet->Restore(777);
        Stand(Front);
        Press();
        Shop->Offers(Player);
        const int32 Cloth=5;
        Test->TestTrue(TEXT("Buy before saving"),Shop->Buy(Player,Cloth,TownItems::Cloth)==ETrade::Ok);
        Actions->CancelFor(Player);
        auto* State=Saves->Capture(Player);
        TArray<uint8> Bytes;
        UGameplayStatics::SaveGameToMemory(State,Bytes);
        auto* Read=Cast<UTownOrchardSave>(UGameplayStatics::LoadGameFromMemory(Bytes));
        if (!Test->TestTrue(TEXT("Current save format"),Read && Read->Version==UTownOrchardSave::CurrentVersion && Read->Personal.Coins==717)) return true;
        const auto Goods=UTownShopSubsystem::FurnitureFor(Read->Island.Shop.Seed,Read->Island.Shop.Day);
        Wallet->Restore(1);
        Book->Restore({});
        Shop->Restore({});
        Test->TestTrue(TEXT("Round trip"),Saves->Restore(Player,Read) && Wallet->Balance()==717 && Book->Knows(TownItems::Bench) &&
            Shop->Offers(Player)[Cloth].Stock==9 && Shop->Offers(Player)[0].Item==Goods[0] && Forage->LastQuarter()==Clock->Quarter());
        Read->Personal.Coins=-5;
        Test->TestFalse(TEXT("Negative coins refused"),Saves->Restore(Player,Read));
        Read->Personal.Coins=5;
        Read->Island.Shop.Sold.Init(1,40);
        Test->TestFalse(TEXT("Broken shop refused"),Saves->Restore(Player,Read));

        // A village from before the stall, with a sofa and a path where it now stands.
        auto* Old=Saves->Capture(Player);
        FIntPoint Under,Before;
        Layout->IslandGrid()->WorldToCell(Stall->GetActorLocation(),Under);
        Layout->IslandGrid()->WorldToCell(Front,Before);
        Old->Island.Layout.Furniture={{TownItems::Sofa,Under,0},{TownItems::Chair,Before,0},{TownItems::Chair,{58,50},0}};
        Old->Island.Layout.Paths={{Under,ETownPath::Stone},{FIntPoint(58,53),ETownPath::Stone}};
        Old->Personal.Coins=UTownWalletComponent::Starting;
        Old->Personal.Recipes.Reset();
        Old->Island.Shop={};
        Old->Island.Forage=INDEX_NONE;
        const int32 Sofas=Bag->Count(TownItems::Sofa),Chairs=Bag->Count(TownItems::Chair);
        Test->TestFalse(TEXT("A new save may not overlap the stall"),Saves->Restore(Player,Old));
        Old->SetVersion(4);
        Test->TestTrue(TEXT("An old save makes room and loses nothing"),Saves->Restore(Player,Old) && Bag->Count(TownItems::Sofa)==Sofas+1 &&
            Bag->Count(TownItems::Chair)==Chairs+1 && Layout->At({58,50}).Item==TownItems::Chair && Layout->PathAt({58,53})==ETownPath::Stone &&
            Wallet->Balance()==500 && Saves->Capture(Player)->Island.Layout.Furniture.Num()==1);
        for (auto& Slot : Old->Personal.Bag) Slot={TownItems::Apple,10};
        Old->Personal.Bag[0]={TownItems::Rod,1};
        Test->TestTrue(TEXT("Without room it is paid for in full"),Saves->Restore(Player,Old) && Wallet->Balance()==500+640+240);
        return true;
    }
    default: return true;
    }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTownMarketTest,"SubProject.Market.RoutePIE",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FTownMarketTest::RunTest(const FString& Parameters)
{
    FAutomationEditorCommonUtils::LoadMap(FPaths::ProjectContentDir()/TEXT("SubProject/Town/Orchard/L_Orchard.umap"));
    ADD_LATENT_AUTOMATION_COMMAND(FStartPIECommand(false));
    ADD_LATENT_AUTOMATION_COMMAND(FTownMarketRoute(this,MakeShared<TownMarketTest::FVisit>()));
    ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
    return true;
}
#endif
