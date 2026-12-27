#pragma once

#include "Components/ActorComponent.h"
#include "TownLoanComponent.generated.h"

// What one villager still owes for their house. There is no interest, no due date and no reminder.
UCLASS(ClassGroup=(Town), meta=(BlueprintSpawnableComponent))
class SUBPROJECT_API UTownLoanComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    // A provisional price for the first house.
    static constexpr int32 Principal = 10000;

    FSimpleMulticastDelegate OnChanged;

    UFUNCTION(BlueprintPure, Category="Loan")
    int32 Owed() const { return Left; }

    // Never takes more than what is left.
    UFUNCTION(BlueprintCallable, Category="Loan")
    bool Reduce(int32 Amount);

    static bool IsValidSnapshot(int32 Amount) { return Amount>=0 && Amount<=Principal; }
    bool Restore(int32 Amount);

private:
    UPROPERTY(VisibleAnywhere, Category="Loan")
    int32 Left = Principal;
};
