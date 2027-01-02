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

// All prices are provisional.
FTownStyleOption StyleCloth(EStyle Kind,const TCHAR* Id,const FText& Name,EFrom From,int32 Price,const TCHAR* Art,const TCHAR* Extra=TEXT(""))
{
    return {Kind,Id,Name,From,Art,Extra,FColor::White,Price};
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

}

// Add or remove one line at a time. Lines after the first of a kind may stand in any order, and that is the order on the screen.
TConstArrayView<FTownStyleOption> TownStyles::Options()
{
#if WITH_DEV_AUTOMATION_TESTS
    if (!TestOptions().IsEmpty()) return TestOptions();
#endif
    static const FTownStyleOption List[]={
        StylePart(EStyle::Face,TEXT("Face.Round"),LOCTEXT("FaceRound","둥근 얼굴"),EFrom::Start,TEXT("Faces/SM_Face_01")),
        StylePart(EStyle::Face,TEXT("Face.Chubby"),LOCTEXT("FaceChubby","통통한 볼"),EFrom::Start,TEXT("Faces/SM_Face_02")),
        StylePart(EStyle::Face,TEXT("Face.Oval"),LOCTEXT("FaceOval","갸름한 얼굴"),EFrom::Start,TEXT("Faces/SM_Face_03")),

        StylePart(EStyle::Hair,TEXT("Hair.Bob"),LOCTEXT("HairBob","몽글 단발"),EFrom::Start,TEXT("Hairs/SM_Hair_01"),TEXT("Hairs_Hat/SM_Hair_01_Hat")),
        StylePart(EStyle::Hair,TEXT("Hair.Short"),LOCTEXT("HairShort","짧은 숏컷"),EFrom::Start,TEXT("Hairs/SM_Hair_02"),TEXT("Hairs_Hat/SM_Hair_02_Hat")),
        StylePart(EStyle::Hair,TEXT("Hair.Straight"),LOCTEXT("HairStraight","일자 단발"),EFrom::Start,TEXT("Hairs/SM_Hair_03"),TEXT("Hairs_Hat/SM_Hair_03_Hat")),
        StylePart(EStyle::Hair,TEXT("Hair.Long"),LOCTEXT("HairLong","긴 생머리"),EFrom::Start,TEXT("Hairs/SM_Hair_04"),TEXT("Hairs_Hat/SM_Hair_04_Hat")),
        StylePart(EStyle::Hair,TEXT("Hair.Ponytail"),LOCTEXT("HairPonytail","높은 포니테일"),EFrom::Start,TEXT("Hairs/SM_Hair_05"),TEXT("Hairs_Hat/SM_Hair_05_Hat")),
        StylePart(EStyle::Hair,TEXT("Hair.Buns"),LOCTEXT("HairBuns","양갈래 만두"),EFrom::Start,TEXT("Hairs/SM_Hair_06"),TEXT("Hairs_Hat/SM_Hair_06_Hat")),
        StylePart(EStyle::Hair,TEXT("Hair.Braids"),LOCTEXT("HairBraids","땋은 양갈래"),EFrom::Start,TEXT("Hairs/SM_Hair_07"),TEXT("Hairs_Hat/SM_Hair_07_Hat")),
        StylePart(EStyle::Hair,TEXT("Hair.Curls"),LOCTEXT("HairCurls","폭신 곱슬"),EFrom::Start,TEXT("Hairs/SM_Hair_08"),TEXT("Hairs_Hat/SM_Hair_08_Hat")),
        StylePart(EStyle::Hair,TEXT("Hair.Waves"),LOCTEXT("HairWaves","가르마 웨이브"),EFrom::Start,TEXT("Hairs/SM_Hair_09"),TEXT("Hairs_Hat/SM_Hair_09_Hat")),
        StylePart(EStyle::Hair,TEXT("Hair.Spiky"),LOCTEXT("HairSpiky","삐죽 머리"),EFrom::Start,TEXT("Hairs/SM_Hair_10"),TEXT("Hairs_Hat/SM_Hair_10_Hat")),

        StylePart(EStyle::Eyes,TEXT("Eyes.Round"),LOCTEXT("EyesRound","동글 눈"),EFrom::Start,TEXT("Eyes/SM_Eyes_01")),
        StylePart(EStyle::Eyes,TEXT("Eyes.Lashes"),LOCTEXT("EyesLashes","긴 속눈썹"),EFrom::Start,TEXT("Eyes/SM_Eyes_02")),
        StylePart(EStyle::Eyes,TEXT("Eyes.Sleepy"),LOCTEXT("EyesSleepy","졸린 눈"),EFrom::Start,TEXT("Eyes/SM_Eyes_03")),
        StylePart(EStyle::Eyes,TEXT("Eyes.Cat"),LOCTEXT("EyesCat","고양이 눈"),EFrom::Start,TEXT("Eyes/SM_Eyes_04")),
        StylePart(EStyle::Eyes,TEXT("Eyes.Gentle"),LOCTEXT("EyesGentle","순한 처진 눈"),EFrom::Start,TEXT("Eyes/SM_Eyes_05")),
        StylePart(EStyle::Eyes,TEXT("Eyes.Bean"),LOCTEXT("EyesBean","단추 콩눈"),EFrom::Start,TEXT("Eyes/SM_Eyes_06")),
        StylePart(EStyle::Eyes,TEXT("Eyes.Star"),LOCTEXT("EyesStar","별빛 눈"),EFrom::Start,TEXT("Eyes/SM_Eyes_07")),
        StylePart(EStyle::Eyes,TEXT("Eyes.Crescent"),LOCTEXT("EyesCrescent","초승달 눈"),EFrom::Start,TEXT("Eyes/SM_Eyes_08")),

        StylePart(EStyle::Brows,TEXT("Brows.Arch"),LOCTEXT("BrowsArch","아치 눈썹"),EFrom::Start,TEXT("Brows/SM_Brows_01")),
        StylePart(EStyle::Brows,TEXT("Brows.Straight"),LOCTEXT("BrowsStraight","도톰 일자"),EFrom::Start,TEXT("Brows/SM_Brows_02")),
        StylePart(EStyle::Brows,TEXT("Brows.Gentle"),LOCTEXT("BrowsGentle","처진 눈썹"),EFrom::Start,TEXT("Brows/SM_Brows_03")),
        StylePart(EStyle::Brows,TEXT("Brows.Bold"),LOCTEXT("BrowsBold","당찬 눈썹"),EFrom::Start,TEXT("Brows/SM_Brows_04")),
        StylePart(EStyle::Brows,TEXT("Brows.Round"),LOCTEXT("BrowsRound","동글 눈썹"),EFrom::Start,TEXT("Brows/SM_Brows_05")),

        StylePart(EStyle::Nose,TEXT("Nose.Round"),LOCTEXT("NoseRound","동글 코"),EFrom::Start,TEXT("Noses/SM_Nose_01")),
        StylePart(EStyle::Nose,TEXT("Nose.Dot"),LOCTEXT("NoseDot","작은 점 코"),EFrom::Start,TEXT("Noses/SM_Nose_02")),
        StylePart(EStyle::Nose,TEXT("Nose.Triangle"),LOCTEXT("NoseTriangle","세모 코"),EFrom::Start,TEXT("Noses/SM_Nose_03")),
        StylePart(EStyle::Nose,TEXT("Nose.Flat"),LOCTEXT("NoseFlat","납작 코"),EFrom::Start,TEXT("Noses/SM_Nose_04")),
        StylePart(EStyle::Nose,TEXT("Nose.Faint"),LOCTEXT("NoseFaint","옅은 코"),EFrom::Start,TEXT("Noses/SM_Nose_05")),

        StylePart(EStyle::Mouth,TEXT("Mouth.Smile"),LOCTEXT("MouthSmile","미소"),EFrom::Start,TEXT("Mouths/SM_Mouth_01")),
        StylePart(EStyle::Mouth,TEXT("Mouth.Cat"),LOCTEXT("MouthCat","고양이 입"),EFrom::Start,TEXT("Mouths/SM_Mouth_02")),
        StylePart(EStyle::Mouth,TEXT("Mouth.Laugh"),LOCTEXT("MouthLaugh","활짝 웃음"),EFrom::Start,TEXT("Mouths/SM_Mouth_03")),
        StylePart(EStyle::Mouth,TEXT("Mouth.Still"),LOCTEXT("MouthStill","무표정"),EFrom::Start,TEXT("Mouths/SM_Mouth_04")),
        StylePart(EStyle::Mouth,TEXT("Mouth.Pout"),LOCTEXT("MouthPout","삐죽 입"),EFrom::Start,TEXT("Mouths/SM_Mouth_05")),
        StylePart(EStyle::Mouth,TEXT("Mouth.Surprise"),LOCTEXT("MouthSurprise","동글 놀람"),EFrom::Start,TEXT("Mouths/SM_Mouth_06")),
        StylePart(EStyle::Mouth,TEXT("Mouth.Grin"),LOCTEXT("MouthGrin","씩 웃기"),EFrom::Start,TEXT("Mouths/SM_Mouth_07")),
        StylePart(EStyle::Mouth,TEXT("Mouth.Teeth"),LOCTEXT("MouthTeeth","이를 보인 웃음"),EFrom::Start,TEXT("Mouths/SM_Mouth_08")),

        StylePart(EStyle::Blush,TEXT("Blush.Shine"),LOCTEXT("BlushShine","반짝 볼"),EFrom::Start,TEXT("Blushes/SM_Blush_02")),
        StylePart(EStyle::Blush,TEXT("Blush.None"),LOCTEXT("BlushNone","볼터치 없음"),EFrom::Start),
        StylePart(EStyle::Blush,TEXT("Blush.Round"),LOCTEXT("BlushRound","동글 볼"),EFrom::Start,TEXT("Blushes/SM_Blush_03")),
        StylePart(EStyle::Blush,TEXT("Blush.Stripes"),LOCTEXT("BlushStripes","빗금 볼"),EFrom::Start,TEXT("Blushes/SM_Blush_04")),
        StylePart(EStyle::Blush,TEXT("Blush.Heart"),LOCTEXT("BlushHeart","하트 볼"),EFrom::Start,TEXT("Blushes/SM_Blush_05")),
        StylePart(EStyle::Blush,TEXT("Blush.Freckles"),LOCTEXT("BlushFreckles","주근깨"),EFrom::Start,TEXT("Blushes/SM_Blush_06")),

        StyleCloth(EStyle::Hat,TEXT("Hat.AppleBeret"),LOCTEXT("HatAppleBeret","사과 베레모"),EFrom::Start,180,TEXT("Hats/SM_Hat_02")),
        StylePart(EStyle::Hat,TEXT("Hat.None"),LOCTEXT("HatNone","모자 없음"),EFrom::Start),
        StyleCloth(EStyle::Hat,TEXT("Hat.Ribbon"),LOCTEXT("HatRibbon","리본 챙모자"),EFrom::Shop,260,TEXT("Hats/SM_Hat_03")),
        StyleCloth(EStyle::Hat,TEXT("Hat.PomPom"),LOCTEXT("HatPomPom","폼폼 비니"),EFrom::Shop,220,TEXT("Hats/SM_Hat_04")),

        StyleCloth(EStyle::Outfit,TEXT("Outfit.Overalls"),LOCTEXT("OutfitOveralls","멜빵바지"),EFrom::Start,360,TEXT("Outfits/SM_Outfit_01"),TEXT("Limbs/SM_Player_Forearm")),
        StyleCloth(EStyle::Outfit,TEXT("Outfit.Hoodie"),LOCTEXT("OutfitHoodie","후드와 조거"),EFrom::Start,420,TEXT("Outfits/SM_Outfit_02"),TEXT("Limbs/SM_Player_Forearm")),
        StyleCloth(EStyle::Outfit,TEXT("Outfit.Sailor"),LOCTEXT("OutfitSailor","세일러 카디건"),EFrom::Shop,560,TEXT("Outfits/SM_Outfit_03"),TEXT("Limbs/SM_Player_Forearm")),

        StyleColor(EStyle::Skin,TEXT("Skin.Apricot"),LOCTEXT("SkinApricot","살구"),EFrom::Start,0xffc393),
        StyleColor(EStyle::Skin,TEXT("Skin.Ivory"),LOCTEXT("SkinIvory","뽀얀 아이보리"),EFrom::Start,0xffd8ae),
        StyleColor(EStyle::Skin,TEXT("Skin.Peach"),LOCTEXT("SkinPeach","밝은 복숭아"),EFrom::Start,0xffbfb2),
        StyleColor(EStyle::Skin,TEXT("Skin.Beige"),LOCTEXT("SkinBeige","따뜻한 베이지"),EFrom::Start,0xe3a272),
        StyleColor(EStyle::Skin,TEXT("Skin.Honey"),LOCTEXT("SkinHoney","꿀빛 태닝"),EFrom::Start,0xc97f4d),
        StyleColor(EStyle::Skin,TEXT("Skin.Caramel"),LOCTEXT("SkinCaramel","캐러멜"),EFrom::Start,0xae663c),
        StyleColor(EStyle::Skin,TEXT("Skin.Cocoa"),LOCTEXT("SkinCocoa","깊은 코코아"),EFrom::Start,0x925435),
        StyleColor(EStyle::Skin,TEXT("Skin.Espresso"),LOCTEXT("SkinEspresso","진한 에스프레소"),EFrom::Start,0x75432c),

        StyleColor(EStyle::HairColor,TEXT("HairColor.Chestnut"),LOCTEXT("HairChestnut","밤색"),EFrom::Start,0x693a35),
        StyleColor(EStyle::HairColor,TEXT("HairColor.Ink"),LOCTEXT("HairColorInk","먹색"),EFrom::Start,0x2c2633),
        StyleColor(EStyle::HairColor,TEXT("HairColor.Brown"),LOCTEXT("HairColorBrown","따뜻한 갈색"),EFrom::Start,0x9c5633),
        StyleColor(EStyle::HairColor,TEXT("HairColor.Honey"),LOCTEXT("HairColorHoney","꿀금발"),EFrom::Start,0xe5b254),
        StyleColor(EStyle::HairColor,TEXT("HairColor.Cream"),LOCTEXT("HairColorCream","크림 백발"),EFrom::Start,0xf2e4c9),
        StyleColor(EStyle::HairColor,TEXT("HairColor.Apple"),LOCTEXT("HairColorApple","사과 빨강"),EFrom::Start,0xc9463d),
        StyleColor(EStyle::HairColor,TEXT("HairColor.Carrot"),LOCTEXT("HairColorCarrot","당근 주황"),EFrom::Start,0xe67f3c),
        StyleColor(EStyle::HairColor,TEXT("HairColor.Peach"),LOCTEXT("HairColorPeach","복숭아 분홍"),EFrom::Start,0xea8ea2),
        StyleColor(EStyle::HairColor,TEXT("HairColor.Mint"),LOCTEXT("HairColorMint","민트 초록"),EFrom::Start,0x549e8a),
        StyleColor(EStyle::HairColor,TEXT("HairColor.Denim"),LOCTEXT("HairColorDenim","데님 파랑"),EFrom::Start,0x4a6fa8),

        StyleColor(EStyle::EyeColor,TEXT("EyeColor.Amber"),LOCTEXT("EyeAmber","호박"),EFrom::Start,0x824427),
        StyleColor(EStyle::EyeColor,TEXT("EyeColor.Midnight"),LOCTEXT("EyeColorMidnight","밤하늘 검정"),EFrom::Start,0x312736),
        StyleColor(EStyle::EyeColor,TEXT("EyeColor.Gold"),LOCTEXT("EyeColorGold","꿀빛 골드"),EFrom::Start,0xd98b2b),
        StyleColor(EStyle::EyeColor,TEXT("EyeColor.Forest"),LOCTEXT("EyeColorForest","숲 초록"),EFrom::Start,0x3b8a64),
        StyleColor(EStyle::EyeColor,TEXT("EyeColor.Sea"),LOCTEXT("EyeColorSea","바다 파랑"),EFrom::Start,0x3a7db8),
        StyleColor(EStyle::EyeColor,TEXT("EyeColor.Lavender"),LOCTEXT("EyeColorLavender","라벤더 보라"),EFrom::Start,0x7b5eb5),
        StyleColor(EStyle::EyeColor,TEXT("EyeColor.Berry"),LOCTEXT("EyeColorBerry","베리 분홍"),EFrom::Start,0xc94d66),
        StyleColor(EStyle::EyeColor,TEXT("EyeColor.Mint"),LOCTEXT("EyeColorMint","청록 민트"),EFrom::Start,0x52b5b0),

        StyleColor(EStyle::BlushColor,TEXT("BlushColor.Coral"),LOCTEXT("BlushCoral","코랄"),EFrom::Start,0xf37f72),
        StyleColor(EStyle::BlushColor,TEXT("BlushColor.Strawberry"),LOCTEXT("BlushColorStrawberry","딸기 핑크"),EFrom::Start,0xff8fa3),
        StyleColor(EStyle::BlushColor,TEXT("BlushColor.Apple"),LOCTEXT("BlushColorApple","사과 레드"),EFrom::Start,0xe35249),
        StyleColor(EStyle::BlushColor,TEXT("BlushColor.Apricot"),LOCTEXT("BlushColorApricot","살구 오렌지"),EFrom::Start,0xf29e4c),
        StyleColor(EStyle::BlushColor,TEXT("BlushColor.Plum"),LOCTEXT("BlushColorPlum","베리 플럼"),EFrom::Start,0xc75d88),

        StyleColor(EStyle::HatColor,TEXT("HatColor.Apple"),LOCTEXT("HatApple","사과"),EFrom::Start,0xe15442),
        StyleColor(EStyle::HatColor,TEXT("HatColor.Sunflower"),LOCTEXT("HatColorSunflower","해바라기"),EFrom::Start,0xf0c24b),
        StyleColor(EStyle::HatColor,TEXT("HatColor.Forest"),LOCTEXT("HatColorForest","숲 청록"),EFrom::Start,0x3f8f7b),
        StyleColor(EStyle::HatColor,TEXT("HatColor.Denim"),LOCTEXT("HatColorDenim","데님 남색"),EFrom::Start,0x486b99),
        StyleColor(EStyle::HatColor,TEXT("HatColor.Cream"),LOCTEXT("HatColorCream","따뜻한 크림"),EFrom::Start,0xf2e3c2),
        StyleColor(EStyle::HatColor,TEXT("HatColor.Plum"),LOCTEXT("HatColorPlum","자두 보라"),EFrom::Start,0x8f6499),

        StyleColor(EStyle::TopColor,TEXT("TopColor.Teal"),LOCTEXT("TopTeal","청록"),EFrom::Start,0x257e87),
        StyleColor(EStyle::TopColor,TEXT("TopColor.Denim"),LOCTEXT("TopColorDenim","데님"),EFrom::Start,0x2c5c78),
        StyleColor(EStyle::TopColor,TEXT("TopColor.Coral"),LOCTEXT("TopColorCoral","사과 코랄"),EFrom::Start,0xd9584a),
        StyleColor(EStyle::TopColor,TEXT("TopColor.Mustard"),LOCTEXT("TopColorMustard","꿀 머스타드"),EFrom::Start,0xe8b143),
        StyleColor(EStyle::TopColor,TEXT("TopColor.Grass"),LOCTEXT("TopColorGrass","풀잎 초록"),EFrom::Start,0x5f965c),
        StyleColor(EStyle::TopColor,TEXT("TopColor.Oat"),LOCTEXT("TopColorOat","오트밀 크림"),EFrom::Start,0xf0e1c4),

        StyleColor(EStyle::BottomColor,TEXT("BottomColor.Denim"),LOCTEXT("BottomDenim","데님"),EFrom::Start,0x2c5c78),
        StyleColor(EStyle::BottomColor,TEXT("BottomColor.Teal"),LOCTEXT("BottomColorTeal","청록"),EFrom::Start,0x257e87),
        StyleColor(EStyle::BottomColor,TEXT("BottomColor.Coral"),LOCTEXT("BottomColorCoral","사과 코랄"),EFrom::Start,0xd9584a),
        StyleColor(EStyle::BottomColor,TEXT("BottomColor.Mustard"),LOCTEXT("BottomColorMustard","꿀 머스타드"),EFrom::Start,0xe8b143),
        StyleColor(EStyle::BottomColor,TEXT("BottomColor.Grass"),LOCTEXT("BottomColorGrass","풀잎 초록"),EFrom::Start,0x5f965c),
        StyleColor(EStyle::BottomColor,TEXT("BottomColor.Oat"),LOCTEXT("BottomColorOat","오트밀 크림"),EFrom::Start,0xf0e1c4),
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

// The teal and denim everybody knows are 38 apart.
bool TownStyles::IsSameCloth(const FColor& A,const FColor& B)
{
    return FVector::Dist(FVector(A.R,A.G,A.B),FVector(B.R,B.G,B.B))<30.;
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
    return FLinearColor(Light>=.065f ? FColor(0x1a,0x0e,0x16) : FColor(0x6e,0x49,0x38));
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
        // The hand, and for long sleeves the cloth around it. The bare forearm has only the first.
        Put(*(FString(TEXT("Forearm"))+Side),Outfit.Extra+Side,{Skin,Top});
        Limb(TEXT("Leg"),{Bottom});
        Limb(TEXT("Shin"),{Bottom});
        Limb(TEXT("Foot"),{});
    }
    return bComplete ? Dress : FTownDress();
}
#undef LOCTEXT_NAMESPACE
