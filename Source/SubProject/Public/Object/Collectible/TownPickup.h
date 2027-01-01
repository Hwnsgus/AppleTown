#pragma once

#include "GameFramework/Actor.h"
#include "TownPickup.generated.h"

class UTownInteractionPoint;
class USphereComponent;
class UStaticMeshComponent;

// How it came to lie here, for the computers of guests.
USTRUCT()
struct FTownFall
{
    GENERATED_BODY()
    UPROPERTY()
    FName Item;
    UPROPERTY()
    FVector Origin = FVector::ZeroVector;
    UPROPERTY()
    FVector End = FVector::ZeroVector;
    UPROPERTY()
    float Delay = 0;
    // Whoever comes later finds it on the ground.
    UPROPERTY()
    bool bLanded = false;
};

// A physical item has one final resting place, even if saved during its fall.
UCLASS()
class SUBPROJECT_API ATownPickup : public AActor
{
    GENERATED_BODY()
public:
    ATownPickup();
    virtual void Tick(float Seconds) override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

    void Release(FName Id, const FVector& End, float Delay, bool bInstant = false);
    FName ItemId() const { return Item; }
    FVector RestLocation() const { return Destination; }

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Item")
    TObjectPtr<UTownInteractionPoint> Point;

private:
    bool IsWithinEarshot() const;
    UPROPERTY(VisibleAnywhere)
    TObjectPtr<USphereComponent> Hover;
    UPROPERTY(VisibleAnywhere)
    TObjectPtr<UStaticMeshComponent> Visual;
    UPROPERTY(ReplicatedUsing=OnRep_Fall)
    FTownFall Fall;
    UFUNCTION()
    void OnRep_Fall();

    FName Item;
    FVector Origin;
    FVector Destination;
    float Age = 0;
    float Flight = 0;
};
