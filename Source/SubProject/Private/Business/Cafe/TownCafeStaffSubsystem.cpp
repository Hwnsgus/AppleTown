#include "Business/Cafe/TownCafeStaffSubsystem.h"
#include "AbilitySystemComponent.h"
#include "Business/Cafe/TownCafeSubsystem.h"
#include "Core/GAS/TownInteractAbility.h"
#include "Core/Interaction/TownInteractionPoint.h"
#include "Core/Interaction/TownInteractionSubsystem.h"
#include "Core/Time/TownClockSubsystem.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "NPC/Character/TownNPCCharacter.h"
#include "NPC/Dialogue/TownDialogue.h"
#include "NPC/Personality/TownResidentData.h"
#include "NPC/Schedule/TownRoutineSubsystem.h"
#include "NPC/TownNeighborSubsystem.h"
#include "Object/Building/TownCafe.h"
#include "TimerManager.h"
#include "Town/Environment/TownIslandSubsystem.h"

ATownNPCCharacter* UTownCafeStaffSubsystem::Find(FName Id) const
{
    if (Id.IsNone()) return nullptr;
    for (auto* Resident : GetWorld()->GetSubsystem<UTownNeighborSubsystem>()->Residents())
        if (Resident->Resident->Id==Id) return Resident;
    return nullptr;
}

bool UTownCafeStaffSubsystem::Restore(FName Id,int32 SavedTill)
{
    if (!IsValidSnapshot(SavedTill)) return false;
    Finish();
    EmployeeId=Find(Id) ? Id : NAME_None;
    Coins=SavedTill;
    return true;
}

void UTownCafeStaffSubsystem::Start()
{
    auto& Guests=GetWorld()->GetSubsystem<UTownCafeSubsystem>()->OnGuestPaid;
    Guests.RemoveAll(this);
    Guests.AddUObject(this,&ThisClass::Receive);
    if (EmployeeId.IsNone())
    {
        TArray<FName> Names;
        for (const auto* Resident : GetWorld()->GetSubsystem<UTownNeighborSubsystem>()->Residents()) Names.Add(Resident->Resident->Id);
        if (!Names.IsEmpty())
        {
            // In a fixed order, so the same island on the same day hires the same person on any machine.
            Names.Sort(FNameLexicalLess());
            const auto Draw=GetWorld()->GetSubsystem<UTownIslandSubsystem>()->Stream(TEXT("CafeEmployee"),
                GetWorld()->GetSubsystem<UTownClockSubsystem>()->Day());
            EmployeeId=Names[Draw.RandRange(0,Names.Num()-1)];
            OnChanged.Broadcast();
        }
    }
    GetWorld()->GetTimerManager().SetTimer(Watch,this,&ThisClass::Look,.5f,true);
}

void UTownCafeStaffSubsystem::Stop()
{
    GetWorld()->GetTimerManager().ClearTimer(Watch);
    Finish();
}

void UTownCafeStaffSubsystem::Deinitialize()
{
    // The world is going away with everybody in it, so nobody has to be walked out.
    GetWorld()->GetTimerManager().ClearTimer(Watch);
    bOnShift=false;
    Super::Deinitialize();
}

void UTownCafeStaffSubsystem::Finish()
{
    if (!bOnShift) return;
    bOnShift=false;
    auto* Resident=Find(EmployeeId);
    if (!Resident) return;
    auto* Actions=GetWorld()->GetSubsystem<UTownInteractionSubsystem>();
    const auto* Building=GetWorld()->GetSubsystem<UTownCafeSubsystem>()->Building();
    if (Building && Actions->ActivePoint(Resident)==Building->Point) Actions->CancelFor(Resident);
    GetWorld()->GetSubsystem<UTownRoutineSubsystem>()->StepOut(*Resident,NAME_None);
}

bool UTownCafeStaffSubsystem::IsPlayerAtCounter() const
{
    const auto* Building=GetWorld()->GetSubsystem<UTownCafeSubsystem>()->Building();
    const auto* Actions=GetWorld()->GetSubsystem<UTownInteractionSubsystem>();
    for (auto It=GetWorld()->GetPlayerControllerIterator();It;++It)
    {
        auto* User=It->IsValid() ? (*It)->GetPawn<ATownCharacterBase>() : nullptr;
        if (User && Building && Actions->ActivePoint(User)==Building->Point) return true;
    }
    return false;
}

bool UTownCafeStaffSubsystem::HandOver(ATownCharacterBase* User)
{
    auto* Cafe=GetWorld()->GetSubsystem<UTownCafeSubsystem>();
    if (!bOnShift || !Cafe->IsOrdering(User) || User->IsVisitor()) return false;
    // Ending the shift also closes the order panel, so the player may open the notice right away.
    Finish();
    return GetWorld()->GetSubsystem<UTownInteractionSubsystem>()->StartInteraction(User,Cafe->Building()->Point).IsValid();
}

void UTownCafeStaffSubsystem::Look()
{
    auto* Resident=Find(EmployeeId);
    if (!Resident)
    {
        bOnShift=false;
        return;
    }
    auto* Cafe=GetWorld()->GetSubsystem<UTownCafeSubsystem>();
    const auto Phase=GetWorld()->GetSubsystem<UTownClockSubsystem>()->Phase();
    const bool bHours=IsValid(Cafe->Building()) && (Phase==ETownPhase::Afternoon || Phase==ETownPhase::Evening);
    if (bOnShift)
    {
        if (bHours && Cafe->IsWorking(Resident)) Work(*Resident);
        else Finish();
    }
    else if (bHours && !IsPlayerAtCounter()) GoToWork(*Resident);
}

void UTownCafeStaffSubsystem::GoToWork(ATownNPCCharacter& Resident)
{
    // Naps and quiet hours at home end for work. A chat, a guest at home or another shop comes first.
    const auto& Routine=*Resident.Routine;
    if (Routine.Stance()==ETownStance::Away || Routine.HasGuest() ||
        Resident.GetAbilitySystemComponent()->HasMatchingGameplayTag(TownTags::Talking)) return;
    auto* Cafe=GetWorld()->GetSubsystem<UTownCafeSubsystem>();
    auto* Building=Cafe->Building();
    auto* Actions=GetWorld()->GetSubsystem<UTownInteractionSubsystem>();
    auto* Routines=GetWorld()->GetSubsystem<UTownRoutineSubsystem>();
    // Somebody standing at one place in front must not keep them from work.
    TArray<FVector,TInlineAllocator<ATownCafe::Seats>> Free;
    FCollisionQueryParams Query(SCENE_QUERY_STAT(TownCafeStaff),false,&Resident);
    for (const int32 Index : {1,0,2})
    {
        const FVector Place=Building->CustomerSpot(Index);
        if (!GetWorld()->OverlapAnyTestByObjectType(Place+FVector(0,0,90),FQuat::Identity,ECC_Pawn,
            FCollisionShape::MakeSphere(45.f),Query)) Free.Add(Place);
    }
    if (Free.IsEmpty()) return;
    // Already on the way. Sending them again would start the route over and hide that they are stuck.
    if (Routine.Stance()==ETownStance::Walking && Routine.Errand()==ETownErrand::Trade && !Routine.Route().IsEmpty() &&
        Free.ContainsByPredicate([&](const FVector& Place){ return FVector::Dist2D(Routine.Route().Last(),Place)<50.; })) return;
    const bool bArrived=Routine.Stance()==ETownStance::Idle && Routine.Errand()==ETownErrand::Trade;
    if (!bArrived || Actions->CheckInteraction(&Resident,Building->Point)!=ETownInteractionResult::Available)
    {
        Routines->SendTo(Resident,ETownErrand::Trade,Free[0]);
        return;
    }
    if (!Actions->StartInteraction(&Resident,Building->Point).IsValid()) return;
    if (!Cafe->Begin(&Resident))
    {
        Actions->CancelFor(&Resident);
        return;
    }
    bOnShift=true;
    const FVector Spot=Building->StaffSpot();
    Routines->StepIn(Resident,&Spot,Building->GetActorRotation(),TownTopics::StaffWork);
}

void UTownCafeStaffSubsystem::Receive(int32 Pay)
{
    Coins=int32(FMath::Min<int64>(int64(Coins)+Pay,MAX_int32));
    OnChanged.Broadcast();
}

void UTownCafeStaffSubsystem::Work(ATownNPCCharacter& Resident)
{
    auto* Cafe=GetWorld()->GetSubsystem<UTownCafeSubsystem>();
    // Serving removes tickets, so walk over a copy. Whoever stands there in person goes first.
    TArray<FTownOrder> Orders(Cafe->Orders());
    Orders.StableSort([](const FTownOrder& A,const FTownOrder& B){ return A.IsInPerson() && !B.IsInPerson(); });
    for (const auto& Order : Orders)
    {
        if (Order.Stage!=ETownOrderStage::Ready) continue;
        const int32 Pay=TownCafe::Pay(*TownCafe::Find(Order.Drink),Order.Made,Order.Fill);
        if (Cafe->Serve(&Resident,Order.Id)!=ETownCafeResult::Ok) continue;
        Receive(Pay);
    }
    for (const auto& Order : Orders)
        if (Order.Stage==ETownOrderStage::Waiting &&
            Cafe->Brew(&Resident,Order.Id,TownCafe::Find(Order.Drink)->Mix)==ETownCafeResult::Ok) break;
}
