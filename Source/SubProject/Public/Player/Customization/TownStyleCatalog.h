#pragma once

#include "Core/Character/TownLook.h"
#include "Player/Customization/TownStyle.h"

// Who may choose it. Everybody from the start, or whoever has bought it at the clothes shop.
enum class ETownStyleFrom : uint8 { Start, Shop };

// One line of the list. It is a part or a color, depending on its kind.
struct FTownStyleOption
{
    ETownStyleKind Kind;
    // Saved and sent to friends, so it is never renamed and never used again for something else.
    FName Id;
    FText Name;
    ETownStyleFrom From;
    // Inside Player/Customization, or a whole path. Empty is a part that wears nothing, like no hat.
    // An outfit is several meshes and this is the beginning of their names: _Body, _ArmL, _ArmR and so on.
    FString Art;
    // Hair: the same hair under a hat. Outfit: the lower arms, without the L or R at the end.
    // Eyes: what they look like when shut, if it is not the one for all of them.
    FString Extra;
    FColor Color = FColor::White;
    // Hats and outfits, in coins. Zero takes the usual price of its kind.
    int32 Price = 0;
};

namespace TownStyles
{
    // The first line of each kind is the look everybody starts with.
    SUBPROJECT_API TConstArrayView<FTownStyleOption> Options();
    // Null for an ID that is not in the list, or belongs to another kind.
    SUBPROJECT_API const FTownStyleOption* Find(ETownStyleKind Kind,FName Id);
    SUBPROJECT_API const FTownStyleOption& Default(ETownStyleKind Kind);
    // What is worn now, with the default for everything unknown.
    SUBPROJECT_API const FTownStyleOption& Worn(const FTownStyle& Style,ETownStyleKind Kind);
    // Forgets what is not in the list. Choosing a default is the same as choosing nothing.
    SUBPROJECT_API FTownStyle Clean(const FTownStyle& Style);

    // Hats and clothes, with their colors. They come from the clothes shop.
    SUBPROJECT_API bool IsClothes(ETownStyleKind Kind);
    // Close enough to look like one piece of cloth, so a top and a bottom are never sold like this.
    SUBPROJECT_API bool IsSameCloth(const FColor& A,const FColor& B);
    // The same person in clothes drawn from what everybody has from the start. Top and bottom never have the same color.
    SUBPROJECT_API FTownStyle FirstClothes(FTownStyle Style,FRandomStream& Chance);

    // The meshes and colors of a look, also of somebody who has chosen nothing. Empty for the original model, when a mesh is missing.
    // Bareheaded shows the whole hair, whatever hat was chosen.
    SUBPROJECT_API FTownDress Dress(const FTownStyle& Style,bool bBareheaded=false);
    // Nobody chooses these two. They stay readable on every skin.
    SUBPROJECT_API FLinearColor MouthColor(const FLinearColor& Skin);
    SUBPROJECT_API FLinearColor BrowColor(const FLinearColor& Hair,const FLinearColor& Skin);

#if WITH_DEV_AUTOMATION_TESTS
    // Another list for a test. Empty it afterwards.
    SUBPROJECT_API TArray<FTownStyleOption>& TestOptions();
#endif
}
