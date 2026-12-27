#pragma once

#include "Object/TownProp.h"
#include "TownAppleTree.generated.h"

class UCapsuleComponent;

// Holds the visible fruit and the next harvest time for this tree only.
UCLASS()
class SUBPROJECT_API ATownAppleTree : public ATownProp
{
    GENERATED_BODY()

public:
    ATownAppleTree();

    UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category="Orchard")
    FName TreeId;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Orchard", meta=(ClampMin="1"))
    float RegrowSeconds = 180.f;

    UPROPERTY(VisibleAnywhere, Category="Orchard")
    TArray<TObjectPtr<UStaticMeshComponent>> Fruit;

    bool IsRipe() const;
    float Remaining() const;
    void SetRemaining(float Seconds);

private:
    UPROPERTY(VisibleAnywhere)
    TObjectPtr<UCapsuleComponent> Trunk;

    FTimerHandle Regrow;
    void Ripen();
};
