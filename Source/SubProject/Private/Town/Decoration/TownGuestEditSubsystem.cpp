#include "Town/Decoration/TownGuestEditSubsystem.h"
#include "Core/Character/TownCharacterBase.h"
#include "Core/Interaction/TownInteractionSubsystem.h"
#include "Core/Inventory/TownInventoryComponent.h"
#include "Core/Trade/TownDealSubsystem.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Town/Decoration/TownDecorationSubsystem.h"
#include "Town/Harvest/TownHarvestSubsystem.h"

#define LOCTEXT_NAMESPACE "TownGuestEdit"

namespace
{
const FName FurnishDesk(TEXT("Furnish"));
const FName GroundDesk(TEXT("Ground"));

// Whichever stack of it is there, the named one first.
bool HandOverPiece(ATownCharacterBase& Guest,const FTownDeal& Deal)
{
    auto* Bag=Guest.Inventory.Get();
    const int32 Slot=Bag->GetSlot(Deal.Line).Item==Deal.Item ? Deal.Line : Bag->FindSlot(Deal.Item);
    return Slot!=INDEX_NONE && Bag->RemoveAt(Slot);
}
}

void UTownGuestEditSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
    auto* Deals=Collection.InitializeDependency<UTownDealSubsystem>();
    FTownDesk Desk;
    Desk.bKeep=true;
    Desk.Hold=[this](ATownCharacterBase& Guest,FTownDeal& Deal,uint8& Reason)
    {
        FName Address;
        const FTownFurnishing Piece{Deal.Item,FIntPoint(Deal.Spot.X,Deal.Spot.Y),uint8(Deal.Spot.Z&3)};
        const auto Result=UTownEditPassComponent::Allows(&Guest) ?
            GetWorld()->GetSubsystem<UTownDecorationSubsystem>()->PlaceFor(Guest,Piece,Address) : ETownEditResult::NotAllowed;
        Reason=uint8(Result);
        if (Result!=ETownEditResult::Ok) return ETownDealAnswer::No;
        Deal.Quantity=1;
        Deal.Ticket=++LastTicket;
        Held.Add(Deal.Ticket,{Address,Piece.Cell});
        return ETownDealAnswer::Ready;
    };
    Desk.Settle=[this](ATownCharacterBase*,const FTownDeal& Deal,bool bPaid)
    {
        TPair<FName,FIntPoint> Spot;
        if (Held.RemoveAndCopyValue(Deal.Ticket,Spot)) GetWorld()->GetSubsystem<UTownDecorationSubsystem>()->Settle(Spot.Key,Spot.Value,bPaid);
    };
    Desk.Take=[this](ATownCharacterBase& Guest,const FTownDeal& Deal)
    {
        const bool bGiven=HandOverPiece(Guest,Deal);
        OnPlaced.Broadcast(bGiven ? ETownEditResult::Ok : ETownEditResult::Missing,Deal.Item);
        return bGiven;
    };
    Desk.Declined=[this](ATownCharacterBase&,uint8 Reason)
    {
        // The host is closing, or still busy with the last piece.
        OnPlaced.Broadcast(Reason ? ETownEditResult(Reason) : ETownEditResult::Unavailable,NAME_None);
    };
    Deals->Register(FurnishDesk,Desk);

    Desk.Hold=[](ATownCharacterBase& Guest,FTownDeal& Deal,uint8& Reason)
    {
        Reason=uint8(UTownEditPassComponent::Allows(&Guest) ? ETownEditResult::Missing : ETownEditResult::NotAllowed);
        Deal.Quantity=1;
        // Where it ends up if they vanish before it has landed.
        Deal.Spot=FIntVector(Guest.GetActorLocation()-FVector(0,0,Guest.GetCapsuleComponent()->GetScaledCapsuleHalfHeight()-12));
        return UTownEditPassComponent::Allows(&Guest) && TownItems::IsPickup(Deal.Item) && Guest.Inventory->Count(Deal.Item)>0 ?
            ETownDealAnswer::Ready : ETownDealAnswer::No;
    };
    // It appears once it has left their bag.
    Desk.Settle=[this](ATownCharacterBase* Guest,const FTownDeal& Deal,bool bPaid)
    {
        auto* Yard=GetWorld()->GetSubsystem<UTownHarvestSubsystem>();
        // Without them, where they stood.
        if (bPaid && Guest) Yard->LayDown(*Guest,Deal.Item);
        else if (bPaid) Yard->SpawnItem(Deal.Item,FVector(Deal.Spot),FVector(Deal.Spot));
    };
    Desk.Take=[](ATownCharacterBase& Guest,const FTownDeal& Deal){ return HandOverPiece(Guest,Deal); };
    Desk.Declined=[](ATownCharacterBase& Guest,uint8 Reason)
    {
        Guest.Tell(TownDecoration::Explain(Reason ? ETownEditResult(Reason) : ETownEditResult::Unavailable),TEXT("Full"));
    };
    Deals->Register(GroundDesk,Desk);
}

void UTownGuestEditSubsystem::Deinitialize()
{
    OnEdited.Clear();
    OnPlaced.Clear();
    Held.Reset();
    Super::Deinitialize();
}

// ---- The guest's side

ETownEditResult UTownGuestEditSubsystem::Place(const ATownCharacterBase& Guest,const FTownFurnishing& Piece)
{
    using E=ETownEditResult;
    if (!UTownEditPassComponent::Allows(&Guest)) return E::NotAllowed;
    const int32 Slot=Guest.Inventory->FindSlot(Piece.Item);
    if (Slot==INDEX_NONE) return E::Missing;
    if (const auto Result=GetWorld()->GetSubsystem<UTownDecorationSubsystem>()->CanPlace(Piece); Result!=E::Ok) return Result;
    FTownDeal Deal;
    Deal.Desk=FurnishDesk;
    Deal.Line=Slot;
    Deal.Item=Piece.Item;
    Deal.Spot={Piece.Cell.X,Piece.Cell.Y,Piece.Turns};
    // The last piece is still on its way. The next click will do.
    GetWorld()->GetSubsystem<UTownDealSubsystem>()->Ask(Guest,Deal);
    return E::Asked;
}

ETownEditResult UTownGuestEditSubsystem::Ask(const ATownCharacterBase& Guest,ETownEdit What,FIntPoint Cell,ETownPath Path) const
{
    auto* Pass=Guest.FindComponentByClass<UTownEditPassComponent>();
    if (!Pass || !UTownEditPassComponent::Allows(&Guest)) return ETownEditResult::NotAllowed;
    Pass->ServerEdit(uint8(What),Cell,uint8(Path));
    return ETownEditResult::Asked;
}

bool UTownGuestEditSubsystem::PutDown(const ATownCharacterBase& Guest,int32 Slot)
{
    FTownDeal Deal;
    Deal.Desk=GroundDesk;
    Deal.Line=Slot;
    Deal.Item=Guest.Inventory->GetSlot(Slot).Item;
    return TownItems::IsPickup(Deal.Item) && UTownEditPassComponent::Allows(&Guest) && GetWorld()->GetSubsystem<UTownDealSubsystem>()->Ask(Guest,Deal);
}

void UTownGuestEditSubsystem::OnAllowed(ATownCharacterBase& Guest,bool bNow)
{
    Guest.Tell(bNow ? LOCTEXT("Allowed","친구가 섬을 함께 꾸며도 된다고 했어요!") : LOCTEXT("Ended","편집 권한이 꺼졌어요."),bNow ? TEXT("Chat") : TEXT("Full"));
}

// ---- The host's side

ATownCharacterBase* UTownGuestEditSubsystem::Host() const
{
    const auto* PC=GetWorld()->GetFirstPlayerController();
    return PC && PC->IsLocalController() ? PC->GetPawn<ATownCharacterBase>() : nullptr;
}

void UTownGuestEditSubsystem::GiveBack(FName Item)
{
    auto* Home=Host();
    if (!Home || !GetWorld()->GetSubsystem<UTownDecorationSubsystem>()->GiveBack(*Home,Item))
        UE_LOG(LogTemp,Error,TEXT("%s could not be given back"),*Item.ToString());
}

void UTownGuestEditSubsystem::OnAsked(UTownEditPassComponent& Pass,ETownEdit What,FIntPoint Cell,ETownPath Path)
{
    using E=ETownEditResult;
    auto* Guest=Pass.User();
    auto* Home=Host();
    if (!Guest || !Guest->IsRemoteGuest() || !Home) return;
    const auto* Actions=GetWorld()->GetSubsystem<UTownInteractionSubsystem>();
    auto* Layout=GetWorld()->GetSubsystem<UTownDecorationSubsystem>();
    FName Item;
    bool bOwn=false;
    E Result=E::Unavailable;
    if (!Pass.IsAllowed()) Result=E::NotAllowed;
    else if (Actions->IsHeld.IsBound() && Actions->IsHeld.Execute(Guest)) Result=E::Unavailable;
    else if (What==ETownEdit::Take) Result=Layout->TakeFor(*Guest,*Home,Cell,Item,bOwn);
    else if (What==ETownEdit::Rotate) Result=Layout->RotateFor(*Guest,Cell);
    else if (What==ETownEdit::Paint && Path<=ETownPath::Deck) Result=Layout->PaintFor(*Guest,Cell,Path);
    // A stroke of the brush asks for many tiles. They appear by themselves.
    if (What!=ETownEdit::Paint || Result!=E::Ok) Pass.ClientEdited(uint8(What),uint8(Result),Item,bOwn);
}

#undef LOCTEXT_NAMESPACE
