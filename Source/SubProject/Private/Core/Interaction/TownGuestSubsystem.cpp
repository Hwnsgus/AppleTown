#include "Core/Interaction/TownGuestSubsystem.h"
#include "Core/Character/TownCharacterBase.h"
#include "Core/Interaction/TownHostLineComponent.h"
#include "Core/Interaction/TownInteractionPoint.h"
#include "Core/Interaction/TownInteractionSubsystem.h"
#include "Core/Inventory/TownInventoryComponent.h"
#include "Engine/Level.h"
#include "Engine/World.h"

namespace
{
int32 CountIn(const TArray<FTownStack>& Slots,FName Item)
{
    int32 Total=0;
    for (const auto& Slot : Slots) if (Slot.Item==Item) Total+=Slot.Quantity;
    return Total;
}

FTownPointNote Note(UTownInteractionPoint* Point)
{
    FTownPointNote Result;
    if (!Point) return Result;
    Result.Action=Point->Action;
    // Furniture, and everything in a streamed room, has another name on every computer.
    const auto* Owner=Point->GetOwner();
    // A shopkeeper who was loaded with the room too, even though characters are replicated.
    const bool bRoom=!Owner->GetLevel()->IsPersistentLevel() && Owner->IsNetStartupActor();
    Result.bByPlace=Point->Action==ETownAction::Fish || bRoom || (!Owner->GetIsReplicated() &&
        !(Owner->GetLevel()->IsPersistentLevel() && Owner->IsNameStableForNetworking()));
    if (Result.bByPlace) Result.Place=Point->GetComponentLocation();
    else Result.Point=Point;
    return Result;
}

UTownInteractionPoint* Read(const UTownInteractionSubsystem& Actions,const FTownPointNote& Note)
{
    return Note.bByPlace ? Actions.PointAt(Note.Action,Note.Place) : Note.Point.Get();
}
}

void UTownGuestSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
    auto* Actions=Collection.InitializeDependency<UTownInteractionSubsystem>();
    Actions->AskHost.BindUObject(this,&ThisClass::Ask);
    Actions->StopHost.BindUObject(this,&ThisClass::Stop);
    Actions->SwungHost.BindUObject(this,&ThisClass::Swung);
    Actions->IsHeld.BindUObject(this,&ThisClass::IsHeld);
}

void UTownGuestSubsystem::Deinitialize()
{
    if (auto* Actions=GetWorld()->GetSubsystem<UTownInteractionSubsystem>())
    {
        Actions->AskHost.Unbind();
        Actions->StopHost.Unbind();
        Actions->SwungHost.Unbind();
        Actions->IsHeld.Unbind();
    }
    Guests.Reset();
    Super::Deinitialize();
}

TSharedPtr<UTownGuestSubsystem::FGuest> UTownGuestSubsystem::Find(const UTownHostLineComponent& Line) const
{
    for (const auto& Guest : Guests) if (Guest->Line.Get()==&Line) return Guest;
    return nullptr;
}

TSharedPtr<UTownGuestSubsystem::FGuest> UTownGuestSubsystem::Find(const ATownCharacterBase* User) const
{
    for (const auto& Guest : Guests)
        if (const auto* Line=Guest->Line.Get(); Line && Line->User()==User) return Guest;
    return nullptr;
}

int32 UTownGuestSubsystem::Underway(const ATownCharacterBase* Guest) const
{
    int32 Count=0;
    for (const auto& Known : Guests)
        if (const auto* Line=Known->Line.Get(); Line && (!Guest || Line->User()==Guest)) Count+=Known->Parcels.Num();
    return Count;
}

bool UTownGuestSubsystem::IsHeld(const ATownCharacterBase* Guest) const
{
    const auto Known=Find(Guest);
    return bClosing || (Known && (Known->bLeaving || Known->Parcels.Num()>=MaxParcels));
}

void UTownGuestSubsystem::SetClosing(bool bNow)
{
    bClosing=bNow;
    if (!bNow) return;
    for (const auto& Guest : Guests)
        if (auto* User=Guest->Line.IsValid() ? Guest->Line->User() : nullptr; User && User->IsRemoteGuest()) Finish(*User);
}

void UTownGuestSubsystem::SetLeaving(const ATownCharacterBase& Guest)
{
    const auto Known=Find(&Guest);
    if (!Known) return;
    Known->bLeaving=true;
    Finish(*Known->Line->User());
}

void UTownGuestSubsystem::Finish(ATownCharacterBase& Guest) const
{
    auto* Actions=GetWorld()->GetSubsystem<UTownInteractionSubsystem>();
    Actions->CancelFor(&Guest);
    Actions->StopTool(&Guest);
}

void UTownGuestSubsystem::Join(UTownHostLineComponent& Line)
{
    auto* User=Line.User();
    if (!User || Find(Line)) return;
    const auto Guest=MakeShared<FGuest>();
    Guest->Line=&Line;
    Guest->Known=User->Inventory->Snapshot();
    Guests.Add(Guest);
    if (GetWorld()->GetNetMode()==NM_Client) User->Inventory->OnChanged.AddUniqueDynamic(this,&ThisClass::ShowBags);
    else User->Inventory->OnReceived.AddUObject(this,&ThisClass::Gained,Guest.ToWeakPtr());
}

void UTownGuestSubsystem::Leave(UTownHostLineComponent& Line,EEndPlayReason::Type Reason)
{
    const auto Guest=Find(Line);
    if (!Guest) return;
    Guests.RemoveAll([&](const auto& Known){ return Known==Guest; });
    auto* User=Line.User();
    if (!User) return;
    User->Inventory->OnChanged.RemoveDynamic(this,&ThisClass::ShowBags);
    User->Inventory->OnReceived.RemoveAll(this);
    // A guest who went on their own confirmed everything that had arrived, and the host has waited for that before closing.
    // Whatever is left may be in both places after a broken connection, but never in neither.
    if (Reason!=EEndPlayReason::Destroyed || GetWorld()->bIsTearingDown) return;
    for (const auto& Parcel : Guest->Parcels)
        for (int32 I=0;I<Parcel.Quantity;++I) PutBack.ExecuteIfBound(User,Parcel.Item);
}

// Guest: the host must know this bag before it decides anything.
void UTownGuestSubsystem::ShowBags()
{
    for (const auto& Guest : Guests)
        if (auto* Line=Guest->Line.Get(); Line && Line->User()->GetLocalRole()==ROLE_AutonomousProxy)
            Line->ServerShowBag(Line->User()->Inventory->Snapshot(),Guest->Last);
}

void UTownGuestSubsystem::OnBag(UTownHostLineComponent& Line,const TArray<FTownStack>& Slots,int32 Received)
{
    const auto Guest=Find(Line);
    auto* Bag=Line.User() ? Line.User()->Inventory.Get() : nullptr;
    if (!Guest || !Bag || !Line.User()->IsRemoteGuest()) return;
    TGuardValue<bool> Copying(Guest->bCopying,true);
    if (!Bag->Restore(Slots)) return;
    // The bag was shown before these arrived. They still need their room.
    Guest->Parcels.RemoveAll([Received](const FParcel& Parcel){ return Parcel.Number<=Received; });
    for (const auto& Parcel : Guest->Parcels) Bag->TryAdd(Parcel.Item,Parcel.Quantity);
    Guest->Known=Bag->Snapshot();
}

// Host: whatever its copy of a bag gains belongs in the guest's own.
void UTownGuestSubsystem::Gained(FName Item,TWeakPtr<FGuest> Whose)
{
    const auto Guest=Whose.Pin();
    auto* Line=Guest ? Guest->Line.Get() : nullptr;
    if (!Line || Guest->bCopying || !Line->User()->IsRemoteGuest()) return;
    const auto& Now=Line->User()->Inventory->Snapshot();
    const int32 Quantity=CountIn(Now,Item)-CountIn(Guest->Known,Item);
    Guest->Known=Now;
    if (Quantity<=0) return;
    Guest->Parcels.Add({++Guest->Last,Item,Quantity});
    Line->ClientReceive(Guest->Last,Item,Quantity);
}

void UTownGuestSubsystem::OnDelivery(UTownHostLineComponent& Line,int32 Number,FName Item,int32 Quantity)
{
    const auto Guest=Find(Line);
    if (!Guest || Number<=Guest->Last) return;
    // Confirmed together with the new contents.
    Guest->Last=Number;
    if (Line.User()->Inventory->TryAdd(Item,Quantity)) return;
    Line.ServerRefuse(Number);
    ShowBags();
}

void UTownGuestSubsystem::OnRefused(UTownHostLineComponent& Line,int32 Number)
{
    const auto Guest=Find(Line);
    if (!Guest || !Line.User() || !Line.User()->IsRemoteGuest()) return;
    const int32 Index=Guest->Parcels.IndexOfByPredicate([Number](const FParcel& Parcel){ return Parcel.Number==Number; });
    if (Index==INDEX_NONE) return;
    const FName Item=Guest->Parcels[Index].Item;
    Return(*Guest,Index);
    Line.User()->Tell(NSLOCTEXT("Town","PutBack","가방이 가득 차서 옆에 내려놓았어요."),TEXT("Full"),Item);
}

void UTownGuestSubsystem::Return(FGuest& Guest,int32 Index)
{
    auto* User=Guest.Line->User();
    const FParcel Parcel=Guest.Parcels[Index];
    Guest.Parcels.RemoveAt(Index);
    {
        TGuardValue<bool> Copying(Guest.bCopying,true);
        for (int32 I=0;I<Parcel.Quantity;++I)
            if (const int32 Slot=User->Inventory->FindSlot(Parcel.Item); Slot!=INDEX_NONE) User->Inventory->RemoveAt(Slot);
        Guest.Known=User->Inventory->Snapshot();
    }
    for (int32 I=0;I<Parcel.Quantity;++I) PutBack.ExecuteIfBound(User,Parcel.Item);
}

FTownActionNote UTownGuestSubsystem::Describe(const UTownHostLineComponent& Line) const
{
    auto& Guest=*Line.User();
    const auto* Actions=GetWorld()->GetSubsystem<UTownInteractionSubsystem>();
    FTownActionNote Result;
    Result.Id=Actions->ActiveId(&Guest);
    Result.At=Note(Actions->ActivePoint(&Guest));
    Result.State=Actions->ActiveState(&Guest);
    Result.bBite=Actions->HasBite(&Guest);
    Result.Heard=HeardFrom(Guest);
    return Result;
}

int32 UTownGuestSubsystem::HeardFrom(const ATownCharacterBase& Guest) const
{
    const auto Known=Find(&Guest);
    return Known ? Known->Heard : 0;
}

void UTownGuestSubsystem::OnHeard(UTownHostLineComponent& Line,int32 Number)
{
    if (const auto Guest=Find(Line)) Guest->Heard=Number;
}

void UTownGuestSubsystem::OnAdvance(UTownHostLineComponent& Line,const FTownPointNote& Point,bool bNamed,int32 Number)
{
    OnHeard(Line,Number);
    auto& Guest=*Line.User();
    if (!Guest.IsRemoteGuest() || IsHeld(&Guest)) return;
    auto* Actions=GetWorld()->GetSubsystem<UTownInteractionSubsystem>();
    if (!bNamed)
    {
        Actions->AdvanceSession(&Guest);
        return;
    }
    auto* Target=Read(*Actions,Point);
    if (Target && Point.bWelcome) Vouch.ExecuteIfBound(&Guest,Target);
    Actions->AdvanceTo(&Guest,Target);
}

void UTownGuestSubsystem::OnStop(UTownHostLineComponent& Line,int32 Number)
{
    OnHeard(Line,Number);
    auto& Guest=*Line.User();
    auto* Actions=GetWorld()->GetSubsystem<UTownInteractionSubsystem>();
    Actions->CancelFor(&Guest);
    Actions->StopTool(&Guest);
}

void UTownGuestSubsystem::OnAction(ATownCharacterBase& Guest,const FTownActionNote& Action)
{
    auto* Actions=GetWorld()->GetSubsystem<UTownInteractionSubsystem>();
    Actions->Mirror(&Guest,Action.Id,Read(*Actions,Action.At),Action.State,Action.bBite,Action.Heard);
}

void UTownGuestSubsystem::Ask(ATownCharacterBase* Guest,UTownInteractionPoint* Point,int32 Number)
{
    auto Message=Note(Point);
    Message.bWelcome=Point && Point->Action==ETownAction::Door && IsWelcome.IsBound() && IsWelcome.Execute(Guest,Point);
    if (const auto Known=Find(Guest)) Known->Line->ServerAdvance(Message,Point!=nullptr,Number);
}

void UTownGuestSubsystem::Stop(ATownCharacterBase* Guest,int32 Number)
{
    if (const auto Known=Find(Guest)) Known->Line->ServerStop(Number);
}

void UTownGuestSubsystem::Swung(ATownCharacterBase* Guest,int32 Number)
{
    if (const auto Known=Find(Guest)) Known->Line->ServerSwung(Number);
}
