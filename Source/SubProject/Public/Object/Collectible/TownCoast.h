#pragma once

#include "GameFramework/Actor.h"
#include "TownCoast.generated.h"

// Lets a rod reach the sea from every beach. Placed over the island grid when the village opens.
UCLASS(NotPlaceable)
class SUBPROJECT_API ATownCoast : public AActor
{
    GENERATED_BODY()
public:
    ATownCoast();
    // Half of the walkable land, measured from this actor.
    void Surround(const FVector2D& Land);

private:
    UPROPERTY()
    TArray<TObjectPtr<class UTownInteractionPoint>> Spots;
};
