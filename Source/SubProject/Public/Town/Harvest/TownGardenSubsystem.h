#pragma once

#include "Core/Interaction/TownFieldTools.h"
#include "Core/Time/TownClockSubsystem.h"
#include "TownGardenSubsystem.generated.h"

USTRUCT()
struct FTownPlant
{
    GENERATED_BODY()
    UPROPERTY(SaveGame)
    FIntPoint Cell = FIntPoint::ZeroValue;
    UPROPERTY(SaveGame)
    FName Kind;
    UPROPERTY(SaveGame)
    int32 Planted = 0;
};

UCLASS()
class SUBPROJECT_API UTownGardenSubsystem : public UWorldSubsystem
{
    GENERATED_BODY()
public:
    virtual void OnWorldBeginPlay(UWorld& World) override;
    virtual void Deinitialize() override;
    void Cycle();
    FString Prompt() const;
    bool Contains(FIntPoint Cell) const { return Plants.Contains(Cell); }
    static int32 Stage(const FTownPlant& Plant,int32 Today);
    TArray<FTownPlant> Snapshot() const;
    bool Valid(const TArray<FTownPlant>& Saved,int32 Today,const struct FTownIslandLayout& Layout) const;
    void Restore(const TArray<FTownPlant>& Saved);
    FSimpleMulticastDelegate OnChanged;

private:
    TMap<FIntPoint,FTownPlant> Plants;
    TMap<FIntPoint,TWeakObjectPtr<AActor>> Visuals;
    int32 Choice = 0;
    FTownFieldAction Begin(ATownCharacterBase* User);
    void Refresh(int32 Day,ETownPhase Phase);
};
