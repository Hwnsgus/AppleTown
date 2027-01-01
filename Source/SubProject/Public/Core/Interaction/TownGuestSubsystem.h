#pragma once

#include "Core/Inventory/TownItems.h"
#include "Subsystems/WorldSubsystem.h"
#include "TownGuestSubsystem.generated.h"

class ATownCharacterBase;
class UTownHostLineComponent;
class UTownInteractionPoint;
struct FTownActionNote;
struct FTownPointNote;

// Puts something back on the ground next to somebody who could not take it.
DECLARE_DELEGATE_TwoParams(FTownPutBack, ATownCharacterBase*, FName);
// Whether somebody has a standing invitation to what lies behind a door, and the host taking a guest's word for it.
DECLARE_DELEGATE_RetVal_TwoParams(bool, FTownIsWelcome, const ATownCharacterBase*, const UTownInteractionPoint*);
DECLARE_DELEGATE_TwoParams(FTownVouch, ATownCharacterBase*, const UTownInteractionPoint*);

// Lets a guest use the host's island. The host decides everything with its copy of the guest's bag.
// What that copy gains is delivered to the guest's own bag exactly once, or goes back to the ground.
UCLASS()
class SUBPROJECT_API UTownGuestSubsystem : public UWorldSubsystem
{
    GENERATED_BODY()
public:
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    virtual void Deinitialize() override;
    FTownPutBack PutBack;
    FTownIsWelcome IsWelcome;
    FTownVouch Vouch;

    // While the host closes the island, deliveries already sent still arrive, so nothing is put back.
    void SetClosing(bool bNow) { bClosing=bNow; }
    // Deliveries the guest has not confirmed.
    int32 Underway(const ATownCharacterBase* Guest) const;

    // Called by the connection of each player.
    void Join(UTownHostLineComponent& Line);
    void Leave(UTownHostLineComponent& Line,EEndPlayReason::Type Reason);

    // On the host's computer.
    FTownActionNote Describe(ATownCharacterBase& Guest) const;
    void OnBag(UTownHostLineComponent& Line,const TArray<FTownStack>& Slots,int32 Received);
    void OnAdvance(ATownCharacterBase& Guest,const FTownPointNote& Point,bool bNamed);
    void OnStop(ATownCharacterBase& Guest);
    void OnRefused(UTownHostLineComponent& Line,int32 Number);

    // On the guest's computer.
    void OnAction(ATownCharacterBase& Guest,const FTownActionNote& Action);
    void OnDelivery(UTownHostLineComponent& Line,int32 Number,FName Item,int32 Quantity);

private:
    struct FParcel
    {
        int32 Number=0;
        FName Item;
        int32 Quantity=0;
    };
    struct FGuest
    {
        TWeakObjectPtr<UTownHostLineComponent> Line;
        // Sent, but not yet confirmed.
        TArray<FParcel> Parcels;
        // The number of the last parcel, sent on one side and received on the other.
        int32 Last=0;
        TArray<FTownStack> Known;
        bool bCopying=false;
    };
    TArray<TSharedRef<FGuest>> Guests;
    bool bClosing=false;
    TSharedPtr<FGuest> Find(const UTownHostLineComponent& Line) const;
    void Gained(FName Item,TWeakPtr<FGuest> Whose);
    UFUNCTION()
    void ShowBags();
    void Ask(ATownCharacterBase* Guest,UTownInteractionPoint* Point);
    void Stop(ATownCharacterBase* Guest);
};
