#pragma once

#include "CoreMinimal.h"
#include "TownClothes.generated.h"

enum class ETownStyleKind : uint8;
struct FTownStyle;
struct FTownStyleOption;

// One thing out of the clothes shop: a shape in its own colors. The same shape in other colors is another thing.
// The IDs are written out, also for the first line of a kind, and are in saved files.
USTRUCT()
struct SUBPROJECT_API FTownCloth
{
    GENERATED_BODY()

    // A hat or an outfit.
    UPROPERTY(SaveGame)
    FName Shape;
    // The hat, or the top of an outfit.
    UPROPERTY(SaveGame)
    FName Color;
    // The bottom of an outfit. None for a hat.
    UPROPERTY(SaveGame)
    FName Second;

    bool IsNone() const { return Shape.IsNone(); }
    bool operator==(const FTownCloth& Other) const = default;
};

// Somebody's own.
USTRUCT()
struct SUBPROJECT_API FTownOwnedCloth
{
    GENERATED_BODY()

    UPROPERTY(SaveGame)
    FTownCloth Cloth;
    // Zero for what was given for nothing.
    UPROPERTY(SaveGame)
    int32 Paid = 0;
};

// Between the list of parts and the look of a player. Nothing here knows who owns what.
namespace TownClothes
{
    // All three names are in the list, and it is something one can take off a hanger.
    SUBPROJECT_API bool IsKnown(const FTownCloth& Cloth);
    SUBPROJECT_API bool IsHat(const FTownCloth& Cloth);
    // Null unless it is a hat or an outfit of the list.
    SUBPROJECT_API const FTownStyleOption* Shape(const FTownCloth& Cloth);

    // The names of buttons and questions to the host. Good for this list only, so never saved. Zero is nothing.
    SUBPROJECT_API int32 Number(const FTownCloth& Cloth);
    SUBPROJECT_API FTownCloth FromNumber(int32 Number);

    // Out of a look. There is always an outfit. None for a bare head.
    SUBPROJECT_API FTownCloth Outfit(const FTownStyle& Look);
    SUBPROJECT_API FTownCloth Hat(const FTownStyle& Look);
    SUBPROJECT_API bool IsWorn(const FTownStyle& Look,const FTownCloth& Cloth);
    SUBPROJECT_API FTownStyle PutOn(FTownStyle Look,const FTownCloth& Cloth);
    SUBPROJECT_API FTownStyle WithoutHat(FTownStyle Look);

    // In coins. Selling gives back half of what was paid, and half the price of what was a gift.
    SUBPROJECT_API int32 Price(const FTownCloth& Cloth);
    SUBPROJECT_API int32 SalePrice(const FTownOwnedCloth& Own);
    SUBPROJECT_API FText Name(const FTownCloth& Cloth);
    SUBPROJECT_API FText Colors(const FTownCloth& Cloth);
}
