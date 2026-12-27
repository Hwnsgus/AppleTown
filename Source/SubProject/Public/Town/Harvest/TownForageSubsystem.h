#pragma once

#include "Subsystems/WorldSubsystem.h"
#include "Town/Environment/TownWalkMap.h"
#include "TownForageSubsystem.generated.h"

enum class ETownPhase : uint8;

// Scatters craft materials and a few fossils over the island at every new quarter of the day, up to a small limit.
UCLASS()
class SUBPROJECT_API UTownForageSubsystem : public UWorldSubsystem
{
    GENERATED_BODY()
public:
    // After the save has been restored.
    void Start();
    void Stop();
    virtual void Deinitialize() override;

    static int32 Limit(FName Item);
    // Fossils of every kind together. The ones the museum still misses come first.
    static constexpr int32 FossilLimit=2;
    int32 LastQuarter() const { return Filled; }
    void Restore(int32 Quarter) { Filled=Quarter; }

private:
    FTownWalkMap Map;
    TArray<FIntPoint> Trees;
    FRandomStream Random;
    int32 Filled = INDEX_NONE;
    bool bRunning = false;
    void OnPhase(int32 Day,ETownPhase Phase);
    void Fill();
    bool Pick(FName Item,FIntPoint& Cell);
    FName PickFossil(const TMap<FName,int32>& Lying);
};
