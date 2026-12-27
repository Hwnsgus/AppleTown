#pragma once

#include "GameFramework/Actor.h"
#include "TownPickup.generated.h"

class UTownInteractionPoint;
class USphereComponent;
class UStaticMeshComponent;

// A physical item has one final resting place, even if saved during its fall.
UCLASS()
class SUBPROJECT_API ATownPickup : public AActor
{
    GENERATED_BODY()
public:
    ATownPickup();
    virtual void Tick(float Seconds) override;

    void Release(FName Id, const FVector& End, float Delay, bool bInstant = false);
    FName ItemId() const { return Item; }
    FVector RestLocation() const { return Destination; }

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Item")
    TObjectPtr<UTownInteractionPoint> Point;

private:
    UPROPERTY(VisibleAnywhere)
    TObjectPtr<USphereComponent> Hover;
    UPROPERTY(VisibleAnywhere)
    TObjectPtr<UStaticMeshComponent> Visual;
    FName Item;
    FVector Origin;
    FVector Destination;
    float Age = 0;
    float Flight = 0;
};
