#include "Player/Customization/TownWardrobeDesk.h"
#include "Core/Audio/TownFeedback.h"
#include "Core/Character/TownCharacterBase.h"
#include "Engine/World.h"
#include "Player/Customization/TownStyleCatalog.h"
#include "Player/Customization/TownStyleSubsystem.h"
#include "Player/Customization/TownWardrobeSubsystem.h"

#define LOCTEXT_NAMESPACE "TownWardrobe"

bool UTownWardrobeDesk::Open(ATownController* PC)
{
    if (IsOpen() || !IsFree(PC) || !Enter(PC)) return false;
    Wish=UTownStyleSubsystem::Chosen(Player.Get());
    OpenTab(false);
    Update(0);
    return true;
}

void UTownWardrobeDesk::Close()
{
    Super::Close();
    Wish={};
}

bool UTownWardrobeDesk::IsChanged() const
{
    return Player.IsValid() && !(TownStyles::Clean(Wish)==TownStyles::Clean(UTownStyleSubsystem::Chosen(Player.Get())));
}

TArray<int32> UTownWardrobeDesk::Tiles(bool bOfHats) const
{
    TArray<int32> Result;
    if (!Player.IsValid()) return Result;
    if (bOfHats) Result.Add(Bare);
    for (const auto& Own : Player->GetWorld()->GetSubsystem<UTownWardrobeSubsystem>()->Owned(*Player))
        if (const int32 Number=TownClothes::Number(Own.Cloth); Number && TownClothes::IsHat(Own.Cloth)==bOfHats) Result.Add(Number);
    return Result;
}

int32 UTownWardrobeDesk::Pages() const { return FMath::Max(1,FMath::DivideAndRoundUp(Tiles(bHats).Num(),PerPage)); }

TArray<int32> UTownWardrobeDesk::Shown() const
{
    const auto All=Tiles(bHats);
    const int32 First=Page()*PerPage;
    return TArray<int32>(All.GetData()+First,FMath::Min(PerPage,All.Num()-First));
}

bool UTownWardrobeDesk::IsOn(int32 Tile) const
{
    return Tile==Bare ? TownClothes::Hat(Wish).IsNone() : TownClothes::IsWorn(Wish,TownClothes::FromNumber(Tile));
}

FTownStyle UTownWardrobeDesk::With(int32 Tile) const
{
    return Tile==Bare ? TownClothes::WithoutHat(Wish) : TownClothes::PutOn(Wish,TownClothes::FromNumber(Tile));
}

FTownDress UTownWardrobeDesk::DressFor(int32 Tile) const { return TownStyles::Dress(With(Tile)); }

void UTownWardrobeDesk::Refresh() { Show(TownStyles::Dress(Wish),Shown()); }

void UTownWardrobeDesk::OpenTab(bool bToHats)
{
    bHats=bToHats;
    Turn=0;
    const auto All=Tiles(bHats);
    Sheet=FMath::Max(0,All.IndexOfByPredicate([&](int32 Tile){ return IsOn(Tile); }))/PerPage;
    Refresh();
}

void UTownWardrobeDesk::Flip(int32 Direction)
{
    Sheet=(Page()+Pages()+Direction)%Pages();
    Refresh();
}

void UTownWardrobeDesk::Save()
{
    auto* World=Player->GetWorld();
    auto* Feedback=World->GetSubsystem<UTownFeedback>();
    if (!IsChanged()) { Close(); return; }
    if (!World->GetSubsystem<UTownStyleSubsystem>()->Choose(*Player,TownStyles::Clean(Wish)))
    {
        Feedback->Notify(LOCTEXT("NotYours","옷장에 없는 옷이에요."),TEXT("Full"));
        return;
    }
    Close();
    Feedback->Notify(LOCTEXT("Saved","새 옷으로 갈아입었어요!"),TEXT("Catch"));
}

void UTownWardrobeDesk::Click(FName Button)
{
    if (!Player.IsValid() || !Stage()) return;
    const int32 Index=Button.GetNumber()-1;
    const auto Is=[&](const TCHAR* Name){ return Button.GetComparisonIndex()==FName(Name).GetComparisonIndex(); };
    auto* Feedback=Player->GetWorld()->GetSubsystem<UTownFeedback>();
    if (Button==TEXT("WearSave")) Save();
    else if (Button==TEXT("WearCancel")) Close();
    else if (Button==TEXT("WearPrev") || Button==TEXT("WearNext")) { Flip(Button==TEXT("WearNext") ? 1 : -1); Feedback->Play(TEXT("Sort")); }
    else if (Is(TEXT("WearTab")) && (Index==0 || Index==1)) { OpenTab(Index==1); Feedback->Play(TEXT("Bag")); }
    else if (Is(TEXT("WearPick")) && Tiles(bHats).Contains(Index))
    {
        Wish=With(Index);
        Refresh();
        Feedback->Play(TEXT("Sort"));
    }
    else Super::Click(Button);
}
#undef LOCTEXT_NAMESPACE
