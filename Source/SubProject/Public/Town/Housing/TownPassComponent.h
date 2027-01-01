#pragma once

#include "Components/ActorComponent.h"
#include "TownPassComponent.generated.h"

class ATownCharacterBase;

// Where somebody is, and the door they are going through.
USTRUCT()
struct FTownPass
{
    GENERATED_BODY()

    // Counts the doors this person has gone through.
    UPROPERTY()
    int32 Trip = 0;

    // The address of the room, or none on the island.
    UPROPERTY()
    FName At;

    UPROPERTY()
    bool bMoving = false;

    UPROPERTY()
    FName To;

    // Where the host has put them at the end of the trip.
    UPROPERTY()
    FVector Place = FVector::ZeroVector;

    UPROPERTY()
    float Yaw = 0.f;
};

// Which room one player is in, as decided by the host. It only carries this. UTownRoomSubsystem reads it on both sides.
UCLASS()
class SUBPROJECT_API UTownPassComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    UTownPassComponent();
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

    const FTownPass& Get() const { return Pass; }
    void Set(const FTownPass& Next);
    ATownCharacterBase* User() const;

    // From the guest: the screen is dark and the room stands, or it could not be built.
    UFUNCTION(Server,Reliable)
    void ServerReady(int32 Trip,bool bBuilt);

private:
    UPROPERTY(ReplicatedUsing=OnRep_Pass)
    FTownPass Pass;
    UFUNCTION()
    void OnRep_Pass();
};
