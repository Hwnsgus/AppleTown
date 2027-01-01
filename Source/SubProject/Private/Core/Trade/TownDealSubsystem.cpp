#include "Core/Trade/TownDealSubsystem.h"
#include "Core/Character/TownCharacterBase.h"
#include "Core/Interaction/TownHostLineComponent.h"
#include "Core/Interaction/TownInteractionSubsystem.h"
#include "Engine/World.h"

void UTownDealSubsystem::Deinitialize()
{
    Desks.Reset();
    Lines.Reset();
    Held.Reset();
    Super::Deinitialize();
}

UTownHostLineComponent* UTownDealSubsystem::LineOf(const ATownCharacterBase& Guest) const
{
    for (const auto& Line : Lines) if (Line.IsValid() && Line->User()==&Guest) return Line.Get();
    return nullptr;
}

void UTownDealSubsystem::Join(UTownHostLineComponent& Line) { Lines.AddUnique(&Line); }

void UTownDealSubsystem::Leave(UTownHostLineComponent& Line)
{
    Lines.Remove(&Line);
    // Gone without paying.
    TArray<FTownDeal> Back;
    for (const auto& Entry : Held) if (Entry.Line==&Line) Back.Add(Entry.Deal);
    Held.RemoveAll([&](const FHeld& Entry){ return Entry.Line==&Line; });
    for (const auto& Deal : Back)
        if (const auto* Desk=Desks.Find(Deal.Desk)) Desk->Settle(Line.User(),Deal,Desk->bKeep);
}

int32 UTownDealSubsystem::Underway(const ATownCharacterBase* Guest) const
{
    int32 Count=0;
    for (const auto& Entry : Held) Count+=!Guest || (Entry.Line.IsValid() && Entry.Line->User()==Guest);
    return Count;
}

// ---- The guest's side

bool UTownDealSubsystem::IsTelling() const
{
    const auto* Desk=Wanted.Number ? Desks.Find(Wanted.Desk) : nullptr;
    return !Untold.IsEmpty() || (Desk && Desk->bKeep);
}

bool UTownDealSubsystem::Ask(const ATownCharacterBase& Guest,FTownDeal Deal)
{
    auto* Line=LineOf(Guest);
    if (Wanted.Number || !Line || Guest.GetLocalRole()!=ROLE_AutonomousProxy || !Desks.Contains(Deal.Desk)) return false;
    Deal.Number=++Last;
    Wanted=Deal;
    Line->ServerBuy(Deal);
    return true;
}

void UTownDealSubsystem::OnBill(UTownHostLineComponent& Line,const FTownDeal& Deal)
{
    const auto* Desk=Desks.Find(Deal.Desk);
    auto* Guest=Line.User();
    // Every question gets one answer.
    if (Deal.Number!=Wanted.Number || !Desk || !Guest) return;
    Wanted={};
    const bool bPaid=Desk->Take(*Guest,Deal);
    if (bPaid) Untold.Add(Deal.Number);
    Line.ServerPaid(Deal.Number,bPaid);
}

void UTownDealSubsystem::OnDeclined(UTownHostLineComponent& Line,int32 Number,uint8 Reason)
{
    if (Number!=Wanted.Number) return;
    const auto* Desk=Desks.Find(Wanted.Desk);
    Wanted={};
    if (Desk && Line.User()) Desk->Declined(*Line.User(),Reason);
}

// ---- The host's side

void UTownDealSubsystem::OnAsked(UTownHostLineComponent& Line,FTownDeal Deal)
{
    auto* Guest=Line.User();
    const auto* Desk=Desks.Find(Deal.Desk);
    if (!Guest || !Guest->IsRemoteGuest()) return;
    const auto* Actions=GetWorld()->GetSubsystem<UTownInteractionSubsystem>();
    const bool bOpen=Desk && !(Actions->IsHeld.IsBound() && Actions->IsHeld.Execute(Guest)) &&
        !Held.ContainsByPredicate([&](const FHeld& Entry){ return Entry.Line==&Line; });
    // The guest names only what they want.
    Deal.Quantity=Deal.Price=Deal.Ticket=0;
    Deal.bLesson=false;
    uint8 Reason=0;
    const auto Answer=bOpen ? Desk->Hold(*Guest,Deal,Reason) : ETownDealAnswer::No;
    if (Answer==ETownDealAnswer::Ready) Bill(*Guest,Deal);
    else if (Answer==ETownDealAnswer::No) Decline(*Guest,Deal.Number,Reason);
}

void UTownDealSubsystem::Bill(const ATownCharacterBase& Guest,const FTownDeal& Deal)
{
    auto* Line=LineOf(Guest);
    if (!Line)
    {
        if (const auto* Desk=Desks.Find(Deal.Desk)) Desk->Settle(nullptr,Deal,false);
        return;
    }
    Held.Add({Line,Deal});
    Line->ClientBill(Deal);
}

void UTownDealSubsystem::Decline(const ATownCharacterBase& Guest,int32 Number,uint8 Reason)
{
    if (auto* Line=LineOf(Guest)) Line->ClientDecline(Number,Reason);
}

void UTownDealSubsystem::OnPaid(UTownHostLineComponent& Line,int32 Number,bool bPaid)
{
    const int32 Index=Held.IndexOfByPredicate([&](const FHeld& Entry){ return Entry.Line==&Line && Entry.Deal.Number==Number; });
    if (Index==INDEX_NONE) return;
    const FTownDeal Deal=Held[Index].Deal;
    Held.RemoveAt(Index);
    if (const auto* Desk=Desks.Find(Deal.Desk)) Desk->Settle(Line.User(),Deal,bPaid);
    if (bPaid) Line.ClientSettled(Number);
}
