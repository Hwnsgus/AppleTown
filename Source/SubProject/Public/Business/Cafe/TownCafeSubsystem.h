#pragma once

#include "Business/Cafe/TownCafeMenu.h"
#include "Subsystems/WorldSubsystem.h"
#include "TownCafeSubsystem.generated.h"

class ATownCafe;
class ATownCharacterBase;
class ATownNPCCharacter;
class UTownInteractionPoint;
struct FAbilityEndedData;

enum class ETownOrderStage : uint8
{
    Coming, Waiting, Pouring, Ready, Unpaid
};

struct FTownOrder
{
    int32 Id=0;
    TWeakObjectPtr<ATownNPCCharacter> Guest;
    TWeakObjectPtr<ATownCharacterBase> Server;
    // The player, when they order instead of working. Such a ticket has no guest and no resident.
    TWeakObjectPtr<ATownCharacterBase> Buyer;
    FName Resident;
    FText Name;
    // Which place at the counter, 0 to 2.
    int32 Seat=0;
    FName Drink;
    ETownOrderStage Stage=ETownOrderStage::Coming;
    FTownMix Made;
    float Fill=0;

    bool IsInPerson() const { return Resident.IsNone(); }
};

enum class ETownCafeResult : uint8
{
    Ok, Closed, Busy, Unfinished, NoOrder, NoStock, PurseFull, Poor
};

// One shift: customers arrive, the worker pours, the cup is handed over, and the pay is settled once per order.
// Leaving early costs nothing. Whatever was not finished is simply dropped.
UCLASS()
class SUBPROJECT_API UTownCafeSubsystem : public UWorldSubsystem
{
    GENERATED_BODY()
public:
    virtual void Deinitialize() override;
    void Open(ATownCafe* Building);
    void Close(ATownCafe* Building);

    ATownCafe* Building() const { return Cafe.Get(); }
    bool IsWorking(ATownCharacterBase* User) const;
    // At the counter, with the shift not started yet.
    bool IsVisiting(ATownCharacterBase* User) const;
    // Starts the shift of somebody who is visiting the counter.
    bool Begin(ATownCharacterBase* User);
    // Serving and dropping change this list. Copy it before doing either in a loop.
    TConstArrayView<FTownOrder> Orders() const { return Tickets; }

    ATownCharacterBase* Staff() const { return Worker.Get(); }
    // The player in front of a counter a resident works at.
    bool IsOrdering(ATownCharacterBase* User) const;
    // One drink at a time. Paid once, when it is handed over. Walking away costs nothing.
    ETownCafeResult Buy(ATownCharacterBase* User,FName Drink);
    const FTownOrder* OrderOf(const ATownCharacterBase* User) const;
    const FTownOrder* Find(int32 Order) const;
    int32 CupsLeft() const;
    int32 ShiftCups() const { return Cups; }
    int32 ShiftPay() const { return Earned; }
    // The customer whose words are shown last, and those words.
    FText Speaker() const { return SpeakerName; }
    FText Words() const { return Speech; }
    // Nobody is awake or outside at the moment.
    bool IsQuiet() const;

    ETownCafeResult Brew(ATownCharacterBase* User,int32 Order,const FTownMix& Mix);
    float Fill(const ATownCharacterBase* User) const;
    bool StopPouring(ATownCharacterBase* User);
    ETownCafeResult Serve(ATownCharacterBase* User,int32 Order);

    // Puts a customer at the counter at once. Used by automation and the gallery.
    int32 Seat(ATownNPCCharacter& Resident,FName Drink);

private:
    TWeakObjectPtr<ATownCafe> Cafe;
    TWeakObjectPtr<ATownCharacterBase> Worker;
    TArray<FTownOrder> Tickets;
    TMap<FName,double> Thirsty;
    FDelegateHandle PourEnded;
    FTimerHandle Watch;
    FRandomStream Random;
    int32 LastOrder=0;
    int32 Cups=0;
    int32 Earned=0;
    double NextInvite=0;
    FText SpeakerName;
    FText Speech;

    FTownOrder* Edit(int32 Order);
    double Now() const;
    void Look();
    bool Invite();
    bool CanCome(const ATownNPCCharacter& Resident) const;
    int32 FreeSeat() const;
    FName Choose(const ATownNPCCharacter& Resident);
    void Arrive(FTownOrder& Order);
    void Say(const FTownOrder& Order,FName Topic);
    void Drop(int32 Order,float Rest);
    ETownCafeResult Settle(FTownOrder& Order);
    ETownCafeResult Sell(const FTownOrder& Order);
    void CloseDesk();
    void OnPourEnded(const FAbilityEndedData& Data);

    UFUNCTION()
    void OnLeft(AActor* User,UTownInteractionPoint* Point,FGuid Id,bool bCompleted);
};
