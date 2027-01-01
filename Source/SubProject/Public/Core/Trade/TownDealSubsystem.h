#pragma once

#include "Subsystems/WorldSubsystem.h"
#include "TownDealSubsystem.generated.h"

class ATownCharacterBase;
class UTownHostLineComponent;

// One thing a guest buys on the host's island, or hands over to it.
USTRUCT()
struct FTownDeal
{
    GENERATED_BODY()
    UPROPERTY()
    int32 Number = 0;
    // Who sells it.
    UPROPERTY()
    FName Desk;
    UPROPERTY()
    int32 Line = 0;
    UPROPERTY()
    FName Item;
    // Where it goes, for a desk that needs to know.
    UPROPERTY()
    FIntVector Spot = FIntVector::ZeroValue;
    // The host fills in the rest.
    UPROPERTY()
    int32 Quantity = 0;
    UPROPERTY()
    int32 Price = 0;
    // Teaches how to make the item instead of handing it over.
    UPROPERTY()
    bool bLesson = false;
    // The seller's own note about what it has put aside.
    UPROPERTY()
    int32 Ticket = 0;
};

enum class ETownDealAnswer : uint8
{
    // Put aside and ready to be paid. Or not for sale. Or it has to be made first, and the seller sends the bill later.
    Ready, No, Later
};

// How one seller takes part. Reasons are the seller's own numbers.
struct FTownDesk
{
    // On the host's computer. Whatever is held gets settled exactly once.
    TFunction<ETownDealAnswer(ATownCharacterBase&,FTownDeal&,uint8&)> Hold;
    TFunction<void(ATownCharacterBase*,const FTownDeal&,bool)> Settle;
    // On the guest's computer: pay and receive in one go, or neither.
    TFunction<bool(ATownCharacterBase&,const FTownDeal&)> Take;
    TFunction<void(ATownCharacterBase&,uint8)> Declined;
    // The guest pays with a thing, not with coins. If they vanish before they answer, the host keeps it:
    // better in both places after a broken connection than in neither.
    bool bKeep = false;
};

// Purchases between a guest and the host. The goods are counted on the host's computer and the coins on the guest's.
// The host puts the goods aside, the guest pays for them, and only then are they sold. Anything else puts them back.
UCLASS()
class SUBPROJECT_API UTownDealSubsystem : public UWorldSubsystem
{
    GENERATED_BODY()
public:
    void Register(FName Desk,FTownDesk Rules) { Desks.Add(Desk,MoveTemp(Rules)); }
    virtual void Deinitialize() override;

    // On the guest's computer, one at a time.
    bool Ask(const ATownCharacterBase& Guest,FTownDeal Deal);
    const FTownDeal* Asking() const { return Wanted.Number ? &Wanted : nullptr; }
    // Paid, and the host may not know yet. Or a thing is being handed over.
    bool IsTelling() const;

    // On the host's computer. The seller of something made to order sends the bill, or gives up.
    void Bill(const ATownCharacterBase& Guest,const FTownDeal& Deal);
    void Decline(const ATownCharacterBase& Guest,int32 Number,uint8 Reason);
    // Bills nobody has answered yet, by one guest or by all of them.
    int32 Underway(const ATownCharacterBase* Guest=nullptr) const;

    // From the connection.
    void Join(UTownHostLineComponent& Line);
    void Leave(UTownHostLineComponent& Line);
    void OnAsked(UTownHostLineComponent& Line,FTownDeal Deal);
    void OnPaid(UTownHostLineComponent& Line,int32 Number,bool bPaid);
    void OnBill(UTownHostLineComponent& Line,const FTownDeal& Deal);
    void OnDeclined(UTownHostLineComponent& Line,int32 Number,uint8 Reason);
    void OnSettled(int32 Number) { Untold.Remove(Number); }

private:
    struct FHeld
    {
        TWeakObjectPtr<UTownHostLineComponent> Line;
        FTownDeal Deal;
    };
    TMap<FName,FTownDesk> Desks;
    TArray<TWeakObjectPtr<UTownHostLineComponent>> Lines;
    TArray<FHeld> Held;
    FTownDeal Wanted;
    TSet<int32> Untold;
    int32 Last = 0;
    UTownHostLineComponent* LineOf(const ATownCharacterBase& Guest) const;
};
