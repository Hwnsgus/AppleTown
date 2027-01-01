#pragma once

#include "Core/Interaction/TownFieldTools.h"
#include "Core/Time/TownClockSubsystem.h"
#include "TownNetSubsystem.generated.h"

USTRUCT()
struct FTownNetRecord
{
    GENERATED_BODY()
    UPROPERTY(SaveGame)
    int32 Date = INDEX_NONE;
    UPROPERTY(SaveGame)
    TArray<int32> Caught;
};

// One deterministic set of airborne finds per civil date.
UCLASS()
class SUBPROJECT_API UTownNetSubsystem : public UWorldSubsystem
{
    GENERATED_BODY()
public:
    virtual void OnWorldBeginPlay(UWorld& World) override;
    virtual void Deinitialize() override;
    static TArray<FName> Season(FDateTime Date);
    static bool Valid(const FTownNetRecord& Saved,int32 Today);
    void Restore(const FTownNetRecord& Saved);
    FTownNetRecord Snapshot() const { return Record; }
    FSimpleMulticastDelegate OnChanged;
    struct FFlight
    {
        FName Item;
        FIntPoint Cell;
        FVector Center;
        TWeakObjectPtr<AActor> Model;
    };
    const TMap<int32,FFlight>& Swarm() const { return Flights; }
    // On a guest's computer: what is still in the air over the host's island. Only Item and Cell are read.
    void Show(const TMap<int32,FFlight>& Airborne);

private:
    FTownNetRecord Record;
    TMap<int32,FFlight> Flights;
    FTimerHandle StartTimer;
    FTimerHandle Animation;
    TWeakObjectPtr<class ATownFireworks> Fireworks;
    void Clear();
    void Launch(int32 Id,FName Item,FIntPoint Cell);
    void Refresh();
    void Animate();
    FTownFieldAction Begin(ATownCharacterBase* User);
};
