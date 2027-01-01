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

    // While the host closes the island, guests finish what they have and start nothing new.
    void SetClosing(bool bNow);
    bool IsClosing() const { return bClosing; }
    // The same for one guest who is being sent home.
    void SetLeaving(const ATownCharacterBase& Guest);
    // Deliveries not confirmed yet, by one guest or by all of them.
    int32 Underway(const ATownCharacterBase* Guest=nullptr) const;

    // Called by the connection of each player.
    void Join(UTownHostLineComponent& Line);
    void Leave(UTownHostLineComponent& Line,EEndPlayReason::Type Reason);

    // On the host's computer.
    FTownActionNote Describe(const UTownHostLineComponent& Line) const;
    // The number of the last message from a guest.
    int32 HeardFrom(const ATownCharacterBase& Guest) const;
    void OnBag(UTownHostLineComponent& Line,const TArray<FTownStack>& Slots,int32 Received);
    void OnAdvance(UTownHostLineComponent& Line,const FTownPointNote& Point,bool bNamed,int32 Number);
    void OnStop(UTownHostLineComponent& Line,int32 Number);
    void OnHeard(UTownHostLineComponent& Line,int32 Number);
    void OnRefused(UTownHostLineComponent& Line,int32 Number);

    // On the guest's computer.
    void OnAction(ATownCharacterBase& Guest,const FTownActionNote& Action);
    void OnDelivery(UTownHostLineComponent& Line,int32 Number,FName Item,int32 Quantity);

private:
    // A guest who confirms nothing gets nothing more.
    static constexpr int32 MaxParcels = 32;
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
        // The last message from this guest.
        int32 Heard=0;
        TArray<FTownStack> Known;
        bool bCopying=false;
        bool bLeaving=false;
    };
    TArray<TSharedRef<FGuest>> Guests;
    bool bClosing=false;
    TSharedPtr<FGuest> Find(const UTownHostLineComponent& Line) const;
    void Finish(ATownCharacterBase& Guest) const;
    void Gained(FName Item,TWeakPtr<FGuest> Whose);
    UFUNCTION()
    void ShowBags();
    void Ask(ATownCharacterBase* Guest,UTownInteractionPoint* Point,int32 Number);
    void Stop(ATownCharacterBase* Guest,int32 Number);
    void Swung(ATownCharacterBase* Guest,int32 Number);
    bool IsHeld(const ATownCharacterBase* Guest) const;
    TSharedPtr<FGuest> Find(const ATownCharacterBase* User) const;
    // Out of the host's copy of the bag and back onto the ground.
    void Return(FGuest& Guest,int32 Index);
};
