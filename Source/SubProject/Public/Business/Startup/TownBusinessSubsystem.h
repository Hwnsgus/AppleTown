#pragma once

#include "Subsystems/WorldSubsystem.h"
#include "TownBusinessSubsystem.generated.h"

class ATownCharacterBase;
class ATownCounter;
class ATownDoor;
class ATownNPCCharacter;
struct FAbilityEndedData;

enum class ETownBusinessResult : uint8
{
    Ok, NotHere, NotFounded, Open, Closed, BadPlan, BagFull, Busy, NoOrder, NoStock, PurseFull, Poor, Asked
};

enum class ETownSaleStage : uint8
{
    Coming, Waiting, Serving, Leaving
};

// What a guest's computer shows of the host's shop.
USTRUCT()
struct FTownStoreView
{
    GENERATED_BODY()
    UPROPERTY()
    FName Trade;
    UPROPERTY()
    bool bOpen = false;
    UPROPERTY()
    int32 Left = 0;
    UPROPERTY()
    TArray<FName> Menu;
    // In front of each customer.
    UPROPERTY()
    TArray<FName> Goods;
};

struct FTownSale
{
    int32 Id=0;
    TWeakObjectPtr<ATownNPCCharacter> Guest;
    TWeakObjectPtr<ATownCharacterBase> Server;
    FName Resident;
    FText Name;
    int32 Seat=0;
    FName Good;
    ETownSaleStage Stage=ETownSaleStage::Coming;
    double Since=0;
};

// What came out of the till when the shop closed.
struct FTownSettlement
{
    int32 Sold=0;
    int32 Sales=0;
    int32 Cost=0;
    int32 Wages=0;
    int32 Income=0;
    // The purse had no room. The coins stay in the till.
    bool bKept=false;
};

// The player's own shop in the hall: founding it, opening and closing, customers, staff on duty and the settlement.
// Nothing here is compulsory. A shop without sales costs nothing, and wages never exceed the till.
UCLASS()
class SUBPROJECT_API UTownBusinessSubsystem : public UWorldSubsystem
{
    GENERATED_BODY()
public:
    // The door address of the hall. Written to saves as a room address.
    static const FName Hall;

    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    virtual void Deinitialize() override;

    // Inside the hall and free to act.
    bool IsAtShop(const ATownCharacterBase* User) const;
    // Starts a business, or changes the kind and name of a closed one, wherever the player signs for it.
    // Furniture under the counter returns to the bag.
    ETownBusinessResult Found(ATownCharacterBase* User,FName Trade,const FString& Name);
    // Shows a business that already exists, for example after loading a save.
    void Adopt(ATownCharacterBase* User);
    // The name over the door, or nothing while the hall is empty.
    FText Sign() const;
    // On a guest's computer: the host's shop, to look at only.
    void Show(const FText& Name);
    FTownStoreView View() const;
    void Show(const FTownStoreView& View);
    const FTownStoreView& Seen() const { return Window; }
    // A guest at the host's counter. They pay first and enjoy it on the spot.
    bool IsBrowsing(ATownCharacterBase* User) const;
    ETownBusinessResult Buy(ATownCharacterBase* User,FName Good);

    ETownBusinessResult Open(ATownCharacterBase* User);
    ETownBusinessResult Close(ATownCharacterBase* User);
    // Coins left in the till from an earlier visit.
    ETownBusinessResult Collect(ATownCharacterBase* User);
    ETownBusinessResult Serve(ATownCharacterBase* User,int32 Sale);

    bool IsTrading() const { return bOpen; }
    bool IsOwner(const ATownCharacterBase* User) const { return User && User==Owner.Get(); }
    TConstArrayView<FTownSale> Sales() const { return Tickets; }
    const FTownSale* Find(int32 Sale) const;
    int32 StockLeft() const;
    bool IsOnDuty(FName Resident) const { return Duty.Contains(Resident); }
    int32 OnDuty() const { return Duty.Num(); }
    bool IsQuiet() const;
    FText Speaker() const { return SpeakerName; }
    FText Words() const { return Speech; }
    const FTownSettlement& Last() const { return Settlement; }
    ATownCounter* Counter() const { return Stand.Get(); }

    // Brings a customer in at once. Used by automation and the gallery.
    int32 Seat(ATownNPCCharacter& Resident,FName Good);

private:
    TWeakObjectPtr<ATownCharacterBase> Owner;
    TWeakObjectPtr<ATownCounter> Stand;
    bool bOpen=false;
    TArray<FTownSale> Tickets;
    // Residents at work right now, and everybody who worked on the current day.
    TArray<FName> Duty;
    TSet<FName> Worked;
    TMap<TWeakObjectPtr<ATownCharacterBase>,FDelegateHandle> Hands;
    TMap<FName,double> Resting;
    FTownSettlement Settlement;
    FTimerHandle Watch;
    FRandomStream Random;
    int32 LastSale=0;
    int32 Today=0;
    double NextInvite=0;
    FText SpeakerName;
    FText Speech;

    // The host's shop, on a guest's computer.
    FText Shown;
    FTownStoreView Window;
    TArray<FName> OnCounter;

    double Now() const;
    // Somebody is in the hall and sees who is there.
    bool IsVisible() const;
    // The player is there, and business goes at their pace.
    bool IsWatched() const;
    ATownDoor* Front() const;
    ATownNPCCharacter* Person(FName Resident) const;
    FTownSale* Edit(int32 Sale);
    void Build();
    void Look();
    void Attend();
    void Place(ATownNPCCharacter& Resident,int32 Side);
    void PlaceGuest(FTownSale& Sale);
    void Employ(ATownCharacterBase& Worker);
    void Dismiss(ATownCharacterBase& Worker);
    void SendHome(ATownNPCCharacter& Resident);
    bool CanCome(const ATownNPCCharacter& Resident) const;
    int32 FreeSeat() const;
    FName Choose(const ATownNPCCharacter& Resident);
    bool Invite();
    void Admit(FTownSale& Sale);
    void Drop(int32 Sale,float Rest);
    void Say(const FTownSale& Sale,FName Topic);
    void PayWages();
    void Finish();
    void ShowGood(int32 Seat,FName Good);
    FName TradeHere() const;
    void OpenDesk(FSubsystemCollectionBase& Collection);
    void OnServed(const FAbilityEndedData& Data);
    void OnOccupied(FName Address);
    void OnEmptied(FName Address);
};
