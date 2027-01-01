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
    // Everything in a streamed room has another name on every computer.
    const auto* Owner=Point->GetOwner();
    Result.bByPlace=Point->Action==ETownAction::Fish || (!Owner->GetIsReplicated() && !Owner->GetLevel()->IsPersistentLevel());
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
}

void UTownGuestSubsystem::Deinitialize()
{
    if (auto* Actions=GetWorld()->GetSubsystem<UTownInteractionSubsystem>())
    {
        Actions->AskHost.Unbind();
        Actions->StopHost.Unbind();
    }
    Guests.Reset();
    Super::Deinitialize();
}

TSharedPtr<UTownGuestSubsystem::FGuest> UTownGuestSubsystem::Find(const UTownHostLineComponent& Line) const
{
    for (const auto& Guest : Guests) if (Guest->Line.Get()==&Line) return Guest;
    return nullptr;
}

int32 UTownGuestSubsystem::Underway(const ATownCharacterBase* Guest) const
{
    for (const auto& Known : Guests)
        if (const auto* Line=Known->Line.Get(); Line && Line->User()==Guest) return Known->Parcels.Num();
    return 0;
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
    // A guest who went on their own confirmed everything that had arrived.
    if (bClosing || Reason!=EEndPlayReason::Destroyed || GetWorld()->bIsTearingDown) return;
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
    const int32 Index=Guest ? Guest->Parcels.IndexOfByPredicate([Number](const FParcel& Parcel){ return Parcel.Number==Number; }) : INDEX_NONE;
    if (Index==INDEX_NONE) return;
    const FParcel Parcel=Guest->Parcels[Index];
    Guest->Parcels.RemoveAt(Index);
    for (int32 I=0;I<Parcel.Quantity;++I) PutBack.ExecuteIfBound(Line.User(),Parcel.Item);
    Line.User()->Tell(NSLOCTEXT("Town","PutBack","가방이 가득 차서 옆에 내려놓았어요."),TEXT("Full"),Parcel.Item);
}

FTownActionNote UTownGuestSubsystem::Describe(ATownCharacterBase& Guest) const
{
    const auto* Actions=GetWorld()->GetSubsystem<UTownInteractionSubsystem>();
    FTownActionNote Result;
    Result.Id=Actions->ActiveId(&Guest);
    Result.At=Note(Actions->ActivePoint(&Guest));
    Result.State=Actions->ActiveState(&Guest);
    Result.bBite=Actions->HasBite(&Guest);
    return Result;
}

void UTownGuestSubsystem::OnAdvance(ATownCharacterBase& Guest,const FTownPointNote& Point,bool bNamed)
{
    if (!Guest.IsRemoteGuest()) return;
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

void UTownGuestSubsystem::OnStop(ATownCharacterBase& Guest)
{
    auto* Actions=GetWorld()->GetSubsystem<UTownInteractionSubsystem>();
    Actions->CancelFor(&Guest);
    Actions->StopTool(&Guest);
}

void UTownGuestSubsystem::OnAction(ATownCharacterBase& Guest,const FTownActionNote& Action)
{
    auto* Actions=GetWorld()->GetSubsystem<UTownInteractionSubsystem>();
    Actions->Mirror(&Guest,Action.Id,Read(*Actions,Action.At),Action.State,Action.bBite);
}

void UTownGuestSubsystem::Ask(ATownCharacterBase* Guest,UTownInteractionPoint* Point)
{
    auto Message=Note(Point);
    Message.bWelcome=Point && Point->Action==ETownAction::Door && IsWelcome.IsBound() && IsWelcome.Execute(Guest,Point);
    for (const auto& Known : Guests)
        if (auto* Line=Known->Line.Get(); Line && Line->User()==Guest) Line->ServerAdvance(Message,Point!=nullptr);
}

void UTownGuestSubsystem::Stop(ATownCharacterBase* Guest)
{
    for (const auto& Known : Guests)
        if (auto* Line=Known->Line.Get(); Line && Line->User()==Guest) Line->ServerStop();
}
