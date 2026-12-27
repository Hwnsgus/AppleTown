#pragma once

#include "Components/ActorComponent.h"
#include "TownWorkRecordComponent.generated.h"

USTRUCT()
struct SUBPROJECT_API FTownWorkHistory
{
    GENERATED_BODY()

    UPROPERTY(SaveGame)
    int32 Neat = 0;

    // Cups handed to each resident.
    UPROPERTY(SaveGame)
    TMap<FName,int32> Cups;
};

// One person's experience of part-time work. There are no marks for mistakes.
UCLASS(ClassGroup=(Town), meta=(BlueprintSpawnableComponent))
class SUBPROJECT_API UTownWorkRecordComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    // From this many cups on, a resident is a regular.
    static constexpr int32 RegularCups = 3;

    int32 Total() const;
    int32 Neat() const { return History.Neat; }
    int32 Cups(FName Resident) const { return History.Cups.FindRef(Resident); }
    bool IsRegular(FName Resident) const { return Cups(Resident)>=RegularCups; }
    void Served(FName Resident,bool bNeat);

    const FTownWorkHistory& Snapshot() const { return History; }
    static bool IsValidSnapshot(const FTownWorkHistory& Saved);
    bool Restore(const FTownWorkHistory& Saved);

    FSimpleMulticastDelegate OnChanged;

private:
    UPROPERTY()
    FTownWorkHistory History;
};
