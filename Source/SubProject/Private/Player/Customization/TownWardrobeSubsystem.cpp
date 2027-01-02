#include "Player/Customization/TownWardrobeSubsystem.h"
#include "Core/Character/TownCharacterBase.h"
#include "Player/Customization/TownStyle.h"
#include "Player/Customization/TownStyleSubsystem.h"
#include "Player/Customization/TownWardrobeComponent.h"

TArray<FTownOwnedCloth> UTownWardrobeSubsystem::Owned(const ATownCharacterBase& Player) const
{
    const auto* Closet=Player.FindComponentByClass<UTownWardrobeComponent>();
    if (!Closet) return {};
    auto List=Closet->Get();
    const auto Look=UTownStyleSubsystem::Chosen(&Player);
    for (const auto& Worn : {TownClothes::Outfit(Look),TownClothes::Hat(Look)})
        if (!Worn.IsNone() && !Closet->Find(Worn)) List.Add({Worn});
    return List;
}

bool UTownWardrobeSubsystem::IsWorn(const ATownCharacterBase& Player,const FTownCloth& Cloth) const
{
    return TownClothes::IsWorn(UTownStyleSubsystem::Chosen(&Player),Cloth);
}

bool UTownWardrobeSubsystem::Owns(const ATownCharacterBase& Player,const FTownCloth& Cloth) const
{
    const auto* Closet=Player.FindComponentByClass<UTownWardrobeComponent>();
    return Closet && (Closet->Find(Cloth) || IsWorn(Player,Cloth));
}

void UTownWardrobeSubsystem::Restore(ATownCharacterBase& Player,const TArray<FTownOwnedCloth>& Saved) const
{
    if (auto* Closet=Player.FindComponentByClass<UTownWardrobeComponent>()) Closet->Restore(Saved);
}

void UTownWardrobeSubsystem::Keep(ATownCharacterBase& Player) const
{
    auto* Closet=Player.FindComponentByClass<UTownWardrobeComponent>();
    if (!Closet) return;
    const auto Look=UTownStyleSubsystem::Chosen(&Player);
    Closet->Add(TownClothes::Outfit(Look),0);
    Closet->Add(TownClothes::Hat(Look),0);
}

bool UTownWardrobeSubsystem::Receive(ATownCharacterBase& Player,const FTownCloth& Cloth,int32 Paid) const
{
    auto* Closet=Player.FindComponentByClass<UTownWardrobeComponent>();
    return Closet && TownClothes::IsKnown(Cloth) && !Owns(Player,Cloth) && Closet->Add(Cloth,Paid);
}

const FTownOwnedCloth* UTownWardrobeSubsystem::Spare(const ATownCharacterBase& Player,const FTownCloth& Cloth) const
{
    const auto* Closet=Player.FindComponentByClass<UTownWardrobeComponent>();
    return Closet && TownClothes::IsKnown(Cloth) && !IsWorn(Player,Cloth) ? Closet->Find(Cloth) : nullptr;
}

bool UTownWardrobeSubsystem::GiveAway(ATownCharacterBase& Player,const FTownCloth& Cloth) const
{
    return Spare(Player,Cloth) && Player.FindComponentByClass<UTownWardrobeComponent>()->Remove(Cloth);
}
