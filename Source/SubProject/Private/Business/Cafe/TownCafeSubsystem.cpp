#include "Business/Cafe/TownCafeSubsystem.h"
#include "AbilitySystemComponent.h"
#include "Business/Cafe/TownBrewAbility.h"
#include "Business/Cafe/TownCafeStockComponent.h"
#include "Business/Employment/TownWorkRecordComponent.h"
#include "Core/Audio/TownFeedback.h"
#include "Core/Character/TownCharacterBase.h"
#include "Core/GAS/TownInteractAbility.h"
#include "Core/GAS/TownRestAbility.h"
#include "Core/Interaction/TownInteractionPoint.h"
#include "Core/Interaction/TownInteractionSubsystem.h"
#include "Core/Time/TownClockSubsystem.h"
#include "Core/Trade/TownDealSubsystem.h"
#include "Core/Wallet/TownWalletComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "NPC/Character/TownNPCCharacter.h"
#include "NPC/Dialogue/TownDialogue.h"
#include "NPC/Personality/TownResidentData.h"
#include "NPC/Schedule/TownRoutineSubsystem.h"
#include "NPC/TownNeighborSubsystem.h"
#include "Object/Building/TownCafe.h"
#include "Player/Friendship/TownFriendshipComponent.h"
#include "TimerManager.h"

#define LOCTEXT_NAMESPACE "TownCafe"

namespace
{
// A resident at work leaves these for the player, and is in no hurry to fill the seats.
constexpr int32 KeptCups=4;
const FName CafeDesk(TEXT("Cafe"));

FName Favourite(ETownPersonality Who)
{
    switch (Who)
    {
    case ETownPersonality::Lazy: return TEXT("HoneyMilk");
    case ETownPersonality::Diligent: return TEXT("Coffee");
    case ETownPersonality::Chatty: return TEXT("AppleAde");
    // Claims to like it bitter.
    case ETownPersonality::Grumpy: return TEXT("Latte");
    case ETownPersonality::Shy: return TEXT("FlowerTea");
    default: return TEXT("HoneyTea");
    }
}
}

double UTownCafeSubsystem::Now() const { return GetWorld()->GetTimeSeconds(); }

void UTownCafeSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
    FTownDesk Desk;
    Desk.Hold=[this](ATownCharacterBase& Guest,FTownDeal& Deal,uint8& Reason)
    {
        const auto Result=Place(Guest,Deal.Item,Deal.Number);
        Reason=uint8(Result);
        return Result==ETownCafeResult::Ok ? ETownDealAnswer::Later : ETownDealAnswer::No;
    };
    Desk.Settle=[this](ATownCharacterBase* Guest,const FTownDeal& Deal,bool bPaid)
    {
        if (!bPaid) return;
        ++Cups;
        if (const auto* Staff=Cast<ATownNPCCharacter>(Worker.Get())) Staff->Routine->Say(LOCTEXT("Enjoy","맛있게 마셔!"),Now()+5.);
        OnGuestPaid.Broadcast(Deal.Price);
        if (Guest) GetWorld()->GetSubsystem<UTownInteractionSubsystem>()->CancelFor(Guest);
    };
    Desk.Take=[this](ATownCharacterBase& Guest,const FTownDeal& Deal)
    {
        auto* Wallet=Guest.FindComponentByClass<UTownWalletComponent>();
        // Whoever has walked away in the meantime pays nothing.
        if (!TownCafe::Find(Deal.Item) || !Wallet || !IsOrdering(&Guest)) return false;
        if (!Wallet->Pay(Deal.Price))
        {
            Guest.Tell(Reason(ETownCafeResult::Poor),TEXT("Full"));
            return false;
        }
        Enjoy(Guest,Cast<ATownNPCCharacter>(Seen.Staff),Deal.Item,Deal.Price);
        return true;
    };
    Desk.Declined=[](ATownCharacterBase& Guest,uint8 Result)
    {
        if (const FText Words=Reason(ETownCafeResult(Result)); !Words.IsEmpty()) Guest.Tell(Words,TEXT("Full"));
    };
    Collection.InitializeDependency<UTownDealSubsystem>()->Register(CafeDesk,MoveTemp(Desk));
}

FText UTownCafeSubsystem::Reason(ETownCafeResult Result)
{
    switch (Result)
    {
    case ETownCafeResult::Poor: return NSLOCTEXT("TownShift","Poor","가진 돈으로는 조금 모자라요.");
    case ETownCafeResult::NoStock: return NSLOCTEXT("TownShift","NoStock","재료가 다 떨어졌어요.");
    case ETownCafeResult::Busy: return NSLOCTEXT("TownShift","NoSeat","앞 손님이 있어요. 조금만 기다려요.");
    default: return {};
    }
}

FTownCafeView UTownCafeSubsystem::View() const
{
    FTownCafeView Result;
    if (!Cafe.IsValid()) return Result;
    Result.Staff=Worker.Get();
    Result.bOrders=Worker.IsValid() && Cafe->OrderPoint->bEnabled;
    Result.Left=CupsLeft();
    for (int32 I=0;I<ATownCafe::Seats;++I) Result.Cups.Add(Cafe->Cup(I));
    for (const auto& Order : Tickets)
    {
        if (!Order.Buyer.IsValid()) continue;
        const float Poured=Order.Stage==ETownOrderStage::Pouring ? Fill(Worker.Get()) : Order.Fill;
        Result.Glasses.Add({Order.Buyer.Get(),Order.Drink,uint8(Order.Stage),uint8(FMath::RoundToInt32(Poured*100))});
    }
    return Result;
}

void UTownCafeSubsystem::Show(const FTownCafeView& View)
{
    if (!Cafe.IsValid()) return;
    for (int32 I=0;I<ATownCafe::Seats;++I)
    {
        const FName Cup=View.Cups.IsValidIndex(I) ? View.Cups[I] : NAME_None;
        if (Cup!=Cafe->Cup(I)) Cafe->SetCup(I,Cup);
    }
    bShown=true;
    Seen=View;
    Worker=View.Staff;
    Cafe->OrderPoint->bEnabled=View.bOrders && View.Staff;
    Tickets.Reset();
    for (const auto& Glass : View.Glasses)
    {
        auto& Order=Tickets.AddDefaulted_GetRef();
        Order.Id=Tickets.Num();
        Order.Buyer=Glass.Buyer;
        Order.Drink=Glass.Drink;
        Order.Stage=ETownOrderStage(Glass.Stage);
        Order.Fill=Glass.Fill/100.f;
    }
}

void UTownCafeSubsystem::Open(ATownCafe* Building)
{
    if (Cafe.IsValid() || !IsValid(Building)) return;
    Cafe=Building;
    Random.GenerateNewSeed();
    Building->Point->OnEnded.AddUniqueDynamic(this,&ThisClass::OnLeft);
}

void UTownCafeSubsystem::Close(ATownCafe* Building)
{
    if (Building!=Cafe.Get()) return;
    OnLeft(Worker.Get(),Building->Point,{},false);
    Building->Point->OnEnded.RemoveDynamic(this,&ThisClass::OnLeft);
    Tickets.Reset();
    Cafe.Reset();
}

void UTownCafeSubsystem::Deinitialize()
{
    GetWorld()->GetTimerManager().ClearTimer(Watch);
    if (auto* User=Worker.Get()) User->GetAbilitySystemComponent()->OnAbilityEnded.Remove(PourEnded);
    Tickets.Reset();
    Super::Deinitialize();
}

bool UTownCafeSubsystem::IsWorking(ATownCharacterBase* User) const
{
    if (!IsValid(User) || User!=Worker.Get() || !Cafe.IsValid()) return false;
    const auto* Actions=GetWorld()->GetSubsystem<UTownInteractionSubsystem>();
    return Actions->ActivePoint(User)==Cafe->Point && Actions->CheckActive(User)==ETownInteractionResult::Available;
}

const FTownOrder* UTownCafeSubsystem::Find(int32 Order) const
{
    return Tickets.FindByPredicate([&](const FTownOrder& T){ return T.Id==Order; });
}

FTownOrder* UTownCafeSubsystem::Edit(int32 Order)
{
    return Tickets.FindByPredicate([&](const FTownOrder& T){ return T.Id==Order; });
}

int32 UTownCafeSubsystem::CupsLeft() const { return bShown ? Seen.Left : Cafe.IsValid() ? Cafe->Stock->Left() : 0; }

bool UTownCafeSubsystem::IsVisiting(ATownCharacterBase* User) const
{
    if (!IsValid(User) || Worker.IsValid() || !Cafe.IsValid()) return false;
    const auto* Actions=GetWorld()->GetSubsystem<UTownInteractionSubsystem>();
    return Actions->ActivePoint(User)==Cafe->Point && Actions->CheckActive(User)==ETownInteractionResult::Available;
}

bool UTownCafeSubsystem::IsOrdering(ATownCharacterBase* User) const
{
    if (!IsValid(User) || User==Worker.Get() || !Cafe.IsValid() || (bShown ? !Worker.IsValid() : !IsWorking(Worker.Get()))) return false;
    const auto* Actions=GetWorld()->GetSubsystem<UTownInteractionSubsystem>();
    return Actions->ActivePoint(User)==Cafe->OrderPoint && Actions->CheckActive(User)==ETownInteractionResult::Available;
}

const FTownOrder* UTownCafeSubsystem::OrderOf(const ATownCharacterBase* User) const
{
    return Tickets.FindByPredicate([&](const FTownOrder& T){ return User && T.Buyer==User; });
}

ETownCafeResult UTownCafeSubsystem::Buy(ATownCharacterBase* User,FName Drink)
{
    using E=ETownCafeResult;
    const auto* Wanted=TownCafe::Find(Drink);
    const auto* Wallet=User ? User->FindComponentByClass<UTownWalletComponent>() : nullptr;
    if (!Wanted || !Wallet || !IsOrdering(User)) return E::Closed;
    if (OrderOf(User)) return E::Busy;
    if (!Wallet->CanPay(Wanted->Price)) return E::Poor;
    if (CupsLeft()<=0) return E::NoStock;
    if (!User->IsVisitor()) return Place(*User,Drink,0);
    FTownDeal Deal;
    Deal.Desk=CafeDesk;
    Deal.Item=Drink;
    return GetWorld()->GetSubsystem<UTownDealSubsystem>()->Ask(*User,Deal) ? E::Ok : E::Asked;
}

// The purse is looked at by whoever asks for the drink.
ETownCafeResult UTownCafeSubsystem::Place(ATownCharacterBase& User,FName Drink,int32 Deal)
{
    using E=ETownCafeResult;
    if (!TownCafe::Find(Drink) || !IsOrdering(&User)) return E::Closed;
    if (OrderOf(&User)) return E::Busy;
    if (Cafe->Stock->Left()<=0) return E::NoStock;
    // The free place closest to where the player happens to stand.
    int32 Place=INDEX_NONE;
    double Best=TNumericLimits<double>::Max();
    for (int32 I=0;I<ATownCafe::Seats;++I)
    {
        const double Away=FVector::DistSquared2D(User.GetActorLocation(),Cafe->CustomerSpot(I));
        if (Away>=Best || Tickets.ContainsByPredicate([&](const FTownOrder& T){ return T.Seat==I; })) continue;
        Best=Away;
        Place=I;
    }
    if (Place==INDEX_NONE) return E::Busy;
    auto& Order=Tickets.AddDefaulted_GetRef();
    Order.Id=++LastOrder;
    Order.Buyer=&User;
    Order.Deal=Deal;
    Order.Seat=Place;
    Order.Drink=Drink;
    Order.Stage=ETownOrderStage::Waiting;
    return E::Ok;
}

void UTownCafeSubsystem::CloseDesk()
{
    if (!Cafe.IsValid() || !Cafe->OrderPoint->bEnabled) return;
    Cafe->OrderPoint->bEnabled=false;
    auto* Actions=GetWorld()->GetSubsystem<UTownInteractionSubsystem>();
    for (auto It=GetWorld()->GetPlayerControllerIterator();It;++It)
    {
        auto* User=It->IsValid() ? (*It)->GetPawn<ATownCharacterBase>() : nullptr;
        if (User && Actions->ActivePoint(User)==Cafe->OrderPoint) Actions->CancelFor(User);
    }
}

bool UTownCafeSubsystem::Begin(ATownCharacterBase* Person)
{
    if (!IsVisiting(Person)) return false;
    Worker=Person;
    Cafe->OrderPoint->bEnabled=!Person->IsPlayerControlled();
    Cups=Earned=0;
    SpeakerName=Speech=FText::GetEmpty();
    FVector Place=Cafe->StaffSpot();
    Place.Z=Person->GetActorLocation().Z;
    Person->SetActorLocationAndRotation(Place,Cafe->GetActorRotation(),false,nullptr,ETeleportType::TeleportPhysics);
    auto* ASC=Person->GetAbilitySystemComponent();
    if (!ASC->FindAbilitySpecFromClass(UTownBrewAbility::StaticClass()))
        ASC->GiveAbility(FGameplayAbilitySpec(UTownBrewAbility::StaticClass(),1));
    PourEnded=ASC->OnAbilityEnded.AddUObject(this,&ThisClass::OnPourEnded);
    // Pay that did not fit into the purse last time.
    for (int32 I=Tickets.Num()-1;I>=0;--I)
        if (Tickets[I].Stage==ETownOrderStage::Unpaid && Tickets[I].Server==Person) Settle(Tickets[I]);
    NextInvite=Now();
    GetWorld()->GetTimerManager().SetTimer(Watch,this,&ThisClass::Look,.5f,true);
    Look();
    return true;
}

void UTownCafeSubsystem::OnLeft(AActor* User,UTownInteractionPoint* Point,FGuid Id,bool bCompleted)
{
    auto* Person=Worker.Get();
    if (User && User!=Person) return;
    GetWorld()->GetTimerManager().ClearTimer(Watch);
    if (Person)
    {
        auto* ASC=Person->GetAbilitySystemComponent();
        ASC->CancelAbility(GetMutableDefault<UTownBrewAbility>());
        ASC->OnAbilityEnded.Remove(PourEnded);
    }
    for (int32 I=Tickets.Num()-1;I>=0;--I)
    {
        const auto Order=Tickets[I];
        if (Order.Stage==ETownOrderStage::Unpaid) continue;
        if (auto* Guest=Order.Guest.Get(); Guest && Order.Stage!=ETownOrderStage::Coming)
            Guest->Routine->Say(LOCTEXT("Later","다음에 또 올게!"),Now()+4.);
        Drop(Order.Id,15.f);
    }
    CloseDesk();
    if (Person && Person->IsPlayerControlled() && Cups>0)
        GetWorld()->GetSubsystem<UTownFeedback>()->Notify(FText::Format(LOCTEXT("Done","{0}잔을 만들고 {1}|hpp(을,를) 벌었어요!"),
            Cups,UTownWalletComponent::Format(Earned)),TEXT("Catch"),TEXT("DrinkLatte"));
    if (Person && Cafe.IsValid() && !Person->IsPlayerControlled() && !Person->IsActorBeingDestroyed())
    {
        // Residents never find a way through the lane, so they step out in front.
        FVector Place=Cafe->CustomerSpot(1)+Cafe->GetActorForwardVector()*100.;
        Place.Z=Person->GetActorLocation().Z;
        Person->SetActorLocation(Place,false,nullptr,ETeleportType::TeleportPhysics);
    }
    Worker.Reset();
}

bool UTownCafeSubsystem::CanCome(const ATownNPCCharacter& Resident) const
{
    // Somebody on the way to the player's shop, or standing at its door, is left alone.
    return &Resident!=Worker.Get() && Resident.Routine->Errand()!=ETownErrand::Trade &&
        GetWorld()->GetSubsystem<UTownNeighborSubsystem>()->IsFree(Resident);
}

bool UTownCafeSubsystem::IsQuiet() const
{
    if (!Tickets.IsEmpty()) return false;
    for (const auto* Resident : GetWorld()->GetSubsystem<UTownNeighborSubsystem>()->Residents())
        if (CanCome(*Resident)) return false;
    return true;
}

int32 UTownCafeSubsystem::FreeSeat() const
{
    // The middle first, straight in front of the worker.
    for (const int32 Index : {1,0,2})
        if (!Tickets.ContainsByPredicate([&](const FTownOrder& T){ return T.Seat==Index && T.Stage!=ETownOrderStage::Unpaid; }))
            return Index;
    return INDEX_NONE;
}

FName UTownCafeSubsystem::Choose(const ATownNPCCharacter& Resident)
{
    if (Random.FRand()<.5f) return Favourite(Resident.Resident->Personality);
    return TownCafe::Menu()[Random.RandRange(0,TownCafe::Menu().Num()-1)].Id;
}

bool UTownCafeSubsystem::Invite()
{
    const int32 Seat=FreeSeat();
    if (Seat==INDEX_NONE) return false;
    const FVector Spot=Cafe->CustomerSpot(Seat);
    const auto Everyone=GetWorld()->GetSubsystem<UTownNeighborSubsystem>()->Residents();
    TArray<ATownNPCCharacter*> Pool;
    for (auto* Resident : Everyone)
    {
        const FName Id=Resident->Resident->Id;
        if (CanCome(*Resident) && Thirsty.FindRef(Id)<=Now() &&
            !Tickets.ContainsByPredicate([&](const FTownOrder& T){ return T.Resident==Id && T.Stage!=ETownOrderStage::Unpaid; }))
            Pool.Add(Resident);
    }
    Pool.Sort([&](const ATownNPCCharacter& A,const ATownNPCCharacter& B)
    {
        return FVector::DistSquared2D(A.GetActorLocation(),Spot)<FVector::DistSquared2D(B.GetActorLocation(),Spot);
    });
    auto* Routines=GetWorld()->GetSubsystem<UTownRoutineSubsystem>();
    for (auto* Resident : Pool)
    {
        // Somebody who has just finished a cup still stands there.
        const bool bTaken=Everyone.ContainsByPredicate([&](const ATownNPCCharacter* Other)
        {
            return Other!=Resident && !Other->Routine->IsInside() &&
                FVector::DistSquared2D(Other->GetActorLocation(),Spot)<FMath::Square(70.);
        });
        if (bTaken) return false;
        if (!Routines->SendTo(*Resident,ETownErrand::Cafe,Spot))
        {
            Thirsty.Add(Resident->Resident->Id,Now()+15.);
            continue;
        }
        auto& Order=Tickets.AddDefaulted_GetRef();
        Order.Id=++LastOrder;
        Order.Guest=Resident;
        Order.Resident=Resident->Resident->Id;
        Order.Name=Resident->Resident->DisplayName;
        Order.Seat=Seat;
        Order.Drink=Choose(*Resident);
        return true;
    }
    return false;
}

int32 UTownCafeSubsystem::Seat(ATownNPCCharacter& Resident,FName Drink)
{
    const int32 Place=FreeSeat();
    if (!Worker.IsValid() || !Cafe.IsValid() || Place==INDEX_NONE || !TownCafe::Find(Drink) ||
        !GetWorld()->GetSubsystem<UTownRoutineSubsystem>()->SendTo(Resident,ETownErrand::Cafe,Cafe->CustomerSpot(Place),true)) return 0;
    auto& Order=Tickets.AddDefaulted_GetRef();
    Order.Id=++LastOrder;
    Order.Guest=&Resident;
    Order.Resident=Resident.Resident->Id;
    Order.Name=Resident.Resident->DisplayName;
    Order.Seat=Place;
    Order.Drink=Drink;
    Arrive(Order);
    return LastOrder;
}

void UTownCafeSubsystem::Say(const FTownOrder& Order,FName Topic)
{
    auto* Guest=Order.Guest.Get();
    if (!Guest) return;
    SpeakerName=Order.Name;
    Speech=GetWorld()->GetSubsystem<UTownNeighborSubsystem>()->Line(*Guest,Worker.Get(),Topic);
}

void UTownCafeSubsystem::Arrive(FTownOrder& Order)
{
    Order.Stage=ETownOrderStage::Waiting;
    Say(Order,TownTopics::CafeOrder);
    if (Worker.IsValid() && Worker->IsPlayerControlled()) GetWorld()->GetSubsystem<UTownFeedback>()->Play(TEXT("Chat"));
}

void UTownCafeSubsystem::Look()
{
    auto* User=Worker.Get();
    if (!Cafe.IsValid() || !User) return;
    if (!IsWorking(User))
    {
        // Something moved the worker without ending the session.
        if (GetWorld()->GetSubsystem<UTownInteractionSubsystem>()->ActivePoint(User)==Cafe->Point)
            GetWorld()->GetSubsystem<UTownInteractionSubsystem>()->CancelFor(User);
        return;
    }
    Cafe->Stock->Refill(GetWorld()->GetSubsystem<UTownClockSubsystem>()->Quarter());
    TArray<int32,TInlineAllocator<4>> Gone;
    for (auto& Order : Tickets)
    {
        if (Order.Stage==ETownOrderStage::Unpaid) continue;
        if (Order.IsInPerson())
        {
            if (!IsOrdering(Order.Buyer.Get())) Gone.Add(Order.Id);
            continue;
        }
        auto* Guest=Order.Guest.Get();
        if (!Guest || Guest->Routine->Errand()!=ETownErrand::Cafe)
        {
            Gone.Add(Order.Id);
            continue;
        }
        if (Guest->Routine->Stance()==ETownStance::Walking && Order.Stage==ETownOrderStage::Coming) continue;
        if (Guest->Routine->Stance()!=ETownStance::Idle ||
            FVector::Dist2D(Guest->GetActorLocation(),Cafe->CustomerSpot(Order.Seat))>120.)
        {
            Gone.Add(Order.Id);
            continue;
        }
        if (Order.Stage==ETownOrderStage::Coming) Arrive(Order);
        // Nobody walks off while the worker is still here.
        Guest->Routine->SetDeadline(FMath::Max(Guest->Routine->Deadline(),Now()+10.));
    }
    for (const int32 Id : Gone) Drop(Id,20.f);

    int32 Open=0;
    for (const auto& Order : Tickets) Open+=Order.Stage==ETownOrderStage::Coming || Order.Stage==ETownOrderStage::Waiting;
    const bool bPlayer=User->IsPlayerControlled();
    if (Now()<NextInvite || Open>=ATownCafe::Seats || Cafe->Stock->Left()<=Open+(bPlayer ? 0 : KeptCups)) return;
    NextInvite=Now()+(!Invite() ? 1.5 : bPlayer ? Random.FRandRange(3.f,7.f) : Random.FRandRange(25.f,50.f));
}

void UTownCafeSubsystem::Drop(int32 Id,float Rest)
{
    const auto* Found=Find(Id);
    if (!Found) return;
    if (Found->Stage==ETownOrderStage::Pouring && Worker.IsValid())
        Worker->GetAbilitySystemComponent()->CancelAbility(GetMutableDefault<UTownBrewAbility>());
    const FTownOrder Order=*Find(Id);
    if (Cafe.IsValid())
    {
        Cafe->Stock->Release(Id);
        Cafe->SetCup(Order.Seat,NAME_None);
    }
    if (!Order.IsInPerson()) Thirsty.Add(Order.Resident,Now()+Rest);
    if (auto* Guest=Order.Guest.Get(); Guest && Guest->Routine->Errand()==ETownErrand::Cafe && Guest->Routine->Stance()==ETownStance::Idle)
        Guest->Routine->SetDeadline(Now()+Random.FRandRange(3.f,6.f));
    Tickets.RemoveAll([&](const FTownOrder& T){ return T.Id==Id; });
    // A guest waits for an answer.
    if (const auto* Buyer=Order.Buyer.Get(); Buyer && Order.Deal)
        GetWorld()->GetSubsystem<UTownDealSubsystem>()->Decline(*Buyer,Order.Deal,uint8(ETownCafeResult::Closed));
}

ETownCafeResult UTownCafeSubsystem::Brew(ATownCharacterBase* User,int32 Id,const FTownMix& Mix)
{
    using E=ETownCafeResult;
    if (!IsWorking(User)) return E::Closed;
    if (!Mix.IsReady()) return E::Unfinished;
    auto* Order=Edit(Id);
    if (!Order || Order->Stage!=ETownOrderStage::Waiting) return E::NoOrder;
    if (Tickets.ContainsByPredicate([](const FTownOrder& T){ return T.Stage==ETownOrderStage::Pouring; })) return E::Busy;
    if (!Cafe->Stock->Reserve(Id)) return E::NoStock;
    Order->Stage=ETownOrderStage::Pouring;
    Order->Made=Mix;
    Order->Fill=0;
    if (!User->GetAbilitySystemComponent()->TryActivateAbilityByClass(UTownBrewAbility::StaticClass()))
    {
        Cafe->Stock->Release(Id);
        if (auto* Same=Edit(Id)) Same->Stage=ETownOrderStage::Waiting;
        return E::Busy;
    }
    if (User->IsPlayerControlled()) GetWorld()->GetSubsystem<UTownFeedback>()->Play(TEXT("Pour"));
    return E::Ok;
}

float UTownCafeSubsystem::Fill(const ATownCharacterBase* User) const
{
    if (bShown)
    {
        const auto* Glass=Tickets.FindByPredicate([](const FTownOrder& T){ return T.Stage==ETownOrderStage::Pouring; });
        return Glass ? Glass->Fill : 0.f;
    }
    const auto* Spec=User ? User->GetAbilitySystemComponent()->FindAbilitySpecFromClass(UTownBrewAbility::StaticClass()) : nullptr;
    const auto* Ability=Spec ? Cast<UTownBrewAbility>(Spec->GetPrimaryInstance()) : nullptr;
    return Ability ? Ability->Fill() : 0.f;
}

bool UTownCafeSubsystem::StopPouring(ATownCharacterBase* User)
{
    if (!IsWorking(User)) return false;
    const auto* Spec=User->GetAbilitySystemComponent()->FindAbilitySpecFromClass(UTownBrewAbility::StaticClass());
    auto* Ability=Spec ? Cast<UTownBrewAbility>(Spec->GetPrimaryInstance()) : nullptr;
    if (!Ability || !Ability->IsActive()) return false;
    Ability->Stop();
    return true;
}

void UTownCafeSubsystem::OnPourEnded(const FAbilityEndedData& Data)
{
    const auto* Ability=Cast<UTownBrewAbility>(Data.AbilityThatEnded);
    if (!Ability || !Cafe.IsValid()) return;
    auto* Order=Tickets.FindByPredicate([](const FTownOrder& T){ return T.Stage==ETownOrderStage::Pouring; });
    if (!Order) return;
    if (Data.bWasCancelled || !Cafe->Stock->Commit(Order->Id))
    {
        Cafe->Stock->Release(Order->Id);
        Order->Stage=ETownOrderStage::Waiting;
        return;
    }
    Order->Fill=Ability->Fill();
    Order->Stage=ETownOrderStage::Ready;
    Cafe->SetCup(Order->Seat,TownCafe::Art(Order->Made));
    if (Worker.IsValid() && Worker->IsPlayerControlled())
        GetWorld()->GetSubsystem<UTownFeedback>()->Play(TownCafe::IsNeat(Order->Fill) ? TEXT("Serve") : TEXT("Equip"));
}

ETownCafeResult UTownCafeSubsystem::Serve(ATownCharacterBase* User,int32 Id)
{
    if (!IsWorking(User)) return ETownCafeResult::Closed;
    auto* Order=Edit(Id);
    if (!Order) return ETownCafeResult::NoOrder;
    if (Order->Stage==ETownOrderStage::Unpaid) return Settle(*Order);
    if (Order->Stage!=ETownOrderStage::Ready) return ETownCafeResult::NoOrder;
    if (Order->IsInPerson()) return Sell(FTownOrder(*Order));

    // From here on the cup is with the customer. Only the pay can be tried again.
    Order->Stage=ETownOrderStage::Unpaid;
    Order->Server=User;
    ++Cups;
    Cafe->SetCup(Order->Seat,NAME_None);
    Thirsty.Add(Order->Resident,Now()+Random.FRandRange(70.f,110.f));
    const bool bRight=Order->Made==TownCafe::Find(Order->Drink)->Mix;
    if (auto* Record=User->FindComponentByClass<UTownWorkRecordComponent>())
        Record->Served(Order->Resident,TownCafe::IsNeat(Order->Fill));
    if (auto* Bond=User->FindComponentByClass<UTownFriendshipComponent>())
        Bond->Talk(Order->Resident,GetWorld()->GetSubsystem<UTownClockSubsystem>()->Quarter(),false);
    Say(*Order,bRight ? TownTopics::CafeServed : TownTopics::CafeWrong);
    if (auto* Guest=Order->Guest.Get())
    {
        Guest->Routine->Say(bRight ? LOCTEXT("Yum","맛있다!") : LOCTEXT("Hm","응? 이것도 좋네!"),Now()+5.);
        Guest->Routine->SetDeadline(Now()+Random.FRandRange(4.f,7.f));
    }
    return Settle(*Order);
}

ETownCafeResult UTownCafeSubsystem::Sell(const FTownOrder& Order)
{
    auto* Buyer=Order.Buyer.Get();
    auto* Wallet=Buyer ? Buyer->FindComponentByClass<UTownWalletComponent>() : nullptr;
    const auto* Drink=TownCafe::Find(Order.Drink);
    // Gone before any coin moves, so a listener of the purse cannot be charged twice for one cup.
    if (auto* Same=Edit(Order.Id)) Same->Deal=0;
    Drop(Order.Id,0);
    if (Order.Deal)
    {
        auto* Deals=GetWorld()->GetSubsystem<UTownDealSubsystem>();
        FTownDeal Deal;
        Deal.Number=Order.Deal;
        Deal.Desk=CafeDesk;
        Deal.Item=Order.Drink;
        Deal.Quantity=1;
        Deal.Price=Drink->Price;
        if (!Buyer) return ETownCafeResult::Closed;
        if (IsOrdering(Buyer)) Deals->Bill(*Buyer,Deal);
        else Deals->Decline(*Buyer,Order.Deal,uint8(ETownCafeResult::Closed));
        // Nothing is in the till before the guest has paid.
        return ETownCafeResult::Asked;
    }
    if (!IsOrdering(Buyer) || !Wallet || !Wallet->Pay(Drink->Price)) return ETownCafeResult::Poor;
    ++Cups;
    const auto* Staff=Cast<ATownNPCCharacter>(Worker.Get());
    if (Staff) Staff->Routine->Say(LOCTEXT("Enjoy","맛있게 마셔!"),Now()+5.);
    Enjoy(*Buyer,Staff,Order.Drink,Drink->Price);
    GetWorld()->GetSubsystem<UTownInteractionSubsystem>()->CancelFor(Buyer);
    return ETownCafeResult::Ok;
}

// On the computer of whoever drinks it, where their friendships and their screen are.
void UTownCafeSubsystem::Enjoy(ATownCharacterBase& Buyer,const ATownNPCCharacter* Staff,FName Drink,int32 Price)
{
    if (auto* Bond=Buyer.FindComponentByClass<UTownFriendshipComponent>(); Bond && Staff && Staff->Resident)
    {
        if (Buyer.IsVisitor()) Bond->TalkAway(Staff->Resident->Id,false);
        else Bond->Talk(Staff->Resident->Id,GetWorld()->GetSubsystem<UTownClockSubsystem>()->Quarter(),false);
    }
    const auto* Menu=TownCafe::Find(Drink);
    GetWorld()->GetSubsystem<UTownFeedback>()->Notify(FText::Format(LOCTEXT("Drunk","{0} 한 잔 마셨어요.  -{1}"),
        Menu->Name,UTownWalletComponent::Format(Price)),TEXT("Serve"),TownCafe::Art(Menu->Mix));
}

ETownCafeResult UTownCafeSubsystem::Settle(FTownOrder& Order)
{
    auto* User=Order.Server.Get();
    auto* Wallet=User ? User->FindComponentByClass<UTownWalletComponent>() : nullptr;
    const int32 Pay=TownCafe::Pay(*TownCafe::Find(Order.Drink),Order.Made,Order.Fill);
    const bool bTip=TownCafe::IsNeat(Order.Fill);
    const int32 Id=Order.Id;
    if (Wallet)
    {
        if (!Wallet->CanEarn(Pay)) return ETownCafeResult::PurseFull;
        // Removed first, so no listener of the purse can be paid twice for one order.
        const FName Icon=TownCafe::Art(Order.Made);
        Tickets.RemoveAll([&](const FTownOrder& T){ return T.Id==Id; });
        verify(Wallet->Earn(Pay));
        Earned+=Pay;
        if (User->IsPlayerControlled())
            GetWorld()->GetSubsystem<UTownFeedback>()->Notify(FText::Format(bTip ? LOCTEXT("Tip","{0} 받았어요. 딱 맞게 따랐네요!") :
                LOCTEXT("Paid","{0} 받았어요."),UTownWalletComponent::Format(Pay)),TEXT("Coin"),Icon);
    }
    else Tickets.RemoveAll([&](const FTownOrder& T){ return T.Id==Id; });
    return ETownCafeResult::Ok;
}
#undef LOCTEXT_NAMESPACE
