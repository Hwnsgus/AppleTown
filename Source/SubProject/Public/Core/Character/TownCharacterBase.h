#pragma once

#include "AbilitySystemInterface.h"
#include "GameFramework/Character.h"
#include "Core/Character/TownLook.h"
#include "TownCharacterBase.generated.h"

class UGameplayAbility;
class UTownAttributeSet;
class UTownBerthComponent;

UCLASS(Abstract, Blueprintable)
class SUBPROJECT_API ATownCharacterBase : public ACharacter, public IAbilitySystemInterface
{
    GENERATED_BODY()

public:
    ATownCharacterBase(const FObjectInitializer& Initializer=FObjectInitializer::Get());
    virtual void OnConstruction(const FTransform& Transform) override;
    virtual void Tick(float DeltaSeconds) override;
    FVector RodTip() const { return Pose.RodTip(); }
    // Null for residents, who really go where they rest.
    const UTownBerthComponent* GetBerth() const { return Berth; }
    // Over the look of this character. Nothing at all shows the look itself again.
    void Wear(const FTownDress& Dress) { Pose.Wear(*this,Dress); }
    // Just above the head, wherever this person is seen.
    FVector HeadSpot() const;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Appearance")
    TSoftObjectPtr<UTownLook> Look;

    virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;

    // On somebody else's island, seen from either computer. Only what the host shares may be used. See UTownInteractionPoint::IsShared.
    bool IsVisitor() const;
    // The host's copy of somebody who plays on another computer.
    bool IsRemoteGuest() const { return HasAuthority() && IsPlayerControlled() && !IsLocallyControlled(); }

    // A message, a sound and a turn for the person who plays this character, on whichever computer they sit. Residents need none.
    void Tell(const FText& Message,FName Cue,FName Item=NAME_None) const;
    void Hear(FName Cue,float Pitch=1.f,float Gain=1.f) const;
    // The same, and turning around, for what this person is doing right now. Dropped if a guest has given it up meanwhile.
    void TellDoing(const FText& Message,FName Cue,FName Item=NAME_None) const;
    void HearDoing(FName Cue) const;
    void Face(const FVector& Direction);

    // Somebody resting is attached to furniture that guests know only by its tile, so their place is sent instead.
    virtual void GatherCurrentMovement() override;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Bag")
    TObjectPtr<class UTownInventoryComponent> Inventory;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Interaction", meta=(ClampMin="0", Units="cm"))
    float InteractionRange = 200.f;

private:
    UPROPERTY()
    FTownPoseManager Pose;
    UPROPERTY()
    TObjectPtr<class UTownShownStateComponent> ShownState;

protected:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
    virtual void PossessedBy(AController* NewController) override;
    virtual void UnPossessed() override;
    virtual void OnRep_Controller() override;

    // Players only.
    UPROPERTY()
    TObjectPtr<class UTownHostLineComponent> HostLine;
    UPROPERTY()
    TObjectPtr<UTownBerthComponent> Berth;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "GAS")
    TObjectPtr<UAbilitySystemComponent> AbilitySystem;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "GAS")
    TObjectPtr<UTownAttributeSet> Attributes;

    UPROPERTY(EditDefaultsOnly, Category = "GAS")
    TArray<TSubclassOf<UGameplayAbility>> StartupAbilities;
};
