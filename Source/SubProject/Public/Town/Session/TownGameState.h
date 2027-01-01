#pragma once

#include "GameFramework/GameStateBase.h"
#include "Town/Decoration/TownDecorationTypes.h"
#include "Town/Harvest/TownGardenSubsystem.h"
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

    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
};
