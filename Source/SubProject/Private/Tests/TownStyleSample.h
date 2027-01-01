#pragma once

#include "Player/Customization/TownStyleCatalog.h"

#if WITH_DEV_AUTOMATION_TESTS
namespace TownStyleTest
{
using EKind=ETownStyleKind;
const TCHAR* const Pip=TEXT("/Game/SubProject/Player/Character/Pip/SM_Pip");

// A list as it may be one day, out of other things.
inline TArray<FTownStyleOption> Sample()
{
    const auto Mesh=[](const TCHAR* Name){ return FString(TEXT("/Game/SubProject/Object/Collectible/SM_"))+Name; };
    const FText Name=INVTEXT("Test");
    constexpr auto Start=ETownStyleFrom::Start,Shop=ETownStyleFrom::Shop;
    return {
        {EKind::Face,TEXT("Face.A"),Name,Start,FString(Pip)+TEXT("_Head")},
        {EKind::Face,TEXT("Face.B"),Name,Start,TEXT("/Game/SubProject/NPC/Character/Miso/SM_Miso_Head")},
        {EKind::Hair,TEXT("Hair.A"),Name,Start,Mesh(TEXT("Apple")),Mesh(TEXT("Carp"))},
        {EKind::Hair,TEXT("Hair.B"),Name,Start,Mesh(TEXT("Cherry")),Mesh(TEXT("Bass"))},
        {EKind::Hair,TEXT("Hair.Lost"),Name,Start,Mesh(TEXT("NotThere"))},
        {EKind::Eyes,TEXT("Eyes.A"),Name,Start,FString(Pip)+TEXT("_Eyes")},
        {EKind::Brows,TEXT("Brows.A"),Name,Start,Mesh(TEXT("Branch"))},
        {EKind::Nose,TEXT("Nose.A"),Name,Start,Mesh(TEXT("Bobber"))},
        {EKind::Mouth,TEXT("Mouth.A"),Name,Start,Mesh(TEXT("Ember"))},
        {EKind::Blush,TEXT("Blush.A"),Name,Start,Mesh(TEXT("Flower"))},
        {EKind::Blush,TEXT("Blush.None"),Name,Start},
        {EKind::Hat,TEXT("Hat.A"),Name,Start,Mesh(TEXT("Bream"))},
        {EKind::Hat,TEXT("Hat.None"),Name,Start},
        {EKind::Hat,TEXT("Hat.Sold"),Name,Shop,Mesh(TEXT("CherryTree"))},
        {EKind::Outfit,TEXT("Outfit.A"),Name,Start,Pip,FString(Pip)+TEXT("_Forearm")},
        {EKind::Skin,TEXT("Skin.A"),Name,Start,{},{},FColor(255,195,147)},
        {EKind::Skin,TEXT("Skin.B"),Name,Start,{},{},FColor(94,51,32)},
        {EKind::HairColor,TEXT("HairColor.A"),Name,Start,{},{},FColor(105,58,53)},
        {EKind::HairColor,TEXT("HairColor.B"),Name,Start,{},{},FColor(74,111,168)},
        {EKind::EyeColor,TEXT("EyeColor.A"),Name,Start},
        {EKind::BlushColor,TEXT("BlushColor.A"),Name,Start},
        {EKind::HatColor,TEXT("HatColor.A"),Name,Start},
        {EKind::TopColor,TEXT("TopColor.A"),Name,Start,{},{},FColor(37,126,135)},
        {EKind::TopColor,TEXT("TopColor.B"),Name,Start,{},{},FColor(217,88,74)},
        {EKind::BottomColor,TEXT("BottomColor.A"),Name,Start,{},{},FColor(44,92,120)}};
}

inline FTownStyle Style(std::initializer_list<TPair<EKind,const TCHAR*>> Picks)
{
    FTownStyle Result;
    for (const auto& Pick : Picks) Result.At(Pick.Key)=Pick.Value;
    return Result;
}
}
#endif
