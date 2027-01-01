#include "Player/Customization/TownStyle.h"

FName& FTownStyle::At(ETownStyleKind Kind)
{
    // In the order of ETownStyleKind.
    static constexpr FName FTownStyle::* Fields[]={
        &FTownStyle::Face,&FTownStyle::Hair,&FTownStyle::Eyes,&FTownStyle::Brows,&FTownStyle::Nose,&FTownStyle::Mouth,
        &FTownStyle::Blush,&FTownStyle::Hat,&FTownStyle::Outfit,
        &FTownStyle::Skin,&FTownStyle::HairColor,&FTownStyle::EyeColor,&FTownStyle::BlushColor,&FTownStyle::HatColor,
        &FTownStyle::TopColor,&FTownStyle::BottomColor};
    static_assert(UE_ARRAY_COUNT(Fields)==int32(ETownStyleKind::Count));
    return this->*Fields[int32(Kind)];
}

bool FTownStyle::NetSerialize(FArchive& Ar,UPackageMap*,bool& bOutSuccess)
{
    constexpr int32 Kinds=int32(ETownStyleKind::Count);
    static_assert(Kinds<32);
    uint32 Chosen=0;
    if (Ar.IsLoading()) *this={};
    else for (int32 I=0;I<Kinds;++I) if (!At(ETownStyleKind(I)).IsNone()) Chosen|=1u<<I;
    Ar << Chosen;
    bOutSuccess=!(Chosen>>Kinds);
    for (int32 I=0;I<Kinds && bOutSuccess && !Ar.IsError();++I)
    {
        if (!(Chosen>>I & 1)) continue;
        FName& Id=At(ETownStyleKind(I));
        FString Text=Ar.IsLoading() ? FString() : Id.ToString();
        uint8 Letters=uint8(FMath::Min(Text.Len(),Limit));
        Ar << Letters;
        bOutSuccess=Letters>0 && Letters<=Limit;
        if (!bOutSuccess) break;
        for (int32 Index=0;Index<Letters && !Ar.IsError();++Index)
        {
            uint8 Letter=Ar.IsLoading() ? 0 : uint8(Text[Index]);
            Ar << Letter;
            if (Ar.IsLoading() && Letter) Text+=TCHAR(Letter);
        }
        if (Ar.IsLoading() && !Ar.IsError()) Id=FName(*Text,FNAME_Find);
    }
    if (!bOutSuccess) Ar.SetError();
    if (Ar.IsLoading() && Ar.IsError()) *this={};
    return true;
}
