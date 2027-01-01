#pragma once

#include "CoreMinimal.h"
#include "TownDecorationTypes.generated.h"

// Terrain and furniture occupy independent layers of the same grid.
UENUM(BlueprintType)
enum class ETownPath : uint8
{
    Grass, Earth, Stone, Deck
};

USTRUCT(BlueprintType)
struct SUBPROJECT_API FTownFurnishing
{
    GENERATED_BODY()

    UPROPERTY(SaveGame, BlueprintReadOnly, Category="Decoration")
    FName Item;

    UPROPERTY(SaveGame, BlueprintReadOnly, Category="Decoration")
    FIntPoint Cell = FIntPoint::ZeroValue;

    UPROPERTY(SaveGame, BlueprintReadOnly, Category="Decoration")
    uint8 Turns = 0;

    FIntPoint Size() const;
    bool operator==(const FTownFurnishing&) const = default;
};

USTRUCT()
struct SUBPROJECT_API FTownRoomLayout
{
    GENERATED_BODY()

    // Bounds when furnished. The live grid is checked again on every visit.
    UPROPERTY(SaveGame)
    FIntPoint Dimensions = FIntPoint::ZeroValue;

    UPROPERTY(SaveGame)
    TArray<FTownFurnishing> Furniture;

    // Older furnished rooms contain only the player's design.
    UPROPERTY(SaveGame)
    bool bUseResidentFurniture = false;
};

USTRUCT()
struct SUBPROJECT_API FTownIslandLayout
{
    GENERATED_BODY()

    UPROPERTY(SaveGame)
    TArray<FTownFurnishing> Furniture;

    UPROPERTY(SaveGame)
    TMap<FIntPoint,ETownPath> Paths;

    // Door address, independent of the shared level name, load order and world offset.
    UPROPERTY(SaveGame)
    TMap<FName,FTownRoomLayout> Rooms;
};

enum class ETownEditResult : uint8
{
    Ok, Outside, Terrain, Reserved, Occupied, Character, Pickup, Missing, NoSpace, Empty, Unavailable, Planted, ResidentOwned, HostFull, NotAllowed,
    // A guest has asked the host, and the answer comes later.
    Asked
};

namespace TownDecoration
{
    SUBPROJECT_API FName PathArt(ETownPath Type);
    SUBPROJECT_API FText PathName(ETownPath Type);
    SUBPROJECT_API FText Explain(ETownEditResult Result);
}
