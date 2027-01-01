#pragma once

#include "Object/TownScenery.h"
#include "TownCafe.generated.h"

// The open-air cafe: a counter, a lane for whoever works, and a back shelf. The cafe subsystem runs the orders.
UCLASS()
class SUBPROJECT_API ATownCafe : public ATownScenery
{
    GENERATED_BODY()
public:
    ATownCafe();

    static constexpr int32 Seats = 3;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Cafe")
    TObjectPtr<class UTownInteractionPoint> Point;

    // Where the player orders a drink. Only enabled while a resident works the counter.
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Cafe")
    TObjectPtr<class UTownInteractionPoint> OrderPoint;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Cafe")
    TObjectPtr<class UTownCafeStockComponent> Stock;

    // Behind the counter.
    UFUNCTION(BlueprintPure, Category="Cafe")
    FVector StaffSpot() const;
    // Where the customer with this ticket stands.
    UFUNCTION(BlueprintPure, Category="Cafe")
    FVector CustomerSpot(int32 Index) const;
    // The whole lane including both ways out. Residents and furniture stay away from it.
    TArray<FVector> StaffLane() const;

    // Shows a cup in front of one customer. None clears it.
    void SetCup(int32 Index,FName Art);
    FName Cup(int32 Index) const { return Shown.IsValidIndex(Index) ? Shown[Index] : NAME_None; }

protected:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
    UPROPERTY(VisibleAnywhere)
    TObjectPtr<class UBoxComponent> Counter;
    UPROPERTY(VisibleAnywhere)
    TObjectPtr<class UBoxComponent> BackShelf;
    UPROPERTY(VisibleAnywhere)
    TArray<TObjectPtr<class UStaticMeshComponent>> Cups;
    TArray<FName> Shown;
};
