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
        {EKind::Eyes,TEXT("Eyes.A"),Name,Start,FString(Pip)+TEXT("_Eyes"),Mesh(TEXT("Shell"))},
        {EKind::Eyes,TEXT("Eyes.Open"),Name,Start,FString(Pip)+TEXT("_Eyes"),Mesh(TEXT("NoLids"))},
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

// A long one: more than a page of hair, hats and colors, and two things to be bought.
inline TArray<FTownStyleOption> Crowd()
{
    TArray<FTownStyleOption> List;
    const auto Item=[](const TCHAR* Name){ return FString(TEXT("/Game/SubProject/Object/Collectible/SM_"))+Name; };
    const auto Part=[&List](EKind Kind,const TCHAR* Id,const TCHAR* Name,const FString& Art,const FString& Extra=FString(),bool bShop=false)
    {
        List.Add({Kind,Id,FText::FromString(Name),bShop ? ETownStyleFrom::Shop : ETownStyleFrom::Start,Art,Extra});
    };
    const auto Many=[&](EKind Kind,const TCHAR* Word,const TCHAR* Name,std::initializer_list<const TCHAR*> Arts,int32 Sold=INDEX_NONE)
    {
        int32 I=0;
        for (const TCHAR* Art : Arts)
        {
            const FString Mesh=FString(Art).StartsWith(TEXT("/")) ? FString(Art) : Item(Art);
            Part(Kind,*FString::Printf(TEXT("%s.%d"),Word,I+1),*FString::Printf(TEXT("%s %d"),Name,I+1),Mesh,Kind==EKind::Hair ? Item(TEXT("Petal")) : FString(),I==Sold);
            ++I;
        }
    };
    const FString Eyes=FString(Pip)+TEXT("_Eyes"),Head=FString(Pip)+TEXT("_Head");
    Many(EKind::Face,TEXT("Face"),TEXT("얼굴"),{*Head,TEXT("/Game/SubProject/NPC/Character/Miso/SM_Miso_Head"),TEXT("/Game/SubProject/NPC/Character/Toto/SM_Toto_Head")});
    Many(EKind::Hair,TEXT("Hair"),TEXT("머리 모양"),{*Eyes,
        TEXT("/Game/SubProject/NPC/Character/Miso/SM_Miso_Head"),TEXT("/Game/SubProject/NPC/Character/Toto/SM_Toto_Head"),
        TEXT("/Game/SubProject/NPC/Character/Bomi/SM_Bomi_Head"),TEXT("/Game/SubProject/NPC/Character/Nari/SM_Nari_Head"),TEXT("/Game/SubProject/NPC/Character/Lumi/SM_Lumi_Head"),
        TEXT("/Game/SubProject/NPC/Character/Syami/SM_Syami_Head"),TEXT("/Game/SubProject/NPC/Character/Bogeul/SM_Bogeul_Head"),TEXT("/Game/SubProject/NPC/Character/Beodeul/SM_Beodeul_Head"),TEXT("/Game/SubProject/NPC/Character/Duri/SM_Duri_Head")},3);
    Many(EKind::Eyes,TEXT("Eyes"),TEXT("눈"),{*Eyes,*Eyes,*Eyes,*Eyes,*Eyes,*Eyes,*Eyes,*Eyes});
    Many(EKind::Brows,TEXT("Brows"),TEXT("눈썹"),{TEXT("Petal"),TEXT("Ember"),TEXT("Petal")});
    Many(EKind::Nose,TEXT("Nose"),TEXT("코"),{TEXT("Petal")});
    Many(EKind::Mouth,TEXT("Mouth"),TEXT("입"),{TEXT("Petal"),TEXT("Ember")});
    Many(EKind::Blush,TEXT("Blush"),TEXT("볼"),{TEXT("Petal"),TEXT("Ember")});
    Many(EKind::Hat,TEXT("Hat"),TEXT("모자"),{TEXT("PearTree"),TEXT("CherryTree"),TEXT("PeachTree"),TEXT("OrangeTree"),TEXT("PersimmonTree"),TEXT("Linden2"),TEXT("Koi"),TEXT("Carp"),TEXT("Puffer"),
        TEXT("Clown"),TEXT("Shell"),TEXT("Stone"),TEXT("Goldfish"),TEXT("Guppy"),TEXT("FossilAmmonite")},5);
    Part(EKind::Hat,TEXT("Hat.None"),TEXT("모자 없이"),FString());
    Part(EKind::Outfit,TEXT("Outfit.1"),TEXT("멜빵바지"),Pip,FString(Pip)+TEXT("_Forearm"));
    Part(EKind::Outfit,TEXT("Outfit.2"),TEXT("이름이 아주아주 긴 겨울 나들이옷 한 벌"),Pip,FString(Pip)+TEXT("_Forearm"));
    const auto Paint=[&List](EKind Kind,const TCHAR* Word,int32 Count,int32 Sold=INDEX_NONE)
    {
        for (int32 I=0;I<Count;++I)
            List.Add({Kind,*FString::Printf(TEXT("%s.%d"),Word,I+1),FText::FromString(FString::Printf(TEXT("색 %d"),I+1)),I==Sold ? ETownStyleFrom::Shop : ETownStyleFrom::Start,{},{},
                FLinearColor::MakeFromHSV8(uint8(I*23),uint8(150-I*3),uint8(90+I*12)).ToFColor(true)});
    };
    Paint(EKind::Skin,TEXT("Skin"),6);
    Paint(EKind::HairColor,TEXT("HairColor"),12,7);
    Paint(EKind::EyeColor,TEXT("EyeColor"),6);
    Paint(EKind::BlushColor,TEXT("BlushColor"),4);
    Paint(EKind::HatColor,TEXT("HatColor"),10);
    Paint(EKind::TopColor,TEXT("TopColor"),10);
    Paint(EKind::BottomColor,TEXT("BottomColor"),10);
    return List;
}

inline FTownStyle Style(std::initializer_list<TPair<EKind,const TCHAR*>> Picks)
{
    FTownStyle Result;
    for (const auto& Pick : Picks) Result.At(Pick.Key)=Pick.Value;
    return Result;
}
}
#endif
