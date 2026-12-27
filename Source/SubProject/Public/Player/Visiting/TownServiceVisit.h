#pragma once

#include "Subsystems/LocalPlayerSubsystem.h"
#include "TownServiceVisit.generated.h"

class ATownCharacterBase;
class ATownServiceNPC;

enum class ETownServicePage : uint8
{
    Closed, Menu, Trade, Name, Confirm, Done, Loan, Museum
};

// How far this player has come in a talk with a service NPC, and what is chosen but not yet agreed.
// The NPC's manager carries out every request.
UCLASS()
class SUBPROJECT_API UTownServiceVisit : public ULocalPlayerSubsystem
{
    GENERATED_BODY()
public:
    static constexpr int32 Sums[]={100,500,1000,5000};

    virtual void Initialize(FSubsystemCollectionBase& Collection) override;

    ATownCharacterBase* User() const;
    // Whoever this player is talking to, if they have a job to offer.
    ATownServiceNPC* Host() const;
    // Starts over by itself with every new talk.
    ETownServicePage Page();
    bool IsOpen() { return Page()!=ETownServicePage::Closed; }

    const FText& Words() const { return Speech; }
    FName Trade() const { return PickedTrade; }
    const FString& Name() const { return PickedName; }
    int32 Sum() const { return PickedSum; }
    // The part of the museum on show in the donation panel.
    FName Section() const { return PickedSection; }
    void Click(FName Button);

private:
    ETownServicePage Current=ETownServicePage::Closed;
    FGuid Talk;
    FText Speech;
    FName PickedTrade;
    FString PickedName;
    int32 PickedSum=0;
    FName PickedSection;

    void Turn(ETownServicePage Next,FName Topic);
    void Submit();
    void Leave();
};
