#include "Town/Shop/TownShopSubsystem.h"
#include "Algo/AllOf.h"
#include "Core/Audio/TownFeedback.h"
#include "Core/Character/TownCharacterBase.h"
#include "Core/Crafting/TownRecipeBookComponent.h"
#include "Core/Crafting/TownRecipes.h"
#include "Core/Interaction/TownInteractionPoint.h"
#include "Core/Interaction/TownInteractionSubsystem.h"
#include "Core/Inventory/TownInventoryComponent.h"
#include "Core/Time/TownClockSubsystem.h"
#include "Core/Trade/TownDealSubsystem.h"
#include "Core/Wallet/TownWalletComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Player/Catalog/TownFurnitureBookComponent.h"

#define LOCTEXT_NAMESPACE "TownShop"

namespace
{
constexpr int32 Lines=8;
const FName StallDesk(TEXT("Stall"));

void Shuffle(TArray<FName>& Items,FRandomStream& Random)
{
    for (int32 I=Items.Num()-1;I>0;--I) Items.Swap(I,Random.RandRange(0,I));
}
}

void UTownShopSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
    FTownDesk Desk;
    Desk.Hold=[this](ATownCharacterBase& Guest,FTownDeal& Deal,uint8& Reason)
    {
        const auto& List=Offers(&Guest);
        const bool bSame=List.IsValidIndex(Deal.Line) && List[Deal.Line].Item==Deal.Item;
        // The guest's computer knows their purse and has looked for room already.
        if (!IsTrading(&Guest) || !bSame || List[Deal.Line].Stock<=0)
        {
            Reason=uint8(IsTrading(&Guest) ? ETownTradeResult::SoldOut : ETownTradeResult::Closed);
            return ETownDealAnswer::No;
        }
        auto& Offer=Today[Deal.Line];
        Deal.Quantity=Offer.Quantity;
        Deal.Price=Offer.Price;
        Deal.bLesson=Offer.bRecipe;
        Deal.Ticket=Record.Day;
        --Offer.Stock;
        ++Record.Sold[Deal.Line];
        return ETownDealAnswer::Ready;
    };
    Desk.Settle=[this](ATownCharacterBase* Guest,const FTownDeal& Deal,bool bPaid)
    {
        // Yesterday's goods are gone from the counter anyway.
        if (!bPaid && Deal.Ticket==Record.Day && Today.IsValidIndex(Deal.Line) && Record.Sold.IsValidIndex(Deal.Line))
        {
            ++Today[Deal.Line].Stock;
            --Record.Sold[Deal.Line];
        }
        OnChanged.Broadcast();
    };
    Desk.Take=[this](ATownCharacterBase& Guest,const FTownDeal& Deal)
    {
        auto Result=ETownTradeResult::Ok;
        const auto* Book=Guest.FindComponentByClass<UTownRecipeBookComponent>();
        const auto* Wallet=Guest.FindComponentByClass<UTownWalletComponent>();
        if (!TownItems::Find(Deal.Item) || !Wallet || !Wallet->CanPay(Deal.Price)) Result=ETownTradeResult::Poor;
        else if (Deal.bLesson && (!Book || Book->Knows(Deal.Item))) Result=ETownTradeResult::Known;
        else if (!Deal.bLesson && !Guest.Inventory->CanAdd(Deal.Item,Deal.Quantity)) Result=ETownTradeResult::NoSpace;
        if (Result==ETownTradeResult::Ok && !Receive(Guest,Deal.Item,Deal.Quantity,Deal.Price,Deal.bLesson)) Result=ETownTradeResult::NoSpace;
        if (Result!=ETownTradeResult::Ok) Guest.Tell(Reason(Result),TEXT("Full"));
        return Result==ETownTradeResult::Ok;
    };
    Desk.Declined=[](ATownCharacterBase& Guest,uint8 Result)
    {
        if (const FText Words=Reason(ETownTradeResult(Result)); !Words.IsEmpty()) Guest.Tell(Words,TEXT("Full"));
    };
    Collection.InitializeDependency<UTownDealSubsystem>()->Register(StallDesk,MoveTemp(Desk));
}

FText UTownShopSubsystem::Reason(ETownTradeResult Result)
{
    switch (Result)
    {
    case ETownTradeResult::SoldOut: return NSLOCTEXT("TownVisit","SoldOut","오늘은 다 팔렸어요.");
    case ETownTradeResult::Poor: return NSLOCTEXT("TownVisit","Poor","가진 돈으로는 조금 모자라요.");
    case ETownTradeResult::NoSpace: return NSLOCTEXT("TownVisit","NoSpace","더 담을 자리가 없어요.");
    case ETownTradeResult::Known: return NSLOCTEXT("TownVisit","Known","이미 알고 있는 제작법이에요.");
    case ETownTradeResult::Unsellable: return NSLOCTEXT("TownVisit","Keep","이건 팔 수 없어요.");
    default: return {};
    }
}

void UTownShopSubsystem::Show(const TArray<FTownOffer>& Offers)
{
    bShown=true;
    Today=Offers;
}

bool UTownShopSubsystem::IsTrading(ATownCharacterBase* User) const
{
    const auto* Actions=GetWorld()->GetSubsystem<UTownInteractionSubsystem>();
    const auto* Point=IsValid(User) ? Actions->ActivePoint(User) : nullptr;
    return Point && Point->Action==ETownAction::Shop && Actions->CheckActive(User)==ETownInteractionResult::Available;
}

namespace
{
TArray<FName> DailyDeal(int32 Seed,int32 Day,bool bLegacy)
{
    constexpr int32 DailyFurniture=UTownShopSubsystem::DailyFurniture;
    // Versions 5-8 shuffled exactly these IDs and saved just the line numbers.
    TArray<FName> Pool;
    if (bLegacy)
    {
        using namespace TownItems;
        Pool={Fence,Chair,Lamp,Bench,Sign,Bed,Desk,Sofa,Table,Planter,Shelf,Campfire,Stool};
    }
    else
    {
        for (FName Item : TownItems::Furniture()) if (Item!=TownItems::Workbench) Pool.Add(Item);
    }
    const int32 Cycle=bLegacy ? Pool.Num()/DailyFurniture : FMath::DivideAndRoundUp(Pool.Num(),DailyFurniture);
    const int32 Index=FMath::Max(0,Day-1);
    const auto Deal=[&](int32 Round)
    {
        auto Items=Pool;
        FRandomStream Random(int32(HashCombine(uint32(Seed),uint32(Round)*7919u)));
        Shuffle(Items,Random);
        // A short final day must include the tail; fill its spare positions from day one.
        for (int32 I=0;Items.Num()<Cycle*DailyFurniture;++I) Items.Add(FName(Items[I]));
        return Items;
    };
    auto Items=Deal(Index/Cycle);
    if (Index%Cycle==0 && Index>0)
    {
        // The first day of a new round must not repeat the last day of the round before.
        const auto Before=Deal(Index/Cycle-1);
        const auto Yesterday=MakeArrayView(Before).Mid((Cycle-1)*DailyFurniture,DailyFurniture);
        const auto First=MakeArrayView(Items).Mid(0,DailyFurniture);
        if (Algo::AllOf(First,[&](FName Item){ return Yesterday.Contains(Item); }))
            Items.Swap(0,bLegacy ? Items.Num()-1 : DailyFurniture);
    }
    return TArray<FName>(MakeArrayView(Items).Mid((Index%Cycle)*DailyFurniture,DailyFurniture));
}

}
TArray<FName> UTownShopSubsystem::FurnitureFor(int32 Seed,int32 Day)
{
    return DailyDeal(Seed,Day,false);
}

const TArray<FTownOffer>& UTownShopSubsystem::Offers(ATownCharacterBase* User)
{
    if (bShown) return Today;
    // The card is chosen for whoever lives here.
    if (User && User->IsVisitor())
    {
        const auto* PC=GetWorld()->GetFirstPlayerController();
        User=PC && PC->IsLocalController() ? PC->GetPawn<ATownCharacterBase>() : nullptr;
    }
    const int32 Day=GetWorld()->GetSubsystem<UTownClockSubsystem>()->Day();
    if (Record.Day==Day && !Today.IsEmpty()) return Today;
    if (!Record.Seed) Record.Seed=FMath::RandRange(1,MAX_int32-1);
    if (Record.Day!=Day)
    {
        Record.Day=Day;
        Record.Sold.Reset();
        Record.Display.Reset();
        Record.Card=NAME_None;
        OnChanged.Broadcast();
    }
    Record.Sold.SetNumZeroed(Lines);
    FRandomStream Random(int32(HashCombine(uint32(Record.Seed),uint32(Day)*104729u)));

    if (Record.Card.IsNone())
    {
        const auto* Book=User ? User->FindComponentByClass<UTownRecipeBookComponent>() : nullptr;
        TArray<FName> Unknown;
        for (const auto& Recipe : TownRecipes::All())
            if (!Recipe.bBasic && (!Book || !Book->Knows(Recipe.Result))) Unknown.Add(Recipe.Result);
        if (!Unknown.IsEmpty()) Record.Card=Unknown[Random.RandRange(0,Unknown.Num()-1)];
    }

    Today.Reset();
    const auto Add=[&](FName Item,int32 Quantity,int32 Stock)
    {
        Today.Add({Item,Quantity,TownItems::Find(Item)->Price*Quantity,Stock,false});
    };
    if (Record.Display.IsEmpty()) Record.Display=FurnitureFor(Record.Seed,Day);
    for (const FName Item : Record.Display) Add(Item,Item==TownItems::Fence ? 5 : 1,2);
    const FName Goods[]={TownItems::Branch,TownItems::Stone,TownItems::Flower,TownItems::Shell};
    const FName Bundle=Goods[(uint32(Record.Seed)+uint32(Day))%UE_ARRAY_COUNT(Goods)];
    Add(Bundle,Bundle==TownItems::Branch || Bundle==TownItems::Stone ? 10 : 5,2);
    Add(TownItems::Cloth,1,10);
    Add(TownItems::Workbench,1,1);
    if (!Record.Card.IsNone()) Today.Add({Record.Card,1,FMath::Max(60,TownItems::Find(Record.Card)->Price/2),1,true});
    for (int32 I=0;I<Today.Num();++I) Today[I].Stock=FMath::Max(0,Today[I].Stock-Record.Sold[I]);
    return Today;
}

ETownTradeResult UTownShopSubsystem::CheckBuy(ATownCharacterBase* User,int32 Index,FName Expected)
{
    using E=ETownTradeResult;
    const auto* Wallet=User ? User->FindComponentByClass<UTownWalletComponent>() : nullptr;
    if (!Wallet || !IsTrading(User)) return E::Closed;
    const auto& List=Offers(User);
    if (!List.IsValidIndex(Index) || List[Index].Item!=Expected) return E::SoldOut;
    const auto& Offer=List[Index];
    if (Offer.bRecipe)
    {
        const auto* Book=User->FindComponentByClass<UTownRecipeBookComponent>();
        if (!Book) return E::Closed;
        if (Book->Knows(Offer.Item)) return E::Known;
    }
    if (Offer.Stock<=0) return E::SoldOut;
    if (!Wallet->CanPay(Offer.Price)) return E::Poor;
    return Offer.bRecipe || User->Inventory->CanAdd(Offer.Item,Offer.Quantity) ? E::Ok : E::NoSpace;
}

// Pays and receives, or changes nothing.
bool UTownShopSubsystem::Receive(ATownCharacterBase& User,FName Item,int32 Quantity,int32 Price,bool bRecipe)
{
    auto* Wallet=User.FindComponentByClass<UTownWalletComponent>();
    if (!Wallet->Pay(Price)) return false;
    if (!(bRecipe ? User.FindComponentByClass<UTownRecipeBookComponent>()->Learn(Item) : User.Inventory->TryAdd(Item,Quantity)))
    {
        verify(Wallet->Earn(Price));
        return false;
    }
    if (User.IsPlayerControlled())
    {
        const FText Name=TownItems::Find(Item)->Name;
        GetWorld()->GetSubsystem<UTownFeedback>()->Notify(bRecipe ?
            FText::Format(LOCTEXT("Learned","{0} 제작법을 배웠어요!"),Name) :
            FText::Format(LOCTEXT("Bought","{0}  +{1}"),Name,Quantity),TEXT("Coin"),Item);
    }
    return true;
}

ETownTradeResult UTownShopSubsystem::Buy(ATownCharacterBase* User,int32 Index,FName Expected)
{
    using E=ETownTradeResult;
    const auto Result=CheckBuy(User,Index,Expected);
    if (Result!=E::Ok) return Result;
    if (User->IsVisitor())
    {
        FTownDeal Deal;
        Deal.Desk=StallDesk;
        Deal.Line=Index;
        Deal.Item=Expected;
        GetWorld()->GetSubsystem<UTownDealSubsystem>()->Ask(*User,Deal);
        return E::Asked;
    }
    const FTownOffer Offer=Today[Index];
    // Take the unit off the counter first, so a listener can never buy it twice.
    --Today[Index].Stock;
    ++Record.Sold[Index];
    if (!Receive(*User,Offer.Item,Offer.Quantity,Offer.Price,Offer.bRecipe))
    {
        ++Today[Index].Stock;
        --Record.Sold[Index];
        return E::NoSpace;
    }
    OnChanged.Broadcast();
    return E::Ok;
}

ETownTradeResult UTownShopSubsystem::Sell(ATownCharacterBase* User,int32 Slot,int32 Quantity)
{
    using E=ETownTradeResult;
    auto* Wallet=User ? User->FindComponentByClass<UTownWalletComponent>() : nullptr;
    if (!Wallet || !IsTrading(User)) return E::Closed;
    const FTownStack Stack=User->Inventory->GetSlot(Slot);
    const auto* Spec=TownItems::Find(Stack.Item);
    if (!Spec || Spec->SalePrice()<=0 || Quantity<=0 || Quantity>Stack.Quantity) return E::Unsellable;
    const int32 Total=Spec->SalePrice()*Quantity;
    if (!Wallet->CanEarn(Total)) return E::NoSpace;
    if (!User->Inventory->RemoveAt(Slot,Quantity)) return E::Unsellable;
    if (!Wallet->Earn(Total))
    {
        verify(User->Inventory->TryAdd(Stack.Item,Quantity));
        return E::NoSpace;
    }
    if (User->IsPlayerControlled())
        GetWorld()->GetSubsystem<UTownFeedback>()->Notify(FText::Format(LOCTEXT("Sold","+{0}"),
            UTownWalletComponent::Format(Total)),TEXT("Coin"),Stack.Item);
    return E::Ok;
}

ETownTradeResult UTownShopSubsystem::CheckOrder(ATownCharacterBase* User,FName Item) const
{
    using E=ETownTradeResult;
    if (bOrdering || !IsValid(User) || User->GetWorld()!=GetWorld() || !User->IsPlayerControlled() || User->IsVisitor()) return E::Closed;
    const auto* Book=User->FindComponentByClass<UTownFurnitureBookComponent>();
    const auto* Wallet=User->FindComponentByClass<UTownWalletComponent>();
    const auto* Spec=TownItems::Find(Item);
    if (!Spec || !Spec->IsFurniture() || !Book || !Book->Knows(Item) || !Wallet || Spec->Price<=0) return E::Closed;
    if (!Wallet->CanPay(Spec->Price)) return E::Poor;
    return User->Inventory->CanAdd(Item) ? E::Ok : E::NoSpace;
}

ETownTradeResult UTownShopSubsystem::Order(ATownCharacterBase* User,FName Item)
{
    using E=ETownTradeResult;
    const E State=CheckOrder(User,Item);
    if (State!=E::Ok) return State;
    TGuardValue<bool> Guard(bOrdering,true);
    auto* Wallet=User->FindComponentByClass<UTownWalletComponent>();
    const int32 Price=TownItems::Find(Item)->Price;
    if (!Wallet->Pay(Price)) return E::Poor;
    if (!User->Inventory->TryAdd(Item))
    {
        verify(Wallet->Earn(Price));
        return E::NoSpace;
    }
    GetWorld()->GetSubsystem<UTownFeedback>()->Play(TEXT("Coin"));
    return E::Ok;
}

bool UTownShopSubsystem::IsValidSnapshot(const FTownShopRecord& Saved)
{
    if (Saved.Seed<0 || Saved.Day<0 || Saved.Sold.Num()>Lines) return false;
    for (const int32 Count : Saved.Sold) if (Count<0) return false;
    if (!Saved.Display.IsEmpty())
    {
        if (Saved.Display.Num()!=DailyFurniture || TSet<FName>(Saved.Display).Num()!=DailyFurniture) return false;
        for (FName Id : Saved.Display)
            if (Id==TownItems::Workbench || !TownItems::Furniture().Contains(Id)) return false;
    }
    return Saved.Card.IsNone() || TownRecipes::Find(Saved.Card);
}

bool UTownShopSubsystem::Restore(const FTownShopRecord& Saved,bool bLegacyDisplay)
{
    if (!IsValidSnapshot(Saved)) return false;
    Record=Saved;
    if (bLegacyDisplay && Record.Day>0 && Record.Seed>0 && Record.Display.IsEmpty())
        Record.Display=DailyDeal(Record.Seed,Record.Day,true);
    Today.Reset();
    return true;
}
#undef LOCTEXT_NAMESPACE
