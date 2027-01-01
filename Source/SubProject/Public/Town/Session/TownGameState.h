#pragma once

#include "Business/Cafe/TownCafeSubsystem.h"
#include "Business/Startup/TownBusinessSubsystem.h"
#include "GameFramework/GameStateBase.h"
#include "Town/Decoration/TownDecorationTypes.h"
#include "Town/Harvest/TownGardenSubsystem.h"
#include "Town/Shop/TownShopSubsystem.h"
#include "TownGameState.generated.h"

// What a guest needs to build the host's island and read its clock.
USTRUCT()
struct SUBPROJECT_API FTownIslandNews
{
    GENERATED_BODY()

    // Zero until the host has opened the save.
    UPROPERTY()
    int32 Issue = 0;

    UPROPERTY()
    int32 Seed = 0;

    // Ticks of the host's first village day.
    UPROPERTY()
    int64 FirstDate = 0;

    // Village seconds minus the seconds the host's world has run. It only changes when time is skipped.
    UPROPERTY()
    double ClockOffset = 0;

    // Outdoors only. Without it a guest would bump into furniture they cannot see.
    UPROPERTY()
    TArray<FTownFurnishing> Furniture;

    // Two bits for each cell of the grid, row by row.
    UPROPERTY()
    TArray<uint8> Paths;
};

USTRUCT()
struct FTownTreeNews
{
    GENERATED_BODY()
    UPROPERTY()
    FName Tree;
    // In the host's world time.
    UPROPERTY()
    double RipeAt = 0;
};

USTRUCT()
struct FTownFindNews
{
    GENERATED_BODY()
    UPROPERTY()
    int32 Id = 0;
    UPROPERTY()
    FName Item;
    UPROPERTY()
    FIntPoint Cell = FIntPoint::ZeroValue;
    UPROPERTY()
    bool bTaken = false;
};

// What grows, lies buried and flies about. The host draws it once, so every computer shows the same.
USTRUCT()
struct SUBPROJECT_API FTownFieldNews
{
    GENERATED_BODY()
    UPROPERTY()
    int32 Issue = 0;
    // Only the ones without fruit.
    UPROPERTY()
    TArray<FTownTreeNews> Bare;
    UPROPERTY()
    TArray<FTownPlant> Plants;
    UPROPERTY()
    TArray<FTownFindNews> Buried;
    UPROPERTY()
    TArray<FTownFindNews> Airborne;
    // How often each tree has been shaken. Id counts, Item names the tree.
    UPROPERTY()
    TArray<FTownFindNews> Shaken;
};

USTRUCT()
struct FTownRoomNews
{
    GENERATED_BODY()
    UPROPERTY()
    FName Address;
    UPROPERTY()
    FTownRoomLayout Layout;
};

// What stands in every room, also in those nobody is in. So a guest's computer never waits for it at the door.
USTRUCT()
struct SUBPROJECT_API FTownHomeNews
{
    GENERATED_BODY()
    UPROPERTY()
    int32 Issue = 0;
    UPROPERTY()
    TArray<FTownRoomNews> Rooms;
    UPROPERTY()
    TArray<FName> Donated;
    // The name of the host's shop, or nothing before it is founded.
    UPROPERTY()
    FText Shop;
};

// The front doors that move right now, by address.
USTRUCT()
struct SUBPROJECT_API FTownDoorNews
{
    GENERATED_BODY()
    UPROPERTY()
    TArray<FName> Open;
    UPROPERTY()
    TArray<FName> Rattling;
};

// Who is in bed, and the night that everybody sleeps through together.
USTRUCT()
struct SUBPROJECT_API FTownRestNews
{
    GENERATED_BODY()
    UPROPERTY()
    uint8 InBed = 0;
    UPROPERTY()
    uint8 People = 0;
    UPROPERTY()
    bool bAsleep = false;
    // The village time at which the last night ended.
    UPROPERTY()
    double WokeAt = 0;
    bool operator==(const FTownRestNews& Other) const = default;
};

// Carries the news from the host to the guests. It decides nothing.
UCLASS()
class SUBPROJECT_API ATownGameState : public AGameStateBase
{
    GENERATED_BODY()
public:
    UPROPERTY(Replicated)
    FTownIslandNews News;

    UPROPERTY(Replicated)
    FTownFieldNews Field;

    UPROPERTY(Replicated)
    FTownHomeNews Homes;

    UPROPERTY(Replicated)
    FTownDoorNews Doors;

    UPROPERTY(Replicated)
    FTownRestNews Rest;

    // What is for sale at the stall, the cafe and the host's own shop.
    UPROPERTY(Replicated)
    TArray<FTownOffer> Stall;

    UPROPERTY(Replicated)
    FTownCafeView Cafe;

    UPROPERTY(Replicated)
    FTownStoreView Store;

    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
};
