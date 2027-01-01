#pragma once

#include "GameplayTagContainer.h"
#include "Subsystems/WorldSubsystem.h"
#include "TownHarvestSubsystem.generated.h"

class ATownCharacterBase;
class ATownPickup;
class ATownAppleTree;
class ATownFishingLine;
class UTownInteractionPoint;

// Coordinates transfer between the world and bags. The only owner of quantities is the bag.
UCLASS()
class SUBPROJECT_API UTownHarvestSubsystem : public UWorldSubsystem
{
    GENERATED_BODY()
public:
    FSimpleMulticastDelegate OnWorldItemsChanged;
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    virtual void OnWorldBeginPlay(UWorld& World) override;
    virtual void Deinitialize() override;

    UFUNCTION(BlueprintCallable, Category="Bag")
    bool PutDown(ATownCharacterBase* User,int32 Slot);
    // In front of somebody, out of nobody's bag.
    ATownPickup* LayDown(ATownCharacterBase& User,FName Item);

    ATownPickup* SpawnItem(FName Item, const FVector& Origin, const FVector& End,
        float Delay = 0.f, bool bInstant = false);

private:
    TMap<FGuid,TWeakObjectPtr<ATownFishingLine>> Lines;
    void OnFishingStage(FGuid Id, ATownCharacterBase* User, UTownInteractionPoint* Point, FGameplayTag State);
    bool Resolve(ATownCharacterBase* User, UTownInteractionPoint* Point, FGuid Id);
    bool Shake(ATownCharacterBase* User, ATownAppleTree* Tree);
    bool Give(ATownCharacterBase* User, FName Item, bool bFish);
    FVector Landing(ATownCharacterBase* User, const FVector& Offset, FName Item,
        TConstArrayView<FVector> Reserved = {}) const;
};
