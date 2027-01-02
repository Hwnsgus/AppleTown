#pragma once

#include "Components/ActorComponent.h"
#include "Player/Customization/TownStyle.h"
#include "TownStyleComponent.generated.h"

// The look this player is seen in. It carries the look to every computer and puts it on. UTownStyleSubsystem decides which one.
UCLASS()
class SUBPROJECT_API UTownStyleComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    UTownStyleComponent();
    virtual void BeginPlay() override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

    const FTownStyle& Get() const { return Shown; }
    // From the host's computer it reaches everybody, otherwise only this screen.
    void Show(const FTownStyle& Style);

private:
    // Players see themselves as they have chosen, without waiting for the host.
    UPROPERTY(ReplicatedUsing=OnRep_Shown)
    FTownStyle Shown;
    UFUNCTION()
    void OnRep_Shown();
};
