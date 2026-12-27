#pragma once

#include "Subsystems/WorldSubsystem.h"
#include "TownMuseumSubsystem.generated.h"

class ATownCharacterBase;
class ATownExhibit;

enum class ETownDonation : uint8
{
    Ok, NotCollectible, Already, Missing
};

// The village collection: which finds were donated, the gift itself and the stands that show it.
// Items keep the same ID in the bag, in this record and on the stand.
UCLASS()
class SUBPROJECT_API UTownMuseumSubsystem : public UWorldSubsystem
{
    GENERATED_BODY()
public:
    // The door address of the museum.
    static const FName Hall;
    FSimpleMulticastDelegate OnChanged;

    // Everything the museum would like, in catalog order.
    static TArray<FName> Wanted();
    bool Has(FName Item) const { return Donated.Contains(Item); }
    int32 Count() const { return Donated.Num(); }

    ETownDonation Check(const ATownCharacterBase* User,FName Item) const;
    // Gives one away for good.
    ETownDonation Donate(ATownCharacterBase* User,FName Item);

    void Join(ATownExhibit* Stand);
    void Leave(ATownExhibit* Stand);

    TArray<FName> Snapshot() const { return Donated.Array(); }
    static bool IsValidSnapshot(const TArray<FName>& Saved);
    bool Restore(const TArray<FName>& Saved);

private:
    TSet<FName> Donated;
    TSet<TWeakObjectPtr<ATownExhibit>> Stands;
    void Arrange();
};
