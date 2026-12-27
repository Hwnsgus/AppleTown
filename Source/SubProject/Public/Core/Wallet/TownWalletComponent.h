#pragma once

#include "Components/ActorComponent.h"
#include "TownWalletComponent.generated.h"

// One character's coins. There is no debt, so a balance never goes below zero.
UCLASS(ClassGroup=(Town), meta=(BlueprintSpawnableComponent))
class SUBPROJECT_API UTownWalletComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    static constexpr int32 Starting = 500;
    static constexpr int32 Limit = 9999999;

    FSimpleMulticastDelegate OnChanged;

    UFUNCTION(BlueprintPure, Category="Wallet")
    int32 Balance() const { return Coins; }

    UFUNCTION(BlueprintPure, Category="Wallet")
    bool CanPay(int32 Amount) const { return Amount>=0 && Amount<=Coins; }
    UFUNCTION(BlueprintPure, Category="Wallet")
    bool CanEarn(int32 Amount) const { return Amount>=0 && Amount<=Limit-Coins; }

    UFUNCTION(BlueprintCallable, Category="Wallet")
    bool Pay(int32 Amount);
    UFUNCTION(BlueprintCallable, Category="Wallet")
    bool Earn(int32 Amount);

    static bool IsValidBalance(int32 Amount) { return Amount>=0 && Amount<=Limit; }
    bool Restore(int32 Amount);

    // The only place that names the currency.
    static FText Format(int32 Amount);

private:
    UPROPERTY(VisibleAnywhere, Category="Wallet")
    int32 Coins = Starting;
};
