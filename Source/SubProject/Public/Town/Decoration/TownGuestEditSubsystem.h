#pragma once

#include "Subsystems/WorldSubsystem.h"
#include "Town/Decoration/TownDecorationTypes.h"
#include "Town/Decoration/TownEditPassComponent.h"
#include "TownGuestEditSubsystem.generated.h"

// What became of something a guest asked for. Own says that a lifted piece came back to their own bag.
DECLARE_MULTICAST_DELEGATE_FourParams(FTownGuestEdited,ETownEdit,ETownEditResult,FName,bool);
DECLARE_MULTICAST_DELEGATE_TwoParams(FTownGuestPlaced,ETownEditResult,FName);

// Lets a guest with permission decorate the host's island. The host's computer checks and changes everything.
// What a guest puts down comes out of their own bag, through UTownDealSubsystem, so it is never in two places or in none.
UCLASS()
class SUBPROJECT_API UTownGuestEditSubsystem : public UWorldSubsystem
{
    GENERATED_BODY()
public:
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    virtual void Deinitialize() override;

    // On the guest's computer. Asked means that the answer comes through the delegates below.
    ETownEditResult Place(const ATownCharacterBase& Guest,const FTownFurnishing& Piece);
    ETownEditResult Take(const ATownCharacterBase& Guest,FIntPoint Cell) { return Ask(Guest,ETownEdit::Take,Cell); }
    ETownEditResult Rotate(const ATownCharacterBase& Guest,FIntPoint Cell) { return Ask(Guest,ETownEdit::Rotate,Cell); }
    ETownEditResult Paint(const ATownCharacterBase& Guest,FIntPoint Cell,ETownPath Path) { return Ask(Guest,ETownEdit::Paint,Cell,Path); }
    // Something small from the bag onto the ground.
    bool PutDown(const ATownCharacterBase& Guest,int32 Slot);
    FTownGuestEdited OnEdited;
    FTownGuestPlaced OnPlaced;

    // A piece that a guest could not take after all goes to the host.
    void GiveBack(FName Item);

    // From the connection.
    void OnAllowed(ATownCharacterBase& Guest,bool bNow);
    void OnAsked(UTownEditPassComponent& Pass,ETownEdit What,FIntPoint Cell,ETownPath Path);

private:
    // Held pieces by ticket: the room and the cell.
    TMap<int32,TPair<FName,FIntPoint>> Held;
    int32 LastTicket = 0;
    ETownEditResult Ask(const ATownCharacterBase& Guest,ETownEdit What,FIntPoint Cell,ETownPath Path=ETownPath::Grass) const;
    ATownCharacterBase* Host() const;
};
