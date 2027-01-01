#pragma once

#include "Components/ActorComponent.h"
#include "Core/Inventory/TownItems.h"
#include "GameplayTagContainer.h"
#include "TownHostLineComponent.generated.h"

class ATownCharacterBase;
class UTownInteractionPoint;

// Names a point on both computers. The water is laid out by each computer itself, so a place at the water is sent instead.
USTRUCT()
struct FTownPointNote
{
    GENERATED_BODY()
    UPROPERTY()
    TObjectPtr<UTownInteractionPoint> Point;
    UPROPERTY()
    FVector Water = FVector::ZeroVector;
    UPROPERTY()
    bool bWater = false;
};

// What a guest is in the middle of, as the host sees it.
USTRUCT()
struct FTownActionNote
{
    GENERATED_BODY()
    UPROPERTY()
    FGuid Id;
    UPROPERTY()
    FTownPointNote At;
    UPROPERTY()
    FGameplayTag State;
    UPROPERTY()
    bool bBite = false;
};

// The connection between one guest and the host. It only carries messages. UTownGuestSubsystem reads them on both sides.
UCLASS()
class SUBPROJECT_API UTownHostLineComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    UTownHostLineComponent();
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    virtual void PreReplication(IRepChangedPropertyTracker& Tracker) override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
    ATownCharacterBase* User() const;

    // To the host. Received counts the deliveries that are already in this bag.
    UFUNCTION(Server,Reliable)
    void ServerShowBag(const TArray<FTownStack>& Slots,int32 Received);
    // Use this. Nothing named means whatever comes next in what the guest is already doing.
    UFUNCTION(Server,Reliable)
    void ServerAdvance(FTownPointNote Point,bool bNamed);
    UFUNCTION(Server,Reliable)
    void ServerStop();
    // There was no room after all.
    UFUNCTION(Server,Reliable)
    void ServerRefuse(int32 Number);

    // To the guest.
    UFUNCTION(Client,Reliable)
    void ClientReceive(int32 Number,FName Item,int32 Quantity);
    UFUNCTION(Client,Reliable)
    void ClientTell(const FText& Message,FName Cue,FName Item);
    UFUNCTION(Client,Unreliable)
    void ClientHear(FName Cue,float Pitch,float Gain);
    UFUNCTION(Client,Reliable)
    void ClientFace(float Yaw);

private:
    UPROPERTY(ReplicatedUsing=OnRep_Action)
    FTownActionNote Action;
    UFUNCTION()
    void OnRep_Action();
    class UTownGuestSubsystem* Desk() const;
};
