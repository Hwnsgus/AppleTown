#pragma once

#include "Core/Crafting/TownRecipes.h"
#include "Subsystems/WorldSubsystem.h"
#include "TownCraftingSubsystem.generated.h"

class ATownCharacterBase;
class UTownInteractionPoint;
struct FAbilityEndedData;

enum class ETownCraftResult : uint8
{
    Ok, NoBench, Busy, NoRecipe, Missing, NoSpace
};

// One job at a bench: check the shape, do the work, then swap materials for the result.
// Nothing leaves the bag until the work is finished.
UCLASS()
class SUBPROJECT_API UTownCraftingSubsystem : public UWorldSubsystem
{
    GENERATED_BODY()
public:
    virtual void Deinitialize() override;

    bool IsAtBench(ATownCharacterBase* User) const;
    bool IsWorking(const ATownCharacterBase* User) const;
    ETownCraftResult Check(ATownCharacterBase* User,TConstArrayView<FName> Board) const;
    ETownCraftResult Begin(ATownCharacterBase* User,TConstArrayView<FName> Board);

private:
    struct FJob
    {
        TWeakObjectPtr<ATownCharacterBase> User;
        TWeakObjectPtr<UTownInteractionPoint> Bench;
        const FTownRecipe* Recipe = nullptr;
        FDelegateHandle Ended;
    };
    TArray<FJob> Jobs;
    void OnWorkEnded(const FAbilityEndedData& Data,TWeakObjectPtr<ATownCharacterBase> Worker);
    UFUNCTION()
    void OnLeft(AActor* User,UTownInteractionPoint* Point,FGuid Id,bool bCompleted);
};
