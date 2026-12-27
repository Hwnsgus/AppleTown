#pragma once

#include "Object/TownScenery.h"
#include "TownStall.generated.h"

// The open-air market stall. The shop subsystem decides what lies on the counter.
UCLASS()
class SUBPROJECT_API ATownStall : public ATownScenery
{
    GENERATED_BODY()
public:
    ATownStall();

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Stall")
    TObjectPtr<class UTownInteractionPoint> Point;

    // Where a customer stands.
    UFUNCTION(BlueprintPure, Category="Stall")
    FVector Landing() const;
};
