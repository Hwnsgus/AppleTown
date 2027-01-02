#include "Player/Customization/TownClothes.h"
#include "Player/Customization/TownStyleCatalog.h"

namespace
{
using EPart=ETownStyleKind;
// For a line without a price of its own. Provisional, like all prices.
constexpr int32 HatPrice=200,OutfitPrice=400;
constexpr int32 LineBits=10,LineMask=(1<<LineBits)-1;

const FTownStyleOption* ClothColor(const FTownCloth& Cloth,bool bSecond)
{
    if (bSecond) return TownStyles::Find(EPart::BottomColor,Cloth.Second);
    return TownStyles::Find(TownClothes::IsHat(Cloth) ? EPart::HatColor : EPart::TopColor,Cloth.Color);
}

int32 LineOf(const FTownStyleOption* Option)
{
    return Option ? int32(Option-TownStyles::Options().GetData()) : INDEX_NONE;
}
}

const FTownStyleOption* TownClothes::Shape(const FTownCloth& Cloth)
{
    if (const auto* Outfit=TownStyles::Find(EPart::Outfit,Cloth.Shape)) return Outfit;
    const auto* Hat=TownStyles::Find(EPart::Hat,Cloth.Shape);
    // No hat is nothing that could be sold.
    return Hat && !Hat->Art.IsEmpty() ? Hat : nullptr;
}

bool TownClothes::IsHat(const FTownCloth& Cloth) { return TownStyles::Find(EPart::Hat,Cloth.Shape)!=nullptr; }

bool TownClothes::IsKnown(const FTownCloth& Cloth)
{
    return Shape(Cloth) && ClothColor(Cloth,false) && (IsHat(Cloth) ? Cloth.Second.IsNone() : ClothColor(Cloth,true)!=nullptr);
}

int32 TownClothes::Number(const FTownCloth& Cloth)
{
    if (!IsKnown(Cloth)) return 0;
    check(TownStyles::Options().Num()<=LineMask);
    const int32 Second=IsHat(Cloth) ? 0 : LineOf(ClothColor(Cloth,true));
    return (LineOf(Shape(Cloth))<<(2*LineBits)) | (LineOf(ClothColor(Cloth,false))<<LineBits) | Second;
}

FTownCloth TownClothes::FromNumber(int32 Number)
{
    const auto List=TownStyles::Options();
    const int32 First=Number>>(2*LineBits),Color=(Number>>LineBits)&LineMask,Second=Number&LineMask;
    if (Number<=0 || !List.IsValidIndex(First) || !List.IsValidIndex(Color) || !List.IsValidIndex(Second)) return {};
    FTownCloth Cloth{List[First].Id,List[Color].Id,List[First].Kind==EPart::Hat ? FName() : List[Second].Id};
    return IsKnown(Cloth) && TownClothes::Number(Cloth)==Number ? Cloth : FTownCloth();
}

FTownCloth TownClothes::Outfit(const FTownStyle& Look)
{
    return {TownStyles::Worn(Look,EPart::Outfit).Id,TownStyles::Worn(Look,EPart::TopColor).Id,TownStyles::Worn(Look,EPart::BottomColor).Id};
}

FTownCloth TownClothes::Hat(const FTownStyle& Look)
{
    const auto& Hat=TownStyles::Worn(Look,EPart::Hat);
    return Hat.Art.IsEmpty() ? FTownCloth() : FTownCloth{Hat.Id,TownStyles::Worn(Look,EPart::HatColor).Id,{}};
}

bool TownClothes::IsWorn(const FTownStyle& Look,const FTownCloth& Cloth)
{
    return !Cloth.IsNone() && (Cloth==Outfit(Look) || Cloth==Hat(Look));
}

FTownStyle TownClothes::PutOn(FTownStyle Look,const FTownCloth& Cloth)
{
    if (!IsKnown(Cloth)) return Look;
    const bool bHat=IsHat(Cloth);
    Look.At(bHat ? EPart::Hat : EPart::Outfit)=Cloth.Shape;
    Look.At(bHat ? EPart::HatColor : EPart::TopColor)=Cloth.Color;
    if (!bHat) Look.At(EPart::BottomColor)=Cloth.Second;
    return TownStyles::Clean(Look);
}

FTownStyle TownClothes::WithoutHat(FTownStyle Look)
{
    for (const auto& Option : TownStyles::Options())
        if (Option.Kind==EPart::Hat && Option.Art.IsEmpty())
        {
            Look.Hat=Option.Id;
            Look.HatColor=NAME_None;
            break;
        }
    return TownStyles::Clean(Look);
}

int32 TownClothes::Price(const FTownCloth& Cloth)
{
    const auto* Line=Shape(Cloth);
    return !Line ? 0 : Line->Price>0 ? Line->Price : IsHat(Cloth) ? HatPrice : OutfitPrice;
}

int32 TownClothes::SalePrice(const FTownOwnedCloth& Own)
{
    return (Own.Paid>0 ? Own.Paid : Price(Own.Cloth))/2;
}

FText TownClothes::Name(const FTownCloth& Cloth)
{
    const auto* Line=Shape(Cloth);
    return Line ? Line->Name : FText::GetEmpty();
}

FText TownClothes::Colors(const FTownCloth& Cloth)
{
    if (!IsKnown(Cloth)) return {};
    const FText First=ClothColor(Cloth,false)->Name;
    return IsHat(Cloth) ? First : FText::Format(INVTEXT("{0} · {1}"),First,ClothColor(Cloth,true)->Name);
}
