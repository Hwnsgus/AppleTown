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
}

void UTownInteractionSubsystem::RegisterPoint(UTownInteractionPoint* Point)
{
    Points.Add(Point);
}

void UTownInteractionSubsystem::UnregisterPoint(UTownInteractionPoint* Point)
{
    Points.Remove(Point);
    for (const auto& Pair : Sessions)
    {
        if (Pair.Value.Point == Point)
        {
            CancelInteraction(Pair.Key);
            return;
        }
    }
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
    if (!Point->bEnabled || User->IsVisitor()) return E::Disabled;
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
    if (GetWorld()->LineTraceTestByChannel(User->GetActorLocation(), Point->ClosestPoint(User->GetActorLocation()),
        ECC_Visibility, Query)) return E::Obstructed;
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
        if (Pair.Value.User == User || Pair.Value.Point == Point || Pair.Value.Listener == User ||
            (Listener && (Pair.Value.User.Get()==Listener || Pair.Value.Listener.Get()==Listener)))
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
    if (CheckInteraction(User, Point) != ETownInteractionResult::Available) return {};
    const FGuid Id = FGuid::NewGuid();
    FGameplayTag State;
    if (Point->Action == ETownAction::Talk) State = TownTags::Talking;
    if (Point->Action == ETownAction::Fish) State = TownTags::Preparing;
    FSession& Session = Sessions.Add(Id);
    Session.User = User;
    Session.Point = Point;
    Session.State = State;
    if (State == TownTags::Preparing || State == TownTags::Talking || Point->Action == ETownAction::Tree ||
        Point->Action == ETownAction::Shop || Point->Action == ETownAction::Craft || Point->Action == ETownAction::Look)
    {
        const FVector Direction=(Point->GetComponentLocation()-User->GetActorLocation()).GetSafeNormal2D();
        if (!Direction.IsNearlyZero()) User->SetActorRotation(Direction.Rotation());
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
            const FVector Toward=(User->GetActorLocation()-Listener->GetActorLocation()).GetSafeNormal2D();
            if (!Listener->IsPlayerControlled() && !IsResting(Listener) && !Toward.IsNearlyZero())
                Listener->SetActorRotation(Toward.Rotation());
            Listener->GetAbilitySystemComponent()->AddLooseGameplayTag(TownTags::Talking);
            if (!Sessions.Contains(Id)) return Id;
        }
    }
    if (User->IsPlayerControlled() && State == TownTags::Talking)
        GetWorld()->GetSubsystem<UTownFeedback>()->Play(TEXT("Chat"));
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
        if (!Listener->IsPlayerControlled() && !IsResting(Listener)) Listener->SetActorRotation(Session.ListenerFacing);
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
    return EndSession(InteractionId, true);
}

bool UTownInteractionSubsystem::CancelInteraction(FGuid InteractionId)
{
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
    for (const auto& Pair : Sessions)
        if (Pair.Value.User == User || Pair.Value.Listener == User) return CancelInteraction(Pair.Key);
    return false;
}

void UTownInteractionSubsystem::Advance(ATownCharacterBase* User)
{
    if (!IsValid(User)) return;
    for (auto& Pair : Sessions)
    {
        if (Pair.Value.User != User) continue;
        const FGuid Id = Pair.Key;
        if (Validate(User, Pair.Value.Point.Get()) != ETownInteractionResult::Available)
        {
            CancelInteraction(Id);
            return;
        }
        const FGameplayTag Old = Pair.Value.State;
        if (Old == TownTags::Preparing || Old == TownTags::Fishing)
        {
            auto* Point = Pair.Value.Point.Get();
            if (Pair.Value.bResolving) return;
            if (Old == TownTags::Fishing)
            {
                if (!Pair.Value.bBite) return;
                Pair.Value.bResolving = true;
                const bool bCaught = ResolveItem.IsBound() && ResolveItem.Execute(User, Point, Id);
                FSession* Live = Sessions.Find(Id);
                if (!Live) return;
                Live->bResolving = false;
                if (!bCaught || !IsValid(User) || !IsValid(Point))
                {
                    CancelInteraction(Id);
                    return;
                }
            }
            else
            {
                const auto Hook = FTimerDelegate::CreateUObject(this,&UTownInteractionSubsystem::SignalBite,Id);
                GetWorld()->GetTimerManager().SetTimer(Pair.Value.BiteTimer,Hook,FMath::Max(.1f,Point->BiteDelay),false);
                if (User->IsPlayerControlled()) GetWorld()->GetSubsystem<UTownFeedback>()->Play(TEXT("Cast"));
            }
            const FGameplayTag Next = Old == TownTags::Preparing ? TownTags::Fishing : TownTags::Finished;
            auto* ASC = User->GetAbilitySystemComponent();
            Sessions.FindChecked(Id).State = Next;
            ASC->AddLooseGameplayTag(Next);
            ASC->RemoveLooseGameplayTag(Old);
            if (Sessions.Contains(Id)) OnFishingStage.Broadcast(Id, User, Point, Next);
            return;
        }
        CompleteInteraction(Id);
        return;
    }
    if (auto* Point = FindNearest(User))
    {
        const bool bInstant = Point->Action == ETownAction::Tree || Point->Action == ETownAction::Pickup ||
            Point->Action == ETownAction::Door;
        const FGuid Id = StartInteraction(User, Point);
        if (bInstant && Id.IsValid()) CompleteInteraction(Id);
    }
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
        if (Point->Action==ETownAction::Shop) return NSLOCTEXT("Town","LeaveShop","그만 보기");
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
    if (User->IsPlayerControlled()) GetWorld()->GetSubsystem<UTownFeedback>()->Play(TEXT("Bite"));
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

bool UTownInteractionSubsystem::ToggleTool(ATownCharacterBase* User,int32 Index)
{
    const auto Tools=TownFieldTools::List();
    if (!IsValid(User) || !Tools.IsValidIndex(Index)) return false;
    auto* ASC = User->GetAbilitySystemComponent();
    const int32 Previous=TownFieldTools::Equipped(*ASC);
    const bool bEquip=Index!=Previous;
    if (bEquip && Tools[Index].Tag==TownTags::Rod && !User->Inventory->Count(TownItems::Rod)) return false;
    if (ASC->HasMatchingGameplayTag(TownTags::UsingTool)) ASC->CancelAbility(UTownFieldAbility::StaticClass()->GetDefaultObject<UGameplayAbility>());
    if (Previous!=INDEX_NONE)
    {
        if (Tools[Previous].Tag==TownTags::Rod) CancelFor(User);
        ASC->RemoveLooseGameplayTag(Tools[Previous].Tag);
    }
    if (bEquip) ASC->AddLooseGameplayTag(Tools[Index].Tag);
    if (User->IsPlayerControlled()) GetWorld()->GetSubsystem<UTownFeedback>()->Play(TEXT("Equip"));
    return true;
}
