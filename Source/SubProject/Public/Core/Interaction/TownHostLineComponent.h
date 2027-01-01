#pragma once

#include "Components/ActorComponent.h"
#include "Core/Interaction/TownInteractionPoint.h"
#include "Core/Inventory/TownItems.h"
#include "Core/Trade/TownDealSubsystem.h"
#include "GameplayTagContainer.h"
#include "TownHostLineComponent.generated.h"

class ATownCharacterBase;
class UTownInteractionPoint;

// Names a point on both computers. Each computer lays out the water and builds the rooms itself, so for a point there its place is sent instead.
USTRUCT()
struct FTownPointNote
{
    GENERATED_BODY()
    UPROPERTY()
    TObjectPtr<UTownInteractionPoint> Point;
    UPROPERTY()
    FVector Place = FVector::ZeroVector;
    UPROPERTY()
    ETownAction Action = ETownAction::Use;
    UPROPERTY()
    bool bByPlace = false;
    // The guest knows whoever lives behind this door well enough to come in any time.
    UPROPERTY()
    bool bWelcome = false;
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
    // The number of the last message from the guest that this already takes into account.
    UPROPERTY()
    int32 Heard = 0;
};

// The connection between one guest and the host. It only carries messages.
// UTownGuestSubsystem and, for purchases, UTownDealSubsystem read them on both sides.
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
    void ServerAdvance(FTownPointNote Point,bool bNamed,int32 Number);
    UFUNCTION(Server,Reliable)
    void ServerStop(int32 Number);
    // Sent right after a tool was swung.
    UFUNCTION(Server,Reliable)
    void ServerSwung(int32 Number);
    // There was no room after all.
    UFUNCTION(Server,Reliable)
    void ServerRefuse(int32 Number);
    UFUNCTION(Server,Reliable)
    void ServerBuy(FTownDeal Deal);
    // The answer to a bill.
    UFUNCTION(Server,Reliable)
    void ServerPaid(int32 Number,bool bPaid);

    // To the guest.
    UFUNCTION(Client,Reliable)
    void ClientReceive(int32 Number,FName Item,int32 Quantity);
    UFUNCTION(Client,Reliable)
    void ClientBill(const FTownDeal& Deal);
    UFUNCTION(Client,Reliable)
    void ClientDecline(int32 Number,uint8 Reason);
    UFUNCTION(Client,Reliable)
    void ClientSettled(int32 Number);
    UFUNCTION(Client,Reliable)
    void ClientTell(const FText& Message,FName Cue,FName Item);
    UFUNCTION(Client,Unreliable)
    void ClientHear(FName Cue,float Pitch,float Gain);
    // These three belong to what the guest is doing. Heard is the last message the host had read by then.
    UFUNCTION(Client,Reliable)
    void ClientFace(float Yaw,int32 Heard);
    UFUNCTION(Client,Reliable)
    void ClientTellDoing(const FText& Message,FName Cue,FName Item,int32 Heard);
    UFUNCTION(Client,Unreliable)
    void ClientHearDoing(FName Cue,int32 Heard);

private:
    UPROPERTY(ReplicatedUsing=OnRep_Action)
    FTownActionNote Action;
    UFUNCTION()
    void OnRep_Action();
    bool IsPast(int32 Heard) const;
    class UTownGuestSubsystem* Desk() const;
    UTownDealSubsystem* Deals() const;
};
