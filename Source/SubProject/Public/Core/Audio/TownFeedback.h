#pragma once

#include "Subsystems/WorldSubsystem.h"
#include "TownFeedback.generated.h"

class USoundBase;

// Short-lived feedback for the local player. No inventory data or rewards are owned here.
UCLASS()
class SUBPROJECT_API UTownFeedback : public UWorldSubsystem
{
    GENERATED_BODY()
public:
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    void Play(FName Cue, float Pitch = 1.f, float Gain = 1.f) const;
    void Notify(const FText& Message, FName Cue, FName ItemId = NAME_None);
    FText Message() const;
    FName Icon() const { return Item; }
    bool HasSound(FName Cue) const;

private:
    UPROPERTY()
    TMap<FName, TObjectPtr<USoundBase>> Sounds;
    FText LastMessage;
    FName Item;
    double Until = 0;
};
