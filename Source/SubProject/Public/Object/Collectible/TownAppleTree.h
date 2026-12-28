#pragma once

#include "Object/TownProp.h"
#include "TownAppleTree.generated.h"

class UCapsuleComponent;

// Any fruit tree; the class keeps the name of the first one. Holds the visible fruit and the next harvest time for this tree only.
UCLASS()
class SUBPROJECT_API ATownAppleTree : public ATownProp
{
    GENERATED_BODY()

public:
    ATownAppleTree();

    UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category="Orchard")
    FName TreeId;

    // The item that grows here. Its tree model and branch positions are set by Tools/Town/place_fruits.py.
    UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category="Orchard")
    FName Kind = TEXT("Fruit.Apple");

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Orchard", meta=(ClampMin="1"))
    float RegrowSeconds = 180.f;

    UPROPERTY(VisibleAnywhere, Category="Orchard")
    TArray<TObjectPtr<UStaticMeshComponent>> Fruit;

    bool IsRipe() const;
    float Remaining() const;
    void SetRemaining(float Seconds);

    virtual void OnConstruction(const FTransform& Transform) override;

protected:
    virtual void BeginPlay() override;

private:
    UPROPERTY(VisibleAnywhere)
    TObjectPtr<UCapsuleComponent> Trunk;

    FTimerHandle Regrow;
    void Ripen();
    void Dress();
};
