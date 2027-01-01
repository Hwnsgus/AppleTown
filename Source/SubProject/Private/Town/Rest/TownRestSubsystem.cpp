#include "Town/Rest/TownRestSubsystem.h"
#include "AbilitySystemComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/CapsuleComponent.h"
#include "Core/Audio/TownFeedback.h"
#include "Core/Character/TownBerthComponent.h"
#include "Core/Character/TownCharacterBase.h"
#include "Core/GAS/TownRestAbility.h"
#include "Core/Interaction/TownInteractionPoint.h"
#include "Core/Interaction/TownInteractionSubsystem.h"
#include "Core/Time/TownClockSubsystem.h"
#include "Core/Trade/TownDealSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Object/Collectible/TownAppleTree.h"
#include "Object/Furniture/TownFurniture.h"
#include "Object/Furniture/TownSeats.h"
#include "TimerManager.h"
#include "Town/Session/TownGameState.h"
#include "Town/Session/TownNameSubsystem.h"
#include "Town/Session/TownSessionSubsystem.h"
#include "Town/Session/TownVisitSubsystem.h"

namespace
{
constexpr float SleepFade=.7f;
constexpr FLinearColor NightColor(.012f,.018f,.045f);
// Time for the last one to lie down, or to think again.
constexpr double LastMoment=1.2;
// Somebody who tosses and turns is mentioned only once in a while.
constexpr double Quiet=20.;
}

void UTownRestSubsystem::OnWorldBeginPlay(UWorld& World)
{
    Super::OnWorldBeginPlay(World);
    World.GetTimerManager().SetTimer(Watch,this,World.GetNetMode()==NM_Client ? &ThisClass::TendGuest : &ThisClass::Tend,.1f,true);
}

void UTownRestSubsystem::Deinitialize()
{
    GetWorld()->GetTimerManager().ClearTimer(Timer);
    GetWorld()->GetTimerManager().ClearTimer(Watch);
    Super::Deinitialize();
}

UTownInteractionPoint* UTownRestSubsystem::BedOf(const ATownCharacterBase* User) const
{
    auto* Point=GetWorld()->GetSubsystem<UTownInteractionSubsystem>()->ActivePoint(const_cast<ATownCharacterBase*>(User));
    return Point && Point->Action==ETownAction::Sleep ? Point : nullptr;
}

bool UTownRestSubsystem::IsChoosing(ATownCharacterBase* User) const
{
    return !bAsleep && !bTogether && GetWorld()->GetNetMode()!=NM_Client && BedOf(User);
}

bool UTownRestSubsystem::IsWaiting(ATownCharacterBase* User) const
{
    return !bAsleep && (bTogether || GetWorld()->GetNetMode()==NM_Client) && BedOf(User);
}

// Whoever still waits for something they have bought is not in bed yet.
bool UTownRestSubsystem::IsLying(const ATownCharacterBase& User) const
{
    return BedOf(&User) && !GetWorld()->GetSubsystem<UTownDealSubsystem>()->Underway(&User) &&
        GetWorld()->GetSubsystem<UTownInteractionSubsystem>()->CheckActive(const_cast<ATownCharacterBase*>(&User))==ETownInteractionResult::Available;
}

bool UTownRestSubsystem::MaySkipTime(const ATownCharacterBase* User) const
{
    if (!User || !User->IsPlayerControlled() || GetWorld()->GetNetMode()==NM_Client) return false;
    // Somebody is at the door, and their game is still loading the island.
    if (GetWorld()->GetGameInstance()->GetSubsystem<UTownSessionSubsystem>()->Arriving()) return false;
    for (auto It=GetWorld()->GetPlayerControllerIterator();It;++It)
    {
        // Also those who are just arriving.
        const auto* Other=It->IsValid() ? (*It)->GetPawn<ATownCharacterBase>() : nullptr;
        if (!Other || !IsLying(*Other)) return false;
    }
    return true;
}

bool UTownRestSubsystem::SleepUntil(ATownCharacterBase* User,ETownPhase Phase)
{
    if (Phase>=ETownPhase::Any || !IsChoosing(User)) return false;
    // A bed collected in the meantime cancels the sleep.
    auto* Interactions=GetWorld()->GetSubsystem<UTownInteractionSubsystem>();
    if (Interactions->CheckActive(User)!=ETownInteractionResult::Available)
    {
        Interactions->CancelFor(User);
        return false;
    }
    if (!MaySkipTime(User)) return false;
    Interactions->CancelFor(User);
    FallAsleep(Phase);
    return true;
}

void UTownRestSubsystem::Tend()
{
    if (bAsleep) return;
    auto* Interactions=GetWorld()->GetSubsystem<UTownInteractionSubsystem>();
    TArray<ATownCharacterBase*> Players;
    Everybody=GetWorld()->GetGameInstance()->GetSubsystem<UTownSessionSubsystem>()->Arriving();
    Lying=0;
    bool bAnybody=false;
    for (auto It=GetWorld()->GetPlayerControllerIterator();It;++It)
    {
        if (!It->IsValid()) continue;
        ++Everybody;
        auto* User=(*It)->GetPawn<ATownCharacterBase>();
        if (!User) continue;
        Players.Add(User);
        if (BedOf(User) && Interactions->CheckActive(User)!=ETownInteractionResult::Available) Interactions->CancelFor(User);
        bAnybody|=BedOf(User)!=nullptr;
        Lying+=IsLying(*User);
    }
    bTogether=bAnybody && Everybody>1;
    for (int32 I=Sleepers.Num()-1;I>=0;--I)
    {
        auto* User=Sleepers[I].User.Get();
        if (User && bTogether && BedOf(User)==Sleepers[I].Bed.Get()) { Settle(Sleepers[I]); continue; }
        if (User) GetUp(*User);
        Sleepers.RemoveAt(I);
    }
    for (auto* User : Players)
        if (auto* Bed=bTogether ? BedOf(User) : nullptr; Bed && !Sleepers.ContainsByPredicate([User](const FSleeper& Entry){ return Entry.User==User; }))
            LieDown(*User,*Bed);
    Show();
    const double Now=GetWorld()->GetTimeSeconds();
    if (!bTogether || !MaySkipTime(Players.IsEmpty() ? nullptr : Players[0])) Since=0;
    else if (!Since) Since=Now;
    else if (Now-Since>=LastMoment) FallAsleep(ETownPhase::Morning);
}

void UTownRestSubsystem::Show() const
{
    auto* State=GetWorld()->GetGameState<ATownGameState>();
    if (!State) return;
    FTownRestNews News=State->Rest;
    News.InBed=uint8(Lying);
    News.People=uint8(Everybody);
    News.bAsleep=bAsleep;
    if (News==State->Rest) return;
    State->Rest=News;
    State->ForceNetUpdate();
}

void UTownRestSubsystem::LieDown(ATownCharacterBase& User,UTownInteractionPoint& Bed)
{
    FSleeper Sleeper;
    Sleeper.User=&User;
    Sleeper.Bed=&Bed;
    Sleeper.Seat=FreeSeat(Bed);
    Sleepers.Add(Sleeper);
    auto* ASC=User.GetAbilitySystemComponent();
    if (Sleeper.Seat!=INDEX_NONE) ASC->TryActivateAbilityByClass(UTownLieAbility::StaticClass());
    else ASC->TryActivateAbilityByClass(UTownSitAbility::StaticClass());
    ASC->SetLooseGameplayTagCount(TownTags::Asleep,1);
    Settle(Sleeper);

    for (auto It=Told.CreateIterator();It;++It) if (!It->Key.IsValid()) It.RemoveCurrent();
    const double Now=GetWorld()->GetTimeSeconds();
    if (const double* Last=Told.Find(&User); Last && Now-*Last<Quiet) return;
    Told.Add(&User,Now);
    const FText Message=FText::Format(NSLOCTEXT("TownRest","InBed","{0} 님이 자려고 누웠어요.  {1} / {2}"),
        FText::FromString(UTownNameSubsystem::NameOf(&User)),Lying,Everybody);
    // Those in bed already see the count.
    for (auto It=GetWorld()->GetPlayerControllerIterator();It;++It)
        if (const auto* Other=It->IsValid() ? (*It)->GetPawn<ATownCharacterBase>() : nullptr; Other && Other!=&User && !BedOf(Other))
            Other->Tell(Message,TEXT("Chat"));
}

int32 UTownRestSubsystem::FreeSeat(const UTownInteractionPoint& Bed) const
{
    const auto* Furniture=Cast<ATownFurniture>(Bed.GetOwner());
    const auto* Use=Furniture ? TownSeats::Find(Furniture->Item()) : nullptr;
    for (int32 Seat=0;Use && Seat<Use->Seats.Num();++Seat)
    {
        if (Sleepers.ContainsByPredicate([&](const FSleeper& Other){ return Other.Bed==&Bed && Other.Seat==Seat; })) continue;
        const FVector Place=TownSeats::Place(*Use,Seat,Furniture->GetActorTransform(),0,1.f);
        bool bTaken=false;
        // A resident may be having a nap there.
        for (TActorIterator<ATownCharacterBase> It(GetWorld());It && !bTaken;++It)
            bTaken=!It->IsPlayerControlled() && It->GetAbilitySystemComponent()->HasMatchingGameplayTag(TownTags::Lying) &&
                FVector::Dist2D(It->GetActorLocation(),Place)<45.;
        if (!bTaken) return Seat;
    }
    return INDEX_NONE;
}

// The first ones get the bed. Everybody else sits on the floor with their back to it, where they stood.
void UTownRestSubsystem::Settle(const FSleeper& Sleeper) const
{
    auto* User=Sleeper.User.Get();
    auto* Berth=User->FindComponentByClass<UTownBerthComponent>();
    const auto* Furniture=Sleeper.Bed.IsValid() ? Cast<ATownFurniture>(Sleeper.Bed->GetOwner()) : nullptr;
    const auto* Use=Furniture ? TownSeats::Find(Furniture->Item()) : nullptr;
    if (!Berth) return;
    if (Use && Use->Seats.IsValidIndex(Sleeper.Seat))
        Berth->Take(TownSeats::Place(*Use,Sleeper.Seat,Furniture->GetActorTransform(),User->GetCapsuleComponent()->GetScaledCapsuleHalfHeight(),1.f),
            Furniture->GetActorRotation().Yaw);
    else if (Sleeper.Bed.IsValid())
        Berth->Take(User->GetActorLocation()-FVector(0,0,22),(User->GetActorLocation()-Sleeper.Bed->GetComponentLocation()).Rotation().Yaw);
}

void UTownRestSubsystem::GetUp(ATownCharacterBase& User)
{
    auto* ASC=User.GetAbilitySystemComponent();
    ASC->CancelAbility(GetMutableDefault<UTownSitAbility>());
    ASC->CancelAbility(GetMutableDefault<UTownLieAbility>());
    ASC->SetLooseGameplayTagCount(TownTags::Asleep,0);
    if (auto* Berth=User.FindComponentByClass<UTownBerthComponent>()) Berth->Leave();
}

void UTownRestSubsystem::FallAsleep(ETownPhase Phase)
{
    bAsleep=true;
    Since=0;
    Show();
    Darken();
    GetWorld()->GetTimerManager().SetTimer(Timer,FTimerDelegate::CreateUObject(this,&ThisClass::Wake,Phase),SleepFade+.5f,false);
}

void UTownRestSubsystem::Wake(ETownPhase Phase)
{
    auto* Clock=GetWorld()->GetSubsystem<UTownClockSubsystem>();
    const double Skipped=Clock->SkipTo(Phase);
    for (TActorIterator<ATownAppleTree> Tree(GetWorld());Tree;++Tree)
        if (!Tree->IsRipe()) Tree->SetRemaining(Tree->Remaining()-float(Skipped));
    // Everybody gets up while it is still dark.
    for (const auto& Sleeper : Sleepers)
        if (auto* User=Sleeper.User.Get())
        {
            GetWorld()->GetSubsystem<UTownInteractionSubsystem>()->CancelFor(User);
            GetUp(*User);
        }
    Sleepers.Reset();
    Told.Reset();
    Lying=0;
    bAsleep=bTogether=false;
    if (auto* State=GetWorld()->GetGameState<ATownGameState>()) State->Rest.WokeAt=Clock->Elapsed();
    Show();
    Brighten();
}

// A guest's computer stays dark until the new time has arrived too.
void UTownRestSubsystem::TendGuest()
{
    const auto* State=GetWorld()->GetGameState<ATownGameState>();
    if (!State || GetWorld()->GetSubsystem<UTownVisitSubsystem>()->IsArriving()) return;
    const auto& News=State->Rest;
    Lying=News.InBed;
    Everybody=News.People;
    const double Now=GetWorld()->GetTimeSeconds();
    if (News.bAsleep && !bAsleep)
    {
        bAsleep=true;
        Since=Now;
        Darken();
    }
    else if (bAsleep && !News.bAsleep && Now-Since>=SleepFade &&
        (GetWorld()->GetSubsystem<UTownClockSubsystem>()->Elapsed()>News.WokeAt-5. || Now-Since>6.))
    {
        bAsleep=false;
        Brighten();
    }
}

void UTownRestSubsystem::Darken() const
{
    OnNight.Broadcast();
    if (const auto* PC=GetWorld()->GetFirstPlayerController(); PC && PC->PlayerCameraManager)
        PC->PlayerCameraManager->StartCameraFade(0,1,SleepFade,NightColor,false,true);
}

void UTownRestSubsystem::Brighten() const
{
    if (const auto* PC=GetWorld()->GetFirstPlayerController(); PC && PC->PlayerCameraManager)
        PC->PlayerCameraManager->StartCameraFade(1,0,SleepFade,NightColor);
    GetWorld()->GetSubsystem<UTownFeedback>()->Notify(FText::Format(NSLOCTEXT("TownRest","AwakeDate","잘 잤다!  {0}"),
        GetWorld()->GetSubsystem<UTownClockSubsystem>()->Label()),TEXT("Chat"));
}
