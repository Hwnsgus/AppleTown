#include "Town/Shop/TownBoutiqueSubsystem.h"
#include "Core/Audio/TownFeedback.h"
#include "Core/Character/TownCharacterBase.h"
#include "Core/Interaction/TownInteractionPoint.h"
#include "Core/Interaction/TownInteractionSubsystem.h"
#include "Core/Time/TownClockSubsystem.h"
#include "Core/Trade/TownDealSubsystem.h"
#include "Core/Wallet/TownWalletComponent.h"
#include "Engine/World.h"
#include "NPC/Service/TownServiceManager.h"
#include "NPC/Service/TownServiceNPC.h"
#include "Player/Customization/TownStyleCatalog.h"
#include "Player/Customization/TownWardrobeSubsystem.h"
#include "Town/Environment/TownIslandSubsystem.h"

#define LOCTEXT_NAMESPACE "TownBoutique"

namespace
{
const FName BoutiqueDesk(TEXT("Boutique"));

// A round shows every shape once. Spare places on its last day are filled from its first.
TArray<FName> ShapesFor(int32 Seed,int32 Day,ETownStyleKind Kind,const TCHAR* Purpose,int32 Count)
{
    TArray<FName> Pool;
    for (const auto& Option : TownStyles::Options()) if (Option.Kind==Kind && !Option.Art.IsEmpty()) Pool.Add(Option.Id);
    TArray<FName> Result;
    if (Pool.IsEmpty()) return Result;
    const int32 Days=FMath::DivideAndRoundUp(Pool.Num(),Count),Index=FMath::Max(0,Day-1);
    auto Chance=UTownIslandSubsystem::Stream(Seed,Purpose,Index/Days);
    for (int32 I=Pool.Num()-1;I>0;--I) Pool.Swap(I,Chance.RandRange(0,I));
    for (int32 I=0;I<Count;++I) Result.Add(Pool[((Index%Days)*Count+I)%Pool.Num()]);
    return Result;
}

FName DrawColor(ETownStyleKind Kind,FRandomStream& Chance,const FTownStyleOption* Beside=nullptr)
{
    TArray<FName> Free;
    for (const auto& Option : TownStyles::Options())
        if (Option.Kind==Kind && !(Beside && TownStyles::IsSameCloth(Option.Color,Beside->Color))) Free.Add(Option.Id);
    return Free.IsEmpty() ? NAME_None : Free[Chance.RandHelper(Free.Num())];
}
}

void UTownBoutiqueSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
    FTownDesk Desk;
    Desk.Hold=[this](ATownCharacterBase& Guest,FTownDeal& Deal,uint8& Reason)
    {
        // The guest's computer knows their purse and their wardrobe.
        const auto Cloth=TownClothes::FromNumber(Deal.Line);
        const bool bOpen=IsTrading(&Guest),bHere=!Cloth.IsNone() && Cloth.Shape==Deal.Item && Display().Contains(Cloth);
        if (!bOpen || !bHere)
        {
            Reason=uint8(bOpen ? ETownClothResult::Gone : ETownClothResult::Closed);
            return ETownDealAnswer::No;
        }
        Deal.Quantity=1;
        Deal.Price=TownClothes::Price(Cloth);
        return ETownDealAnswer::Ready;
    };
    // There is one for everybody, so nothing was put aside.
    Desk.Settle=[](ATownCharacterBase*,const FTownDeal&,bool){};
    Desk.Take=[this](ATownCharacterBase& Guest,const FTownDeal& Deal)
    {
        const auto Cloth=TownClothes::FromNumber(Deal.Line);
        auto Result=ETownClothResult::Gone;
        if (Cloth.Shape==Deal.Item && !Cloth.IsNone() && Deal.Price==TownClothes::Price(Cloth)) Result=Receive(Guest,Cloth);
        if (Result!=ETownClothResult::Ok) Guest.Tell(Reason(Result),TEXT("Full"));
        return Result==ETownClothResult::Ok;
    };
    Desk.Declined=[](ATownCharacterBase& Guest,uint8 Result)
    {
        if (const FText Words=Reason(ETownClothResult(Result)); !Words.IsEmpty()) Guest.Tell(Words,TEXT("Full"));
    };
    Collection.InitializeDependency<UTownDealSubsystem>()->Register(BoutiqueDesk,MoveTemp(Desk));
}

FText UTownBoutiqueSubsystem::Reason(ETownClothResult Result)
{
    switch (Result)
    {
    case ETownClothResult::Closed: return LOCTEXT("Closed","보글 앞에서 다시 골라 주세요.");
    case ETownClothResult::Gone: return LOCTEXT("Gone","진열이 바뀌었어요. 오늘 걸린 옷에서 골라 주세요.");
    case ETownClothResult::Owned: return LOCTEXT("Owned","이미 옷장에 있어요.");
    case ETownClothResult::Poor: return LOCTEXT("Poor","가진 돈으로는 조금 모자라요.");
    case ETownClothResult::Worn: return LOCTEXT("Worn","입고 있는 것은 팔 수 없어요. 먼저 갈아입어 주세요.");
    case ETownClothResult::Missing: return LOCTEXT("Missing","옷장에 없는 옷이에요.");
    case ETownClothResult::PurseFull: return LOCTEXT("PurseFull","지갑이 가득 찼어요.");
    default: return {};
    }
}

TArray<FTownCloth> UTownBoutiqueSubsystem::DisplayFor(int32 Seed,int32 Day)
{
    TArray<FTownCloth> Result;
    auto Chance=UTownIslandSubsystem::Stream(Seed,TEXT("BoutiqueColors"),Day);
    const auto Hang=[&](FName Shape,bool bHat)
    {
        // Two of one shape on the same day, which only a short list needs, have different colors.
        for (int32 Try=0;Try<20;++Try)
        {
            FTownCloth Cloth{Shape};
            Cloth.Color=DrawColor(bHat ? ETownStyleKind::HatColor : ETownStyleKind::TopColor,Chance);
            if (!bHat) Cloth.Second=DrawColor(ETownStyleKind::BottomColor,Chance,TownStyles::Find(ETownStyleKind::TopColor,Cloth.Color));
            if (!TownClothes::IsKnown(Cloth) || Result.Contains(Cloth)) continue;
            Result.Add(Cloth);
            return;
        }
    };
    for (const FName Shape : ShapesFor(Seed,Day,ETownStyleKind::Outfit,TEXT("BoutiqueOutfits"),Outfits)) Hang(Shape,false);
    for (const FName Shape : ShapesFor(Seed,Day,ETownStyleKind::Hat,TEXT("BoutiqueHats"),Hats)) Hang(Shape,true);
    return Result;
}

TArray<FTownCloth> UTownBoutiqueSubsystem::Display() const
{
    return DisplayFor(GetWorld()->GetSubsystem<UTownIslandSubsystem>()->Seed(),GetWorld()->GetSubsystem<UTownClockSubsystem>()->Day());
}

bool UTownBoutiqueSubsystem::IsTrading(ATownCharacterBase* User) const
{
    const auto* Point=IsValid(User) ? GetWorld()->GetSubsystem<UTownInteractionSubsystem>()->ActivePoint(User) : nullptr;
    const auto* Keeper=Point ? Cast<ATownServiceNPC>(Point->GetOwner()) : nullptr;
    return Keeper && Keeper->Manager->Serves(User,ETownService::BuyClothes);
}

ETownClothResult UTownBoutiqueSubsystem::CheckBuy(ATownCharacterBase* User,const FTownCloth& Cloth) const
{
    using E=ETownClothResult;
    const auto* Wallet=User ? User->FindComponentByClass<UTownWalletComponent>() : nullptr;
    if (!Wallet || !IsTrading(User)) return E::Closed;
    if (Cloth.IsNone() || !Display().Contains(Cloth)) return E::Gone;
    if (GetWorld()->GetSubsystem<UTownWardrobeSubsystem>()->Owns(*User,Cloth)) return E::Owned;
    return Wallet->CanPay(TownClothes::Price(Cloth)) ? E::Ok : E::Poor;
}

// Pays and receives, or changes nothing.
ETownClothResult UTownBoutiqueSubsystem::Receive(ATownCharacterBase& User,const FTownCloth& Cloth) const
{
    using E=ETownClothResult;
    const auto* Closets=GetWorld()->GetSubsystem<UTownWardrobeSubsystem>();
    auto* Wallet=User.FindComponentByClass<UTownWalletComponent>();
    const int32 Price=TownClothes::Price(Cloth);
    if (!Wallet || Closets->Owns(User,Cloth)) return E::Owned;
    if (!Wallet->Pay(Price)) return E::Poor;
    if (!Closets->Receive(User,Cloth,Price))
    {
        verify(Wallet->Earn(Price));
        return E::Owned;
    }
    if (User.IsPlayerControlled())
        GetWorld()->GetSubsystem<UTownFeedback>()->Notify(FText::Format(LOCTEXT("Bought","{0}|hpp(을,를) 샀어요!  -{1}"),
            TownClothes::Name(Cloth),UTownWalletComponent::Format(Price)),TEXT("Coin"));
    return E::Ok;
}

ETownClothResult UTownBoutiqueSubsystem::Buy(ATownCharacterBase* User,const FTownCloth& Cloth)
{
    using E=ETownClothResult;
    const auto Result=CheckBuy(User,Cloth);
    if (Result!=E::Ok) return Result;
    if (!User->IsVisitor()) return Receive(*User,Cloth);
    FTownDeal Deal;
    Deal.Desk=BoutiqueDesk;
    Deal.Line=TownClothes::Number(Cloth);
    Deal.Item=Cloth.Shape;
    GetWorld()->GetSubsystem<UTownDealSubsystem>()->Ask(*User,Deal);
    return E::Asked;
}

ETownClothResult UTownBoutiqueSubsystem::CheckSell(ATownCharacterBase* User,const FTownCloth& Cloth) const
{
    using E=ETownClothResult;
    const auto* Wallet=User ? User->FindComponentByClass<UTownWalletComponent>() : nullptr;
    if (!Wallet || !IsTrading(User)) return E::Closed;
    const auto* Closets=GetWorld()->GetSubsystem<UTownWardrobeSubsystem>();
    if (Closets->IsWorn(*User,Cloth)) return E::Worn;
    const auto* Own=Closets->Spare(*User,Cloth);
    if (!Own) return E::Missing;
    return Wallet->CanEarn(TownClothes::SalePrice(*Own)) ? E::Ok : E::PurseFull;
}

ETownClothResult UTownBoutiqueSubsystem::Sell(ATownCharacterBase* User,const FTownCloth& Cloth)
{
    using E=ETownClothResult;
    const auto Result=CheckSell(User,Cloth);
    if (Result!=E::Ok) return Result;
    const auto* Closets=GetWorld()->GetSubsystem<UTownWardrobeSubsystem>();
    const int32 Money=TownClothes::SalePrice(*Closets->Spare(*User,Cloth));
    // Gone before any coin moves, so a listener of the purse can never sell it twice.
    if (!Closets->GiveAway(*User,Cloth)) return E::Missing;
    verify(User->FindComponentByClass<UTownWalletComponent>()->Earn(Money));
    if (User->IsPlayerControlled())
        GetWorld()->GetSubsystem<UTownFeedback>()->Notify(FText::Format(LOCTEXT("Sold","{0}|hpp(을,를) 팔았어요.  +{1}"),
            TownClothes::Name(Cloth),UTownWalletComponent::Format(Money)),TEXT("Coin"));
    return E::Ok;
}
#undef LOCTEXT_NAMESPACE
