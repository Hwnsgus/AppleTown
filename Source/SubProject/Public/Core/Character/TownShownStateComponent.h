#pragma once

#include "Components/ActorComponent.h"
#include "GameplayTagContainer.h"
#include "TownShownStateComponent.generated.h"

// Shows one character's posture, activity and held tool to every other computer.
// The host's tags decide. Only the tool in a guest's hand comes from that guest.
UCLASS()
class SUBPROJECT_API UTownShownStateComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    UTownShownStateComponent();
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    virtual void PreReplication(IRepChangedPropertyTracker& Tracker) override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

private:
    // One bit for each entry of Tags().
    UPROPERTY(ReplicatedUsing=OnRep_Shown)
    uint16 Shown = 0;

    // For the guest themselves: the last message from them that Shown takes into account.
    UPROPERTY(ReplicatedUsing=OnRep_Heard)
    int32 Heard = 0;

    // What this computer has made of Shown so far.
    uint16 Applied = 0;

    // Somebody seated or indoors is not in the way.
    UPROPERTY(ReplicatedUsing=OnRep_Solid)
    bool bSolid = true;

    TArray<FDelegateHandle> Hands;
    static TConstArrayView<FGameplayTag> Tags();
    class UAbilitySystemComponent* Abilities() const;

    UFUNCTION()
    void OnRep_Shown();
    UFUNCTION()
    void OnRep_Heard();
    UFUNCTION()
    void OnRep_Solid();
    void OnHands(FGameplayTag Tag,int32 Count);
    UFUNCTION(Server,Reliable)
    void ServerHold(int32 Tool);
};
