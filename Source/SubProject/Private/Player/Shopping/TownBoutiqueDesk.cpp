#include "Player/Shopping/TownBoutiqueDesk.h"
#include "Core/Audio/TownFeedback.h"
#include "Core/Character/TownCharacterBase.h"
#include "Core/Interaction/TownInteractionPoint.h"
#include "Core/Interaction/TownInteractionSubsystem.h"
#include "Engine/World.h"
#include "NPC/Dialogue/TownDialogue.h"
#include "NPC/Service/TownServiceManager.h"
#include "NPC/Service/TownServiceNPC.h"
#include "Player/Customization/TownStyleCatalog.h"
#include "Player/Customization/TownStyleSubsystem.h"
#include "Player/Customization/TownWardrobeSubsystem.h"
#include "Player/Input/TownController.h"
#include "Town/Shop/TownBoutiqueSubsystem.h"

#define LOCTEXT_NAMESPACE "TownBoutique"

UTownServiceManager* UTownBoutiqueDesk::Keeper() const
{
    const auto* Point=Player.IsValid() ? Player->GetWorld()->GetSubsystem<UTownInteractionSubsystem>()->ActivePoint(Player.Get()) : nullptr;
    const auto* NPC=Point ? Cast<ATownServiceNPC>(Point->GetOwner()) : nullptr;
    return NPC ? NPC->Manager.Get() : nullptr;
}

bool UTownBoutiqueDesk::Open(ATownController* PC,bool bSell)
{
    auto* User=PC ? PC->GetPawn<ATownCharacterBase>() : nullptr;
    if (IsOpen() || !User || !User->GetWorld()->GetSubsystem<UTownBoutiqueSubsystem>()->IsTrading(User) || !Enter(PC)) return false;
    bSelling=bSell;
    Chosen=Asked=Sheet=0;
    Wish=UTownStyleSubsystem::Chosen(User);
    Say(bSell ? TownTopics::BoutiqueSell : TownTopics::BoutiqueBuy);
    Rack=Tiles();
    // Something new on the model right away. Or, when selling, the first thing that can be sold.
    for (const int32 Tile : Rack) if (!Chosen && (bSell ? !IsWorn(Tile) : !IsOwned(Tile))) Chosen=Tile;
    Pick(Chosen);
    Update(0);
    return true;
}

void UTownBoutiqueDesk::Close()
{
    Super::Close();
    Wish={};
    Speech=FText::GetEmpty();
    Rack.Reset();
    Chosen=Asked=0;
}

void UTownBoutiqueDesk::Leave()
{
    auto* PC=Holder.Get();
    Close();
    if (PC) PC->LeaveVisit();
}

bool UTownBoutiqueDesk::MayStay() const
{
    return Player->GetWorld()->GetSubsystem<UTownBoutiqueSubsystem>()->IsTrading(Player.Get());
}

TArray<int32> UTownBoutiqueDesk::Tiles() const
{
    TArray<int32> Result;
    if (!Player.IsValid()) return Result;
    if (!bSelling)
    {
        for (const auto& Cloth : Player->GetWorld()->GetSubsystem<UTownBoutiqueSubsystem>()->Display()) Result.Add(TownClothes::Number(Cloth));
        return Result;
    }
    for (const bool bHat : {false,true})
        for (const auto& Own : Player->GetWorld()->GetSubsystem<UTownWardrobeSubsystem>()->Owned(*Player))
            if (const int32 Number=TownClothes::Number(Own.Cloth); Number && TownClothes::IsHat(Own.Cloth)==bHat) Result.Add(Number);
    return Result;
}

int32 UTownBoutiqueDesk::Pages() const { return FMath::Max(1,FMath::DivideAndRoundUp(Tiles().Num(),PerPage)); }

TArray<int32> UTownBoutiqueDesk::Shown() const
{
    const auto All=Tiles();
    const int32 First=Page()*PerPage;
    return TArray<int32>(All.GetData()+First,FMath::Min(PerPage,All.Num()-First));
}

bool UTownBoutiqueDesk::IsOwned(int32 Tile) const
{
    return Player.IsValid() && Player->GetWorld()->GetSubsystem<UTownWardrobeSubsystem>()->Owns(*Player,TownClothes::FromNumber(Tile));
}

bool UTownBoutiqueDesk::IsWorn(int32 Tile) const
{
    return Player.IsValid() && Player->GetWorld()->GetSubsystem<UTownWardrobeSubsystem>()->IsWorn(*Player,TownClothes::FromNumber(Tile));
}

ETownClothResult UTownBoutiqueDesk::State() const
{
    if (!Player.IsValid() || !Chosen) return ETownClothResult::Missing;
    const auto* Shop=Player->GetWorld()->GetSubsystem<UTownBoutiqueSubsystem>();
    const auto Cloth=TownClothes::FromNumber(Chosen);
    return bSelling ? Shop->CheckSell(Player.Get(),Cloth) : Shop->CheckBuy(Player.Get(),Cloth);
}

bool UTownBoutiqueDesk::IsFace(int32 Tile) const { return TownClothes::IsHat(TownClothes::FromNumber(Tile)); }

FTownDress UTownBoutiqueDesk::DressFor(int32 Tile) const
{
    return TownStyles::Dress(TownClothes::PutOn(Wish,TownClothes::FromNumber(Tile)));
}

void UTownBoutiqueDesk::Refresh() { Show(TownStyles::Dress(Wish),Shown()); }

void UTownBoutiqueDesk::Say(FName Topic)
{
    if (const auto* Who=Keeper()) Speech=Who->Say(Player.Get(),Topic);
}

// A hat stays on while an outfit is tried, and the other way round.
void UTownBoutiqueDesk::Pick(int32 Tile)
{
    Chosen=Tile;
    Wish=TownClothes::PutOn(Wish,TownClothes::FromNumber(Tile));
    Refresh();
}

void UTownBoutiqueDesk::Flip(int32 Direction)
{
    if (Pages()<2) return;
    Sheet=(Page()+Pages()+Direction)%Pages();
    Refresh();
}

// The night may bring another display, and the host's answer may come, while the page is open.
void UTownBoutiqueDesk::Look()
{
    if (Asked && IsOwned(Asked))
    {
        Asked=0;
        Say(TownTopics::BoutiqueBought);
    }
    const auto Now=Tiles();
    if (Now==Rack) return;
    Rack=Now;
    if (!Now.Contains(Chosen))
    {
        // What is gone is taken off again.
        Chosen=0;
        Wish=UTownStyleSubsystem::Chosen(Player.Get());
    }
    Refresh();
}

void UTownBoutiqueDesk::Trade()
{
    const auto Cloth=TownClothes::FromNumber(Chosen);
    const auto* Who=Keeper();
    if (!Chosen || !Who) return;
    const int32 Number=Chosen;
    const auto Result=bSelling ? Who->SellCloth(Player.Get(),Cloth) : Who->BuyCloth(Player.Get(),Cloth);
    if (Result==ETownClothResult::Asked) Asked=Number;
    if (Result==ETownClothResult::Ok) Say(bSelling ? TownTopics::BoutiqueSold : TownTopics::BoutiqueBought);
    if (const FText Why=UTownBoutiqueSubsystem::Reason(Result); !Why.IsEmpty())
        Player->GetWorld()->GetSubsystem<UTownFeedback>()->Notify(Why,TEXT("Full"));
    Look();
}

void UTownBoutiqueDesk::Wear()
{
    if (bSelling || !IsOwned(Chosen) || IsWorn(Chosen)) return;
    const auto Dressed=TownClothes::PutOn(UTownStyleSubsystem::Chosen(Player.Get()),TownClothes::FromNumber(Chosen));
    if (Player->GetWorld()->GetSubsystem<UTownStyleSubsystem>()->Choose(*Player,Dressed))
        Player->GetWorld()->GetSubsystem<UTownFeedback>()->Notify(LOCTEXT("Changed","새 옷으로 갈아입었어요!"),TEXT("Catch"));
}

void UTownBoutiqueDesk::Click(FName Button)
{
    if (!Player.IsValid() || !Stage()) return;
    const int32 Index=Button.GetNumber()-1;
    const auto Is=[&](const TCHAR* Name){ return Button.GetComparisonIndex()==FName(Name).GetComparisonIndex(); };
    auto* Feedback=Player->GetWorld()->GetSubsystem<UTownFeedback>();
    if (Button==TEXT("TailorTrade")) Trade();
    else if (Button==TEXT("TailorWear")) Wear();
    else if (Button==TEXT("TailorBack")) Back();
    else if (Button==TEXT("TailorLeave")) Leave();
    else if (Button==TEXT("TailorPrev") || Button==TEXT("TailorNext")) { Flip(Button==TEXT("TailorNext") ? 1 : -1); Feedback->Play(TEXT("Sort")); }
    else if (Is(TEXT("TailorPick")) && Tiles().Contains(Index)) { Pick(Index); Feedback->Play(TEXT("Sort")); }
    else Super::Click(Button);
}
#undef LOCTEXT_NAMESPACE
