#include "Player/Customization/TownStyleCatalog.h"
#include "Engine/StaticMesh.h"

#define LOCTEXT_NAMESPACE "TownStyles"

namespace
{
using EStyle=ETownStyleKind;
using EFrom=ETownStyleFrom;

FTownStyleOption StylePart(EStyle Kind,const TCHAR* Id,const FText& Name,EFrom From,const TCHAR* Art=TEXT(""),const TCHAR* Extra=TEXT(""))
{
    return {Kind,Id,Name,From,Art,Extra};
}

FTownStyleOption StyleColor(EStyle Kind,const TCHAR* Id,const FText& Name,EFrom From,uint32 Rgb)
{
    return {Kind,Id,Name,From,{},{},FColor(uint8(Rgb>>16),uint8(Rgb>>8),uint8(Rgb))};
}

UStaticMesh* StyleMesh(const FString& Art)
{
    const FString Path=Art.StartsWith(TEXT("/")) ? Art : TEXT("/Game/SubProject/Player/Customization/")+Art;
    return LoadObject<UStaticMesh>(nullptr,*(Path+TEXT(".")+FPaths::GetBaseFilename(Path)),nullptr,LOAD_NoWarn | LOAD_Quiet);
}

// Close enough to look like one piece of cloth. The teal and denim everybody knows are 38 apart.
bool IsSameCloth(const FColor& A,const FColor& B)
{
    return FVector::Dist(FVector(A.R,A.G,A.B),FVector(B.R,B.G,B.B))<30.;
}
}

// Add or remove one line at a time. Lines after the first of a kind may stand in any order, and that is the order on the screen.
TConstArrayView<FTownStyleOption> TownStyles::Options()
{
#if WITH_DEV_AUTOMATION_TESTS
    if (!TestOptions().IsEmpty()) return TestOptions();
#endif
    static const FTownStyleOption List[]={
        StylePart(EStyle::Face,TEXT("Face.Round"),LOCTEXT("FaceRound","둥근 얼굴"),EFrom::Start,TEXT("Faces/SM_Face_01")),
        StylePart(EStyle::Hair,TEXT("Hair.Bob"),LOCTEXT("HairBob","몽글 단발"),EFrom::Start,TEXT("Hairs/SM_Hair_01"),TEXT("Hairs_Hat/SM_Hair_01_Hat")),
        StylePart(EStyle::Eyes,TEXT("Eyes.Round"),LOCTEXT("EyesRound","동글 눈"),EFrom::Start,TEXT("Eyes/SM_Eyes_01")),
        StylePart(EStyle::Brows,TEXT("Brows.Arch"),LOCTEXT("BrowsArch","아치 눈썹"),EFrom::Start,TEXT("Brows/SM_Brows_01")),
        StylePart(EStyle::Nose,TEXT("Nose.Round"),LOCTEXT("NoseRound","동글 코"),EFrom::Start,TEXT("Noses/SM_Nose_01")),
        StylePart(EStyle::Mouth,TEXT("Mouth.Smile"),LOCTEXT("MouthSmile","미소"),EFrom::Start,TEXT("Mouths/SM_Mouth_01")),
        StylePart(EStyle::Blush,TEXT("Blush.Shine"),LOCTEXT("BlushShine","반짝 볼"),EFrom::Start,TEXT("Blushes/SM_Blush_02")),
        StylePart(EStyle::Hat,TEXT("Hat.AppleBeret"),LOCTEXT("HatAppleBeret","사과 베레모"),EFrom::Start,TEXT("Hats/SM_Hat_02")),
        StylePart(EStyle::Outfit,TEXT("Outfit.Overalls"),LOCTEXT("OutfitOveralls","멜빵바지"),EFrom::Start,TEXT("Outfits/SM_Outfit_01"),TEXT("Limbs/SM_Player_Forearm")),

        StyleColor(EStyle::Skin,TEXT("Skin.Apricot"),LOCTEXT("SkinApricot","살구"),EFrom::Start,0xffc393),
        StyleColor(EStyle::HairColor,TEXT("HairColor.Chestnut"),LOCTEXT("HairChestnut","밤색"),EFrom::Start,0x693a35),
        StyleColor(EStyle::EyeColor,TEXT("EyeColor.Amber"),LOCTEXT("EyeAmber","호박"),EFrom::Start,0x824427),
        StyleColor(EStyle::BlushColor,TEXT("BlushColor.Coral"),LOCTEXT("BlushCoral","코랄"),EFrom::Start,0xf37f72),
        StyleColor(EStyle::HatColor,TEXT("HatColor.Apple"),LOCTEXT("HatApple","사과"),EFrom::Start,0xe15442),
        StyleColor(EStyle::TopColor,TEXT("TopColor.Teal"),LOCTEXT("TopTeal","청록"),EFrom::Start,0x257e87),
        StyleColor(EStyle::BottomColor,TEXT("BottomColor.Denim"),LOCTEXT("BottomDenim","데님"),EFrom::Start,0x2c5c78),
    };
    return List;
}

#if WITH_DEV_AUTOMATION_TESTS
TArray<FTownStyleOption>& TownStyles::TestOptions()
{
    static TArray<FTownStyleOption> List;
    return List;
}
#endif

const FTownStyleOption* TownStyles::Find(EStyle Kind,FName Id)
{
    for (const auto& Option : Options()) if (Option.Kind==Kind && Option.Id==Id) return &Option;
    return nullptr;
}

const FTownStyleOption& TownStyles::Default(EStyle Kind)
{
    for (const auto& Option : Options()) if (Option.Kind==Kind) return Option;
    checkf(false,TEXT("Nothing to wear for kind %d"),int32(Kind));
    return Options()[0];
}

const FTownStyleOption& TownStyles::Worn(const FTownStyle& Style,EStyle Kind)
{
    const auto* Option=Find(Kind,Style.At(Kind));
    return Option ? *Option : Default(Kind);
}

FTownStyle TownStyles::Clean(const FTownStyle& Style)
{
    FTownStyle Result;
    for (int32 I=0;I<int32(EStyle::Count);++I)
    {
        const auto Kind=EStyle(I);
        const auto* Option=Find(Kind,Style.At(Kind));
        if (Option && Option!=&Default(Kind)) Result.At(Kind)=Option->Id;
    }
    return Result;
}

bool TownStyles::IsClothes(EStyle Kind)
{
    return Kind==EStyle::Hat || Kind==EStyle::Outfit || Kind==EStyle::HatColor || Kind==EStyle::TopColor || Kind==EStyle::BottomColor;
}

FTownStyle TownStyles::FirstClothes(FTownStyle Style,FRandomStream& Chance)
{
    const FTownStyleOption* Top=nullptr;
    // The top comes before the bottom in this order.
    for (int32 I=0;I<int32(EStyle::Count);++I)
    {
        const auto Kind=EStyle(I);
        if (!IsClothes(Kind)) continue;
        TArray<const FTownStyleOption*> Free;
        for (const auto& Option : Options())
            if (Option.Kind==Kind && Option.From==EFrom::Start && !(Kind==EStyle::BottomColor && Top && IsSameCloth(Option.Color,Top->Color))) Free.Add(&Option);
        if (Free.IsEmpty()) continue;
        const auto* Drawn=Free[Chance.RandHelper(Free.Num())];
        if (Kind==EStyle::TopColor) Top=Drawn;
        Style.At(Kind)=Drawn->Id;
    }
    return Clean(Style);
}

FLinearColor TownStyles::MouthColor(const FLinearColor& Skin)
{
    const float Light=Skin.GetLuminance();
    return FLinearColor(Light>=.14f ? FColor(0x42,0x25,0x37) : Light>=.075f ? FColor(0xd4,0x8f,0x7b) : FColor(0xe0,0xa0,0x8b));
}

FLinearColor TownStyles::BrowColor(const FLinearColor& Hair,const FLinearColor& Skin)
{
    // Brows have the color of the hair unless they would vanish on this skin.
    if (FVector::Dist(FVector(Hair),FVector(Skin))>=.13) return Hair;
    const float Light=Skin.GetLuminance();
    if (Light>=.14f) return FLinearColor(Hair.R*.58f,Hair.G*.58f,Hair.B*.58f);
    return FLinearColor(Light>=.075f ? FColor(0x1a,0x0e,0x16) : FColor(0xb0,0x7d,0x65));
}

FTownDress TownStyles::Dress(const FTownStyle& Chosen,bool bBareheaded)
{
    FTownDress Dress;
    const FTownStyle Style=Clean(Chosen);
    const auto Color=[&Style](EStyle Kind){ return FLinearColor(Worn(Style,Kind).Color); };
    const FLinearColor Skin=Color(EStyle::Skin),Hair=Color(EStyle::HairColor),Top=Color(EStyle::TopColor),Bottom=Color(EStyle::BottomColor);

    bool bComplete=true;
    const auto Put=[&Dress,&bComplete,&Style](FName Joint,const FString& Art,TArray<FLinearColor> Tints)
    {
        if (!bComplete) return;
        auto* Mesh=Art.IsEmpty() ? nullptr : StyleMesh(Art);
        if (!Mesh && !Art.IsEmpty())
        {
            bComplete=false;
            // Not worth a word for somebody who has chosen nothing while the game has no parts at all.
            if (!Style.IsPlain() || !Dress.Pieces.IsEmpty()) UE_LOG(LogTemp,Warning,TEXT("No mesh %s. The original model is shown."),*Art);
            return;
        }
        Dress.Pieces.Add({Joint,Mesh,MoveTemp(Tints)});
    };
    const FString Hat=bBareheaded ? FString() : Worn(Style,EStyle::Hat).Art;
    const auto& Hairdo=Worn(Style,EStyle::Hair);
    Put(TEXT("Head"),Worn(Style,EStyle::Face).Art,{Skin});
    Put(TEXT("Hair"),Hat.IsEmpty() || Hairdo.Extra.IsEmpty() ? Hairdo.Art : Hairdo.Extra,{Hair});
    Put(TEXT("Eyes"),Worn(Style,EStyle::Eyes).Art,{Color(EStyle::EyeColor)});
    // Painted on the face, so they are replaced instead of pressed together. Without this mesh they are pressed.
    const FString& Shut=Worn(Style,EStyle::Eyes).Extra;
    if (auto* Lids=StyleMesh(Shut.IsEmpty() ? TEXT("Eyes/SM_Eyes_Closed") : Shut)) Dress.Pieces.Add({TEXT("Lids"),Lids,{MouthColor(Skin)}});
    Put(TEXT("Brows"),Worn(Style,EStyle::Brows).Art,{BrowColor(Hair,Skin)});
    Put(TEXT("Nose"),Worn(Style,EStyle::Nose).Art,{Skin});
    Put(TEXT("Mouth"),Worn(Style,EStyle::Mouth).Art,{MouthColor(Skin)});
    Put(TEXT("Blush"),Worn(Style,EStyle::Blush).Art,{Color(EStyle::BlushColor)});
    Put(TEXT("Hat"),Hat,{Color(EStyle::HatColor)});

    const auto& Outfit=Worn(Style,EStyle::Outfit);
    Put(TEXT("Body"),Outfit.Art+TEXT("_Body"),{Top,Bottom});
    for (const TCHAR* Side : {TEXT("L"),TEXT("R")})
    {
        const auto Limb=[&](const TCHAR* Name,TArray<FLinearColor> Tints)
        {
            const FString Joint=FString(Name)+Side;
            Put(*Joint,Outfit.Art+TEXT("_")+Joint,MoveTemp(Tints));
        };
        Limb(TEXT("Arm"),{Top});
        Put(*(FString(TEXT("Forearm"))+Side),Outfit.Extra+Side,{Skin});
        Limb(TEXT("Leg"),{Bottom});
        Limb(TEXT("Shin"),{Bottom});
        Limb(TEXT("Foot"),{});
    }
    return bComplete ? Dress : FTownDress();
}
#undef LOCTEXT_NAMESPACE
