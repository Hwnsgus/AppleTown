#pragma once

#include "Core/Interaction/TownFieldTools.h"
#include "Core/Time/TownClockSubsystem.h"
#include "TownDigSubsystem.generated.h"

USTRUCT()
struct FTownDigRecord
{
    GENERATED_BODY()
    UPROPERTY(SaveGame)
    int32 Date = INDEX_NONE;
    UPROPERTY(SaveGame)
    TArray<FIntPoint> Taken;
};

// The same buried sites for the entire island. Only successful claims persist.
UCLASS()
class SUBPROJECT_API UTownDigSubsystem : public UWorldSubsystem
{
    GENERATED_BODY()
public:
    virtual void OnWorldBeginPlay(UWorld& World) override;
    virtual void Deinitialize() override;
    FTownDigRecord Snapshot() const { return Record; }
    bool Valid(const FTownDigRecord& Saved,int32 Today) const;
    void Restore(const FTownDigRecord& Saved);
    const TMap<FIntPoint,FName>& Sites() const { return Buried; }
    // On a guest's computer: what the host has buried, and what is already gone.
    void Show(const TMap<FIntPoint,FName>& Sites,const TArray<FIntPoint>& Taken);
    FSimpleMulticastDelegate OnChanged;

private:
    FTownDigRecord Record;
    TMap<FIntPoint,FName> Buried;
    TMap<FIntPoint,TWeakObjectPtr<AActor>> Marks;
    FTimerHandle StartTimer;
    void Refresh();
    void Draw();
    FTownFieldAction Begin(ATownCharacterBase* User);
    // The nearest site within reach that nobody has dug up yet.
    bool Target(const ATownCharacterBase& User,FIntPoint& Cell) const;
    TSharedRef<struct FTownDebris> Scatter(FIntPoint Cell);
    void OnSwung(ATownCharacterBase* User);
    void Settle(TSharedRef<struct FTownDebris> Dust,TWeakObjectPtr<ATownCharacterBase> User);
    void Clear();
};
