#pragma once

#include "CoreMinimal.h"
#include "TownStyle.generated.h"

// Everything a player can choose about themselves. Parts first, then the colors.
enum class ETownStyleKind : uint8
{
    Face, Hair, Eyes, Brows, Nose, Mouth, Blush, Hat, Outfit,
    Skin, HairColor, EyeColor, BlushColor, HatColor, TopColor, BottomColor,
    Count
};

// The look a player has chosen, as IDs from TownStyles::Options. None is the look everybody starts with.
// The names of these fields and the IDs are in saved files. Neither is ever renamed.
USTRUCT()
struct SUBPROJECT_API FTownStyle
{
    GENERATED_BODY()

    UPROPERTY(SaveGame)
    FName Face;
    UPROPERTY(SaveGame)
    FName Hair;
    UPROPERTY(SaveGame)
    FName Eyes;
    UPROPERTY(SaveGame)
    FName Brows;
    UPROPERTY(SaveGame)
    FName Nose;
    UPROPERTY(SaveGame)
    FName Mouth;
    UPROPERTY(SaveGame)
    FName Blush;
    UPROPERTY(SaveGame)
    FName Hat;
    UPROPERTY(SaveGame)
    FName Outfit;

    UPROPERTY(SaveGame)
    FName Skin;
    UPROPERTY(SaveGame)
    FName HairColor;
    UPROPERTY(SaveGame)
    FName EyeColor;
    UPROPERTY(SaveGame)
    FName BlushColor;
    UPROPERTY(SaveGame)
    FName HatColor;
    UPROPERTY(SaveGame)
    FName TopColor;
    UPROPERTY(SaveGame)
    FName BottomColor;

    FName& At(ETownStyleKind Kind);
    FName At(ETownStyleKind Kind) const { return const_cast<FTownStyle*>(this)->At(Kind); }
    // Nothing chosen, so the first line of everything is shown.
    bool IsPlain() const { return *this==FTownStyle(); }
    bool operator==(const FTownStyle& Other) const = default;

    // Letters in an ID at most.
    static constexpr int32 Limit = 32;
    // IDs travel as text. One this game does not know arrives as None and is never added to the table of names.
    bool NetSerialize(FArchive& Ar,class UPackageMap* Map,bool& bOutSuccess);
};

template<> struct TStructOpsTypeTraits<FTownStyle> : TStructOpsTypeTraitsBase2<FTownStyle>
{
    enum { WithNetSerializer = true, WithIdenticalViaEquality = true };
};
