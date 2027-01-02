#include "Core/Interaction/TownInteractionSubsystem.h"
#include "AbilitySystemComponent.h"
#include "Core/Character/TownCharacterBase.h"
#include "Core/Interaction/TownInteractionPoint.h"
#include "Core/Interaction/TownFieldTools.h"
#include "Engine/World.h"
#include "Core/GAS/TownInteractAbility.h"
#include "Core/GAS/TownFieldAbility.h"
#include "Core/GAS/TownRestAbility.h"
#include "Core/Audio/TownFeedback.h"
#include "Core/Inventory/TownInventoryComponent.h"
#include "TimerManager.h"

namespace
{
bool IsResting(const ATownCharacterBase* Character)
{
    return Character->GetAbilitySystemComponent()->HasMatchingGameplayTag(TownTags::Resting);
}

// A guest's own computer. The host does the same while it starts and ends sessions.
void ShowState(ATownCharacterBase* User, FGameplayTag Before, FGameplayTag Now)
{
    if (Before == Now) return;
    auto* ASC = User->GetAbilitySystemComponent();
    if (Now.IsValid()) ASC->SetLooseGameplayTagCount(Now,1);
    if (Before.IsValid()) ASC->SetLooseGameplayTagCount(Before,0);
}
}

void UTownInteractionSubsystem::RegisterPoint(UTownInteractionPoint* Point)
{
    Points.Add(Point);
}

void UTownInteractionSubsystem::UnregisterPoint(UTownInteractionPoint* Point)
{
    Points.Remove(Point);
    TArray<FGuid> Over;
    for (const auto& Pair : Sessions) if (Pair.Value.Point == Point) Over.Add(Pair.Key);
    for (const FGuid& Id : Over) CancelInteraction(Id);
}

void UTownInteractionSubsystem::RemoveUser(ATownCharacterBase* User)
{
    CancelFor(User);
}

void UTownInteractionSubsystem::Deinitialize()
{
    for (auto& Pair : Sessions) GetWorld()->GetTimerManager().ClearTimer(Pair.Value.BiteTimer);
    Points.Reset();
    Sessions.Reset();
    Super::Deinitialize();
}

ETownInteractionResult UTownInteractionSubsystem::Validate(ATownCharacterBase* User, UTownInteractionPoint* Point) const
{
    using E = ETownInteractionResult;
    if (!IsValid(User) || User->GetWorld() != GetWorld() || !User->HasActorBegunPlay() ||
        User->IsActorBeingDestroyed() || !IsValid(Point) || !Points.Contains(Point) ||
        !Point->IsRegistered() || !IsValid(Point->GetOwner()) || Point->GetOwner() == User ||
        Point->GetOwner()->IsActorBeingDestroyed())
    {
        return E::Invalid;
    }
    if (!Point->bEnabled || (User->IsVisitor() && !Point->IsShared())) return E::Disabled;
    if (User->IsRemoteGuest() && IsHeld.IsBound() && IsHeld.Execute(User)) return E::Disabled;
    // The owner of a shop stands behind its counter.
    if (Point->Action == ETownAction::Counter && !User->IsVisitor()) return E::Disabled;
    if (Point->Action == ETownAction::Door && (!User->IsPlayerControlled() || !UseDoor.IsBound()))
        return E::Disabled;
    const float Reach = Point->ReachLimit>0 ? FMath::Min(User->InteractionRange,Point->ReachLimit) : User->InteractionRange;
    if (Point->DistanceSquared(User->GetActorLocation()) > FMath::Square(Reach)) return E::OutOfRange;
    if (User->GetAbilitySystemComponent()->HasMatchingGameplayTag(TownTags::UsingTool) ||
        User->GetAbilitySystemComponent()->HasMatchingGameplayTag(TownTags::Decorating) ||
        User->GetAbilitySystemComponent()->HasAnyMatchingGameplayTags(Point->BlockedUserTags))
    {
        return E::BlockedByTag;
    }

    FCollisionQueryParams Query(SCENE_QUERY_STAT(TownInteraction), false, User);
    Query.AddIgnoredActor(Point->GetOwner());
    // A bench must not hide the resident sitting on it.
    if (const auto* Seat=Point->GetOwner()->GetAttachParentActor()) Query.AddIgnoredActor(Seat);
    FHitResult Hit;
    if (GetWorld()->LineTraceSingleByChannel(Hit, User->GetActorLocation(), Point->ClosestPoint(User->GetActorLocation()),
        ECC_Visibility, Query))
    {
        // A guest's computer does not know which seat it is. The host looks again.
        const auto* Sitter=User->GetLocalRole()<ROLE_Authority ? Cast<ATownCharacterBase>(Point->GetOwner()) : nullptr;
        if (!Sitter || !IsResting(Sitter) || FVector::Dist2D(Hit.ImpactPoint,Point->GetComponentLocation())>110.) return E::Obstructed;
    }
    if (Point->Action == ETownAction::Fish && (!User->GetAbilitySystemComponent()->HasMatchingGameplayTag(TownTags::Rod) ||
        User->Inventory->Count(TownItems::Rod) == 0)) return E::NeedsRod;
    return E::Available;
}

ETownInteractionResult UTownInteractionSubsystem::CheckInteraction(ATownCharacterBase* User, UTownInteractionPoint* Point) const
{
    const auto Result = Validate(User, Point);
    if (Result != ETownInteractionResult::Available) return Result;
    const auto* Listener = Point->Action == ETownAction::Talk ? Cast<ATownCharacterBase>(Point->GetOwner()) : nullptr;
    for (const auto& Pair : Sessions)
    {
        if (Pair.Value.User == User || (Pair.Value.Point == Point && !Point->IsForEverybody()) || Pair.Value.Listener == User ||
            (Listener && (Pair.Value.User.Get()==Listener || (Pair.Value.Listener.Get()==Listener && !Point->IsForEverybody()))))
        {
            return ETownInteractionResult::Busy;
        }
    }
    return Result;
}

UTownInteractionPoint* UTownInteractionSubsystem::FindNearest(ATownCharacterBase* User) const
{
    if (!IsValid(User)) return nullptr;
    UTownInteractionPoint* Best = nullptr;
    int32 BestPriority = -1;
    double BestDistance = TNumericLimits<double>::Max();
    for (const auto& WeakPoint : Points)
    {
        auto* Point = WeakPoint.Get();
        if (!Point) continue;
        const double Distance = Point->DistanceSquared(User->GetActorLocation());
        // A full bag or a stack left on the threshold must never lock the player in.
        const int32 Priority = Point->Action==ETownAction::Door ? 2 : Point->Action==ETownAction::Pickup ? 1 : 0;
        if (Distance > FMath::Square(User->InteractionRange) || Priority<BestPriority) continue;
        if ((Priority>BestPriority || Distance < BestDistance) && CheckInteraction(User, Point) == ETownInteractionResult::Available)
        {
            Best = Point;
            BestPriority = Priority;
            BestDistance = Distance;
        }
    }
    return Best;
}

FGuid UTownInteractionSubsystem::StartInteraction(ATownCharacterBase* User, UTownInteractionPoint* Point)
{
    // Guests ask. See Advance.
    if (!IsValid(User) || User->GetLocalRole()<ROLE_Authority || CheckInteraction(User, Point) != ETownInteractionResult::Available) return {};
    const FGuid Id = FGuid::NewGuid();
    FGameplayTag State;
    if (Point->Action == ETownAction::Talk) State = TownTags::Talking;
    if (Point->Action == ETownAction::Fish) State = TownTags::Preparing;
    FSession& Session = Sessions.Add(Id);
    Session.User = User;
    Session.Point = Point;
    Session.State = State;
    if (State == TownTags::Preparing || State == TownTags::Talking || Point->Action == ETownAction::Tree ||
        Point->Action == ETownAction::Shop || Point->Action == ETownAction::Craft || Point->Action == ETownAction::Look || Point->Action == ETownAction::Counter)
    {
        User->Face(Point->GetComponentLocation()-User->GetActorLocation());
    }
    if (State.IsValid()) User->GetAbilitySystemComponent()->AddLooseGameplayTag(State);
    if (!Sessions.Contains(Id)) return Id;
    if (State == TownTags::Talking)
    {
        if (auto* Listener = Cast<ATownCharacterBase>(Point->GetOwner()))
        {
            FSession& Live = Sessions.FindChecked(Id);
            Live.Listener=Listener;
            Live.ListenerFacing=Listener->GetActorRotation();
            // Already turned to somebody else.
            for (const auto& Pair : Sessions)
                if (Pair.Key!=Id && Pair.Value.Listener==Listener) Live.ListenerFacing=Pair.Value.ListenerFacing;
            const FVector Toward=(User->GetActorLocation()-Listener->GetActorLocation()).GetSafeNormal2D();
            if (!Listener->IsPlayerControlled() && !IsResting(Listener) && !Toward.IsNearlyZero())
                Listener->SetActorRotation(Toward.Rotation());
            Listener->GetAbilitySystemComponent()->AddLooseGameplayTag(TownTags::Talking);
            if (!Sessions.Contains(Id)) return Id;
        }
    }
    if (State == TownTags::Talking) User->HearDoing(TEXT("Chat"));
    Point->OnStarted.Broadcast(User, Point, Id);
    return Id;
}

bool UTownInteractionSubsystem::EndSession(FGuid Id, bool bComplete)
{
    const FSession* Active = Sessions.Find(Id);
    if (!Active || Active->bResolving) return false;
    // Only reeling in grants a fish. Closing the result must never grant it again.
    if (bComplete && (Active->State == TownTags::Preparing || Active->State == TownTags::Fishing)) return false;
    FSession Session;
    if (!Sessions.RemoveAndCopyValue(Id, Session)) return false;
    auto* Point = Session.Point.Get();
    auto* User = Session.User.Get();
    GetWorld()->GetTimerManager().ClearTimer(Session.BiteTimer);
    bool bSuccess = bComplete && Validate(User, Point) == ETownInteractionResult::Available;
    if (bSuccess && Point->Action == ETownAction::Door)
        bSuccess = UseDoor.Execute(User,Point);
    if (bSuccess && (Point->Action == ETownAction::Tree || Point->Action == ETownAction::Pickup))
    {
        // Reserve before notifying listeners so recursive F input can't take the same item twice.
        const bool bPickup = Point->Action == ETownAction::Pickup;
        if (bPickup) Point->bEnabled = false;
        bSuccess = ResolveItem.IsBound() && ResolveItem.Execute(User, Point, Id);
        if (!bSuccess && bPickup && IsValid(Point)) Point->bEnabled = true;
    }
    if (Session.State == TownTags::Fishing || Session.State == TownTags::Finished)
        OnFishingStage.Broadcast(Id, User, Point, FGameplayTag{});
    if (auto* Listener=Session.Listener.Get())
    {
        bool bMore=false;
        for (const auto& Pair : Sessions) bMore|=Pair.Value.Listener==Listener;
        if (!bMore && !Listener->IsPlayerControlled() && !IsResting(Listener)) Listener->SetActorRotation(Session.ListenerFacing);
        Listener->GetAbilitySystemComponent()->RemoveLooseGameplayTag(TownTags::Talking);
    }
    if (User && Session.State.IsValid()) User->GetAbilitySystemComponent()->RemoveLooseGameplayTag(Session.State);
    if (IsValid(Point))
    {
        Point->OnEnded.Broadcast(User, Point, Id, bSuccess);
        if (bSuccess && Point->Action == ETownAction::Pickup && IsValid(Point->GetOwner()))
            Point->GetOwner()->Destroy();
    }
    return !bComplete || bSuccess;
}

bool UTownInteractionSubsystem::CompleteInteraction(FGuid InteractionId)
{
    const auto* Session = Sessions.Find(InteractionId);
    if (const auto* User = Session ? Session->User.Get() : nullptr; User && User->GetLocalRole()<ROLE_Authority) return false;
    return EndSession(InteractionId, true);
}

bool UTownInteractionSubsystem::CancelInteraction(FGuid InteractionId)
{
    const auto* Session = Sessions.Find(InteractionId);
    if (auto* User = Session ? Session->User.Get() : nullptr; User && User->GetLocalRole()<ROLE_Authority) return CancelFor(User);
    return EndSession(InteractionId, false);
}

FGuid UTownInteractionSubsystem::ActiveId(ATownCharacterBase* User) const
{
    for (const auto& Pair : Sessions)
        if (Pair.Value.User == User) return Pair.Key;
    return {};
}

UTownInteractionPoint* UTownInteractionSubsystem::ActivePoint(ATownCharacterBase* User) const
{
    for (const auto& Pair : Sessions)
        if (Pair.Value.User == User) return Pair.Value.Point.Get();
    return nullptr;
}

bool UTownInteractionSubsystem::CancelFor(ATownCharacterBase* User)
{
    if (!User) return false;
    if (User->GetLocalRole()<ROLE_Authority)
    {
        // Something may still be about to start: the host has been asked and has not answered.
        const FGuid Id = ActiveId(User);
        if (!Id.IsValid() && (Asked <= Heard || Asked < Stopped)) return false;
        // Gone here at once, so that the next step can already be a run.
        const FGameplayTag State = ActiveState(User);
        Sessions.Remove(Id);
        ShowState(User,State,{});
        Stop(User);
        return true;
    }
    for (const auto& Pair : Sessions)
        if (Pair.Value.User == User || Pair.Value.Listener == User) return CancelInteraction(Pair.Key);
    return false;
}

void UTownInteractionSubsystem::Stop(ATownCharacterBase* User)
{
    Stopped = ++Sent;
    StopHost.ExecuteIfBound(User,Stopped);
}

void UTownInteractionSubsystem::Mirror(ATownCharacterBase* User, FGuid Id, UTownInteractionPoint* Point, FGameplayTag State, bool bBite, int32 HeardSoFar)
{
    if (!IsValid(User)) return;
    Heard = FMath::Max(Heard,HeardSoFar);
    // Said before the host knew that we had walked away.
    if (IsPast(HeardSoFar)) return;
    const FGuid Before = ActiveId(User);
    const FGameplayTag Was = ActiveState(User);
    if (Before.IsValid() && Before != Id) Sessions.Remove(Before);
    if (!Id.IsValid() || !IsValid(Point))
    {
        ShowState(User,Was,{});
        return;
    }
    FSession& Session = Sessions.FindOrAdd(Id);
    Session.User = User;
    Session.Point = Point;
    Session.State = State;
    Session.bBite = bBite;
    ShowState(User,Was,State);
    if (Before != Id) Point->OnStarted.Broadcast(User, Point, Id);
}

UTownInteractionPoint* UTownInteractionSubsystem::PointAt(ETownAction Action, const FVector& Place) const
{
    for (const auto& Weak : Points)
        if (auto* Point = Weak.Get(); Point && Point->Action == Action && Point->GetComponentLocation().Equals(Place,20.)) return Point;
    return nullptr;
}

FGameplayTag UTownInteractionSubsystem::ActiveState(ATownCharacterBase* User) const
{
    for (const auto& Pair : Sessions)
        if (Pair.Value.User == User) return Pair.Value.State;
    return {};
}

bool UTownInteractionSubsystem::TellBusy(ATownCharacterBase* User, const UTownInteractionPoint* Only) const
{
    for (const auto& Pair : Sessions)
    {
        const auto* Other = Pair.Value.User.Get();
        auto* Point = Pair.Value.Point.Get();
        if (!Other || Other == User || !Other->IsPlayerControlled() || !Point || Point->Action != ETownAction::Talk ||
            (Only && Only != Point) || Validate(User,Point) != ETownInteractionResult::Available) continue;
        User->Tell(FText::Format(NSLOCTEXT("Town","InTalk","{0}|hpp(은,는) 지금 다른 사람과 대화 중이에요."),Point->DisplayName),TEXT("Full"));
        return true;
    }
    return false;
}

void UTownInteractionSubsystem::AdvanceTo(ATownCharacterBase* User, UTownInteractionPoint* Point)
{
    if (!IsValid(User) || AdvanceSession(User)) return;
    const auto Result = CheckInteraction(User,Point);
    if (Result == ETownInteractionResult::Available)
    {
        const FGuid Id = StartInteraction(User,Point);
        if (Id.IsValid() && Point->IsInstant()) CompleteInteraction(Id);
    }
    else if (Result == ETownInteractionResult::Invalid || (Result == ETownInteractionResult::Disabled && Point->Action == ETownAction::Pickup))
        User->Tell(NSLOCTEXT("Town","TooLate","조금 늦었어요. 다른 사람이 먼저 가져갔어요."),TEXT("Full"));
    else if (Result == ETownInteractionResult::Busy && !TellBusy(User,Point))
        User->Tell(NSLOCTEXT("Town","Occupied","지금은 바빠 보여요."),TEXT("Full"));
}

void UTownInteractionSubsystem::Advance(ATownCharacterBase* User)
{
    if (!IsValid(User)) return;
    if (User->GetLocalRole()<ROLE_Authority)
    {
        auto* Point = ActivePoint(User) ? nullptr : FindNearest(User);
        if (Point || ActivePoint(User))
        {
            Asked = ++Sent;
            AskHost.ExecuteIfBound(User,Point,Asked);
            return;
        }
        const UTownInteractionPoint* Closed = nullptr;
        double Best = FMath::Square(User->InteractionRange);
        for (const auto& Weak : Points)
            if (const auto* Other = Weak.Get(); Other && Other->bEnabled && !Other->IsShared() && Other->DistanceSquared(User->GetActorLocation()) < Best)
            {
                Closed = Other;
                Best = Other->DistanceSquared(User->GetActorLocation());
            }
        if (Closed) User->Tell(Closed->HostOnlyReason,TEXT("Full"));
        return;
    }
    if (AdvanceSession(User)) return;
    if (auto* Point = FindNearest(User))
    {
        const bool bInstant = Point->IsInstant();
        const FGuid Id = StartInteraction(User, Point);
        if (bInstant && Id.IsValid()) CompleteInteraction(Id);
    }
    else TellBusy(User,nullptr);
}

bool UTownInteractionSubsystem::AdvanceSession(ATownCharacterBase* User)
{
    if (!IsValid(User)) return false;
    for (auto& Pair : Sessions)
    {
        if (Pair.Value.User != User) continue;
        const FGuid Id = Pair.Key;
        if (Validate(User, Pair.Value.Point.Get()) != ETownInteractionResult::Available)
        {
            CancelInteraction(Id);
            return true;
        }
        const FGameplayTag Old = Pair.Value.State;
        if (Old == TownTags::Preparing || Old == TownTags::Fishing)
        {
            auto* Point = Pair.Value.Point.Get();
            if (Pair.Value.bResolving) return true;
            if (Old == TownTags::Fishing)
            {
                if (!Pair.Value.bBite) return true;
                Pair.Value.bResolving = true;
                const bool bCaught = ResolveItem.IsBound() && ResolveItem.Execute(User, Point, Id);
                FSession* Live = Sessions.Find(Id);
                if (!Live) return true;
                Live->bResolving = false;
                if (!bCaught || !IsValid(User) || !IsValid(Point))
                {
                    CancelInteraction(Id);
                    return true;
                }
            }
            else
            {
                const auto Hook = FTimerDelegate::CreateUObject(this,&UTownInteractionSubsystem::SignalBite,Id);
                GetWorld()->GetTimerManager().SetTimer(Pair.Value.BiteTimer,Hook,FMath::Max(.1f,Point->BiteDelay),false);
                User->HearDoing(TEXT("Cast"));
            }
            const FGameplayTag Next = Old == TownTags::Preparing ? TownTags::Fishing : TownTags::Finished;
            auto* ASC = User->GetAbilitySystemComponent();
            Sessions.FindChecked(Id).State = Next;
            ASC->AddLooseGameplayTag(Next);
            ASC->RemoveLooseGameplayTag(Old);
            if (Sessions.Contains(Id)) OnFishingStage.Broadcast(Id, User, Point, Next);
            return true;
        }
        CompleteInteraction(Id);
        return true;
    }
    return false;
}

FText UTownInteractionSubsystem::GetPrompt(ATownCharacterBase* User) const
{
    if (!IsValid(User)) return {};
    if (auto* Point = ActivePoint(User))
    {
        auto* ASC = User->GetAbilitySystemComponent();
        if (ASC->HasMatchingGameplayTag(TownTags::Preparing)) return NSLOCTEXT("Town","Cast","찌 던지기");
        if (ASC->HasMatchingGameplayTag(TownTags::Fishing)) return HasBite(User) ? NSLOCTEXT("Town","Reel","입질!  끌어올리기") : FText::GetEmpty();
        if (ASC->HasMatchingGameplayTag(TownTags::Finished)) return NSLOCTEXT("Town","Done","낚시 마치기");
        if (Point->Action==ETownAction::Sleep) return NSLOCTEXT("Town","GetUp","다음에 자기");
        if (Point->Action==ETownAction::Shop || Point->Action==ETownAction::Counter) return NSLOCTEXT("Town","LeaveShop","그만 보기");
        return NSLOCTEXT("Town","Close","마치기");
    }
    if (auto* Point = FindNearest(User))
    {
        if (Point->Action==ETownAction::Talk && !Point->DisplayName.IsEmpty())
            return FText::Format(NSLOCTEXT("Town","NamedTalk","{0}  ·  대화하기"),Point->DisplayName);
        return Point->Prompt;
    }
    return {};
}

bool UTownInteractionSubsystem::NeedsRodHint(ATownCharacterBase* User) const
{
    if (!IsValid(User) || ActivePoint(User) || User->GetAbilitySystemComponent()->HasMatchingGameplayTag(TownTags::Rod))
        return false;
    for (const auto& Weak : Points)
        if (auto* Point = Weak.Get(); Point && Point->Action==ETownAction::Fish &&
            Validate(User,Point)==ETownInteractionResult::NeedsRod) return true;
    return false;
}

void UTownInteractionSubsystem::SignalBite(FGuid Id)
{
    FSession* Session = Sessions.Find(Id);
    if (!Session || Session->State != TownTags::Fishing) return;
    auto* User = Session->User.Get();
    if (Validate(User,Session->Point.Get()) != ETownInteractionResult::Available)
    {
        CancelInteraction(Id);
        return;
    }
    Session->bBite = true;
    User->HearDoing(TEXT("Bite"));
    OnFishingStage.Broadcast(Id, User, Session->Point.Get(), TownTags::Fishing);
}

bool UTownInteractionSubsystem::HasBite(ATownCharacterBase* User) const
{
    for (const auto& Pair : Sessions)
        if (Pair.Value.User == User) return Pair.Value.bBite && Pair.Value.State == TownTags::Fishing;
    return false;
}

bool UTownInteractionSubsystem::ToggleRod(ATownCharacterBase* User)
{
    return ToggleTool(User,0);
}

bool UTownInteractionSubsystem::SwingTool(ATownCharacterBase* User)
{
    if (!IsValid(User) || !User->GetAbilitySystemComponent()->TryActivateAbilityByClass(UTownFieldAbility::StaticClass())) return false;
    if (User->GetLocalRole()<ROLE_Authority)
    {
        // The swing itself is on its way to the host. This follows right behind it.
        Swung = ++Sent;
        SwungHost.ExecuteIfBound(User,Swung);
    }
    return true;
}

void UTownInteractionSubsystem::StopTool(ATownCharacterBase* User)
{
    auto* ASC = IsValid(User) ? User->GetAbilitySystemComponent() : nullptr;
    if (!ASC) return;
    const bool bUsing = ASC->HasMatchingGameplayTag(TownTags::UsingTool);
    if (User->GetLocalRole()<ROLE_Authority)
    {
        // Once is enough, and it can be before the host has answered.
        if (Swung > Stopped && (bUsing || Swung > Heard)) Stop(User);
    }
    else if (bUsing) ASC->CancelAbility(UTownFieldAbility::StaticClass()->GetDefaultObject<UGameplayAbility>());
}

bool UTownInteractionSubsystem::ToggleTool(ATownCharacterBase* User,int32 Index)
{
    const auto Tools=TownFieldTools::List();
    if (!IsValid(User) || !Tools.IsValidIndex(Index)) return false;
    auto* ASC = User->GetAbilitySystemComponent();
    const int32 Previous=TownFieldTools::Equipped(*ASC);
    const bool bEquip=Index!=Previous;
    if (bEquip && Tools[Index].Tag==TownTags::Rod && !User->Inventory->Count(TownItems::Rod)) return false;
    StopTool(User);
    if (Previous!=INDEX_NONE)
    {
        if (Tools[Previous].Tag==TownTags::Rod) CancelFor(User);
        ASC->RemoveLooseGameplayTag(Tools[Previous].Tag);
    }
    if (bEquip) ASC->AddLooseGameplayTag(Tools[Index].Tag);
    if (User->IsPlayerControlled()) GetWorld()->GetSubsystem<UTownFeedback>()->Play(TEXT("Equip"));
    return true;
}
