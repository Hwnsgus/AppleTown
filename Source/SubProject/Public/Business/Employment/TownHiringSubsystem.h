#pragma once

#include "Subsystems/WorldSubsystem.h"
#include "TownHiringSubsystem.generated.h"

class ATownCharacterBase;
class ATownNPCCharacter;

struct FTownTerms
{
    // 0 to 100.
    int32 Closeness=0;
    int32 Fee=0;
    int32 Wage=0;
    // "What are friends for?" No fee, and only a token wage.
    bool bFriend=false;
};

enum class ETownHiringResult : uint8
{
    Ok, NotHere, Trading, Full, Away, Poor, NoTalk
};

enum class ETownTalk : uint8
{
    None,
    // An offer lies on the table.
    Offer,
    // Somebody who already works here, with nothing better to offer.
    Chat,
    // Agreed, postponed or ended. Only goodbye is left.
    Done
};

// One conversation about a contract: friendship decides the terms, personality decides the words.
UCLASS()
class SUBPROJECT_API UTownHiringSubsystem : public UWorldSubsystem
{
    GENERATED_BODY()
public:
    // From this closeness on, a resident offers help as a friend.
    static constexpr int32 FriendFrom = 80;
    static FTownTerms Terms(int32 Closeness);
    // Somebody already hired pays no second fee and never gets worse terms.
    FTownTerms TermsFor(const ATownCharacterBase* User,FName Resident) const;
    // Hired earlier, and friendship would make the contract cheaper by now.
    bool CanImprove(const ATownCharacterBase* User,FName Resident) const;

    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    virtual void Deinitialize() override;

    // Asks a resident into the shop.
    ETownHiringResult Meet(ATownCharacterBase* User,FName Resident);
    ETownHiringResult Accept(ATownCharacterBase* User);
    // Nothing is lost by thinking it over.
    void Postpone(ATownCharacterBase* User);
    ETownHiringResult EndContract(ATownCharacterBase* User);
    void Leave(ATownCharacterBase* User);

    ETownTalk Stage(const ATownCharacterBase* User) const { return User && User==Boss.Get() ? Talk : ETownTalk::None; }
    ATownNPCCharacter* Guest() const { return Visitor.Get(); }
    const FTownTerms& Offer() const { return Current; }
    FText Words() const { return Speech; }

private:
    TWeakObjectPtr<ATownCharacterBase> Boss;
    TWeakObjectPtr<ATownNPCCharacter> Visitor;
    ETownTalk Talk=ETownTalk::None;
    FTownTerms Current;
    FText Speech;
    void Say(FName Topic);
    void Clear();
};
