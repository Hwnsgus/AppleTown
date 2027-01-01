#include "Business/Startup/TownBusinessSubsystem.h"
#include "AbilitySystemComponent.h"
#include "Business/Cafe/TownCafeStockComponent.h"
#include "Business/Cafe/TownCafeSubsystem.h"
#include "Business/Employment/TownStaffComponent.h"
#include "Business/Startup/TownBusinessComponent.h"
#include "Business/Startup/TownLedgerComponent.h"
#include "Business/Startup/TownServeAbility.h"
#include "Business/Startup/TownTrades.h"
#include "Core/Audio/TownFeedback.h"
#include "Core/Character/TownCharacterBase.h"
#include "Core/GAS/TownInteractAbility.h"
#include "Core/Interaction/TownInteractionPoint.h"
#include "Core/Interaction/TownInteractionSubsystem.h"
#include "Core/Inventory/TownItems.h"
#include "Core/Time/TownClockSubsystem.h"
#include "Core/Trade/TownDealSubsystem.h"
#include "Core/Wallet/TownWalletComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "NPC/Character/TownNPCCharacter.h"
#include "NPC/Dialogue/TownDialogue.h"
#include "NPC/Personality/TownResidentData.h"
#include "NPC/Schedule/TownRoutineSubsystem.h"
#include "NPC/TownNeighborSubsystem.h"
#include "Object/Building/TownCounter.h"
#include "Object/Building/TownDoor.h"
#include "Player/Friendship/TownFriendshipComponent.h"
#include "TimerManager.h"
#include "Town/Decoration/TownDecorationSubsystem.h"
#include "Town/Environment/TownGrid.h"
#include "Town/Housing/TownRoomSubsystem.h"

#define LOCTEXT_NAMESPACE "TownBusiness"

const FName UTownBusinessSubsystem::Hall(TEXT("Business"));

namespace
{
constexpr float Patience=40.f;
constexpr float Farewell=2.6f;
const FName StoreDesk(TEXT("Store"));

template<typename T>
T* Part(const ATownCharacterBase* User) { return User ? User->FindComponentByClass<T>() : nullptr; }

// The counter stands in the second row, with a lane behind it and a row of customers in front.
TSet<FIntPoint> CounterCells(const FIntPoint& Size)
{
    TSet<FIntPoint> Cells;
    for (int32 X=Size.X/2-2;X<Size.X/2+2;++X) for (int32 Y=0;Y<3;++Y) Cells.Add({X,Y});
    return Cells;
}
}

double UTownBusinessSubsystem::Now() const { return GetWorld()->GetTimeSeconds(); }

void UTownBusinessSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
    auto* Rooms=Collection.InitializeDependency<UTownRoomSubsystem>();
    // Furniture leaves the room first.
    Collection.InitializeDependency<UTownDecorationSubsystem>();
    Rooms->OnOccupied.AddUObject(this,&ThisClass::OnOccupied);
    Rooms->OnEmptied.AddUObject(this,&ThisClass::OnEmptied);
    // Customers soon notice that the owner has come in.
    Rooms->OnEntered.AddWeakLambda(this,[this](FName Address){ if (Address==Hall) NextInvite=FMath::Min(NextInvite,Now()+3.); });
    Random.GenerateNewSeed();
    OpenDesk(Collection);
}

// ---- Guests from other islands

void UTownBusinessSubsystem::OpenDesk(FSubsystemCollectionBase& Collection)
{
    FTownDesk Desk;
    Desk.Hold=[this](ATownCharacterBase& Guest,FTownDeal& Deal,uint8& Reason)
    {
        using E=ETownBusinessResult;
        const auto* Business=Part<UTownBusinessComponent>(Owner.Get());
        auto* Shelf=Part<UTownCafeStockComponent>(Owner.Get());
        const auto* Good=Business && Business->Sells(Deal.Item) ? TownTrades::FindGood(Business->Get().Trade,Deal.Item) : nullptr;
        if (!bOpen || !Shelf || !IsBrowsing(&Guest)) Reason=uint8(E::Closed);
        else if (!Good || !Shelf->Reserve(LastSale+1)) Reason=uint8(E::NoStock);
        else
        {
            Deal.Ticket=++LastSale;
            Deal.Quantity=1;
            Deal.Price=Good->Price;
            return ETownDealAnswer::Ready;
        }
        return ETownDealAnswer::No;
    };
    Desk.Settle=[this](ATownCharacterBase* Guest,const FTownDeal& Deal,bool bPaid)
    {
        auto* Shelf=Part<UTownCafeStockComponent>(Owner.Get());
        auto* Ledger=Part<UTownLedgerComponent>(Owner.Get());
        if (!Shelf || !Ledger) return;
        if (!bPaid)
        {
            Shelf->Release(Deal.Ticket);
            return;
        }
        Shelf->Commit(Deal.Ticket);
        // Even when the shop has closed since. What is in the till waits there for the owner.
        const int32 Cost=TownTrades::Cost(Deal.Price);
        ++Settlement.Sold;
        Settlement.Sales+=Deal.Price;
        Settlement.Cost+=Cost;
        if (IsWatched()) GetWorld()->GetSubsystem<UTownFeedback>()->Play(TEXT("Coin"));
        Ledger->Sell(Deal.Price,Cost);
    };
    Desk.Take=[this](ATownCharacterBase& Guest,const FTownDeal& Deal)
    {
        auto* Wallet=Part<UTownWalletComponent>(&Guest);
        const auto* Good=TownTrades::FindGood(Window.Trade,Deal.Item);
        if (!Wallet || !Good || !IsBrowsing(&Guest)) return false;
        if (!Wallet->Pay(Deal.Price))
        {
            Guest.Tell(NSLOCTEXT("TownVisit","Poor","가진 돈으로는 조금 모자라요."),TEXT("Full"));
            return false;
        }
        Guest.Tell(FText::Format(LOCTEXT("Enjoyed","{0}|hpp(을,를) 샀어요. 정말 마음에 들어요!  -{1}"),Good->Name,
            UTownWalletComponent::Format(Deal.Price)),TEXT("Coin"),Good->Icon);
        return true;
    };
    Desk.Declined=[](ATownCharacterBase& Guest,uint8 Result)
    {
        Guest.Tell(ETownBusinessResult(Result)==ETownBusinessResult::NoStock ? LOCTEXT("SoldOut","준비한 물건이 다 팔렸어요.") :
            LOCTEXT("NotOpen","지금은 장사를 쉬고 있어요."),TEXT("Full"));
    };
    Collection.InitializeDependency<UTownDealSubsystem>()->Register(StoreDesk,MoveTemp(Desk));
}

bool UTownBusinessSubsystem::IsBrowsing(ATownCharacterBase* User) const
{
    if (!IsValid(User) || !Stand.IsValid() || !User->IsVisitor()) return false;
    const auto* Actions=GetWorld()->GetSubsystem<UTownInteractionSubsystem>();
    return Actions->ActivePoint(User)==Stand->Point && Actions->CheckActive(User)==ETownInteractionResult::Available;
}

ETownBusinessResult UTownBusinessSubsystem::Buy(ATownCharacterBase* User,FName Good)
{
    using E=ETownBusinessResult;
    const auto* Wallet=Part<UTownWalletComponent>(User);
    const auto* Spec=TownTrades::FindGood(Window.Trade,Good);
    if (!Wallet || !Spec || !IsBrowsing(User)) return E::NotHere;
    if (!Window.bOpen) return E::Closed;
    if (Window.Left<=0 || !Window.Menu.Contains(Good)) return E::NoStock;
    if (!Wallet->CanPay(Spec->Price)) return E::Poor;
    FTownDeal Deal;
    Deal.Desk=StoreDesk;
    Deal.Item=Good;
    return GetWorld()->GetSubsystem<UTownDealSubsystem>()->Ask(*User,Deal) ? E::Ok : E::Asked;
}

FTownStoreView UTownBusinessSubsystem::View() const
{
    FTownStoreView Result;
    const auto* Business=Part<UTownBusinessComponent>(Owner.Get());
    if (!Business || !Business->IsFounded()) return Result;
    Result.Trade=Business->Get().Trade;
    Result.Menu=Business->Get().Menu;
    Result.bOpen=bOpen;
    Result.Left=StockLeft();
    Result.Goods=OnCounter;
    return Result;
}

void UTownBusinessSubsystem::Show(const FTownStoreView& View)
{
    Window=View;
    for (int32 I=0;I<ATownCounter::Seats;++I)
    {
        const FName Good=View.Goods.IsValidIndex(I) ? View.Goods[I] : NAME_None;
        if (!OnCounter.IsValidIndex(I) || OnCounter[I]!=Good) ShowGood(I,Good);
    }
}

FName UTownBusinessSubsystem::TradeHere() const
{
    const auto* Business=Part<UTownBusinessComponent>(Owner.Get());
    return Business ? Business->Get().Trade : Window.Trade;
}

void UTownBusinessSubsystem::Deinitialize()
{
    GetWorld()->GetTimerManager().ClearTimer(Watch);
    if (auto* Rooms=GetWorld()->GetSubsystem<UTownRoomSubsystem>())
    {
        Rooms->OnOccupied.RemoveAll(this);
        Rooms->OnEmptied.RemoveAll(this);
        Rooms->OnEntered.RemoveAll(this);
    }
    for (auto& Entry : Hands)
        if (auto* Worker=Entry.Key.Get()) Worker->GetAbilitySystemComponent()->OnAbilityEnded.Remove(Entry.Value);
    Hands.Reset();
    Tickets.Reset();
    Super::Deinitialize();
}

bool UTownBusinessSubsystem::IsAtShop(const ATownCharacterBase* User) const
{
    const auto* Rooms=GetWorld()->GetSubsystem<UTownRoomSubsystem>();
    return IsValid(User) && User->IsPlayerControlled() && !User->IsVisitor() && Rooms->CurrentAddress()==Hall && !Rooms->IsChangingRooms();
}

bool UTownBusinessSubsystem::IsVisible() const
{
    return Stand.IsValid() && GetWorld()->GetSubsystem<UTownRoomSubsystem>()->IsOccupied(Hall);
}

bool UTownBusinessSubsystem::IsWatched() const
{
    return Stand.IsValid() && GetWorld()->GetSubsystem<UTownRoomSubsystem>()->CurrentAddress()==Hall;
}

FText UTownBusinessSubsystem::Sign() const
{
    const auto* Business=Part<UTownBusinessComponent>(Owner.Get());
    return Business && Business->IsFounded() ? FText::FromString(Business->Get().Name) : Shown;
}

void UTownBusinessSubsystem::Show(const FText& Name)
{
    Shown=Name;
    if (auto* Door=Front()) Door->Point->DisplayName=Shown.IsEmpty() ? GetDefault<ATownDoor>()->Point->DisplayName : Shown;
    if (!Shown.IsEmpty()) Build();
    else if (Stand.IsValid())
    {
        Stand->Destroy();
        Stand.Reset();
    }
}

ATownDoor* UTownBusinessSubsystem::Front() const
{
    for (TActorIterator<ATownDoor> It(GetWorld());It;++It) if (!It->bExit && It->Address==Hall) return *It;
    return nullptr;
}

ATownNPCCharacter* UTownBusinessSubsystem::Person(FName Resident) const
{
    for (auto* Someone : GetWorld()->GetSubsystem<UTownNeighborSubsystem>()->Residents())
        if (Someone->Resident->Id==Resident) return Someone;
    return nullptr;
}

const FTownSale* UTownBusinessSubsystem::Find(int32 Sale) const
{
    return Tickets.FindByPredicate([&](const FTownSale& T){ return T.Id==Sale; });
}

FTownSale* UTownBusinessSubsystem::Edit(int32 Sale)
{
    return Tickets.FindByPredicate([&](const FTownSale& T){ return T.Id==Sale; });
}

int32 UTownBusinessSubsystem::StockLeft() const
{
    const auto* Shelf=Part<UTownCafeStockComponent>(Owner.Get());
    return Shelf ? Shelf->Left() : 0;
}

// ---- Founding

ETownBusinessResult UTownBusinessSubsystem::Found(ATownCharacterBase* User,FName Trade,const FString& Name)
{
    using E=ETownBusinessResult;
    auto* Business=Part<UTownBusinessComponent>(User);
    if (!Business || !User->IsPlayerControlled() || User->IsVisitor()) return E::NotHere;
    if (bOpen) return E::Open;
    if (GetWorld()->GetSubsystem<UTownRoomSubsystem>()->IsChangingRooms()) return E::Busy;
    if (!TownTrades::Find(Trade) || UTownBusinessComponent::CleanName(Name).IsEmpty()) return E::BadPlan;
    if (!Business->IsFounded())
    {
        auto* Layout=GetWorld()->GetSubsystem<UTownDecorationSubsystem>();
        const auto Result=Layout->TakeFrom(User,Hall,CounterCells(Layout->RoomSize(Hall)));
        if (Result!=ETownEditResult::Ok) return Result==ETownEditResult::NoSpace ? E::BagFull : E::Busy;
    }
    if (!Business->Found(Trade,Name)) return E::BadPlan;
    Adopt(User);
    return E::Ok;
}

void UTownBusinessSubsystem::Adopt(ATownCharacterBase* User)
{
    const auto* Business=Part<UTownBusinessComponent>(User);
    if (!Business) return;
    if (!Business->IsFounded())
    {
        // A save from before the shop was loaded over a running village.
        if (Owner.Get()!=User) return;
        Finish();
        if (Stand.IsValid()) Stand->Destroy();
        Owner.Reset();
        GetWorld()->GetSubsystem<UTownDecorationSubsystem>()->SetFixture(Hall,{});
        if (auto* Door=Front()) Door->Point->DisplayName=GetDefault<ATownDoor>()->Point->DisplayName;
        return;
    }
    Owner=User;
    if (auto* Door=Front()) Door->Point->DisplayName=FText::FromString(Business->Get().Name);
    Build();
}

void UTownBusinessSubsystem::Build()
{
    auto* Rooms=GetWorld()->GetSubsystem<UTownRoomSubsystem>();
    auto* Grid=Rooms->GridOf(Hall);
    if ((!Owner.IsValid() && Shown.IsEmpty()) || !Grid || Stand.IsValid()) return;
    auto* Layout=GetWorld()->GetSubsystem<UTownDecorationSubsystem>();
    const FIntPoint Size=Grid->Dimensions;
    Layout->SetFixture(Hall,CounterCells(Size));
    const FVector Middle=(Grid->CellCenter({Size.X/2-1,1})+Grid->CellCenter({Size.X/2,1}))*.5;
    // Whoever stands there steps in front of the new counter.
    for (auto It=GetWorld()->GetPlayerControllerIterator();It;++It)
    {
        APawn* Somebody=It->IsValid() ? (*It)->GetPawn().Get() : nullptr;
        const FVector Offset=Somebody ? Somebody->GetActorLocation()-Middle : FVector(1000,0,0);
        if (FMath::Abs(Offset.X)<90. && FMath::Abs(Offset.Y)<200.)
            Somebody->SetActorLocation(FVector(Middle.X-150.,Middle.Y,Somebody->GetActorLocation().Z),false,nullptr,ETeleportType::TeleportPhysics);
    }
    FActorSpawnParameters Params;
    // Unloads together with the room.
    Params.OverrideLevel=Grid->GetLevel();
    Params.ObjectFlags|=RF_Transient;
    Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    Stand=GetWorld()->SpawnActor<ATownCounter>(Middle,FRotator(0,180,0),Params);
    if (Stand.IsValid())
        if (auto* Finish=Layout->RoomFinish()) Stand->Model->SetMaterial(0,Finish);
    // Whatever guests already know to be there.
    if (Stand.IsValid() && !Owner.IsValid())
        for (int32 I=0;I<OnCounter.Num();++I) ShowGood(I,OnCounter[I]);
}

// ---- Opening hours

ETownBusinessResult UTownBusinessSubsystem::Open(ATownCharacterBase* User)
{
    using E=ETownBusinessResult;
    const auto* Business=Part<UTownBusinessComponent>(User);
    if (!Business || !IsAtShop(User)) return E::NotHere;
    if (!Business->IsFounded() || !IsOwner(User)) return E::NotFounded;
    if (bOpen) return E::Open;
    Build();
    if (!Stand.IsValid()) return E::NotHere;
    const auto* Clock=GetWorld()->GetSubsystem<UTownClockSubsystem>();
    bOpen=true;
    Settlement={};
    Worked.Reset();
    SpeakerName=Speech=FText::GetEmpty();
    Today=Clock->Day();
    Part<UTownLedgerComponent>(User)->Turn(Today);
    Part<UTownCafeStockComponent>(User)->Refill(Clock->Quarter());
    GetWorld()->GetSubsystem<UTownInteractionSubsystem>()->CancelFor(User);
    FVector Behind=Stand->StaffSpot(0);
    Behind.Z=User->GetActorLocation().Z;
    User->SetActorLocationAndRotation(Behind,Stand->GetActorRotation(),false,nullptr,ETeleportType::TeleportPhysics);
    Employ(*User);
    Attend();
    NextInvite=Now()+1.5;
    GetWorld()->GetTimerManager().SetTimer(Watch,this,&ThisClass::Look,.5f,true);
    return E::Ok;
}

ETownBusinessResult UTownBusinessSubsystem::Close(ATownCharacterBase* User)
{
    if (!bOpen) return ETownBusinessResult::Closed;
    if (!IsOwner(User)) return ETownBusinessResult::NotFounded;
    Finish();
    return Settlement.bKept ? ETownBusinessResult::PurseFull : ETownBusinessResult::Ok;
}

void UTownBusinessSubsystem::Finish()
{
    if (!bOpen) return;
    // First, so nothing that ends below can sell or invite again.
    bOpen=false;
    GetWorld()->GetTimerManager().ClearTimer(Watch);
    for (int32 I=Tickets.Num()-1;I>=0;--I)
        if (Tickets.IsValidIndex(I)) Drop(Tickets[I].Id,20.f);
    Tickets.Reset();
    PayWages();
    for (const FName Id : TArray<FName>(Duty))
        if (auto* Resident=Person(Id)) SendHome(*Resident);
    Duty.Reset();
    TArray<TWeakObjectPtr<ATownCharacterBase>> Workers;
    Hands.GetKeys(Workers);
    for (const auto& Worker : Workers) if (Worker.IsValid()) Dismiss(*Worker);
    Hands.Reset();
    if (Owner.IsValid()) Collect(Owner.Get());
}

ETownBusinessResult UTownBusinessSubsystem::Collect(ATownCharacterBase* User)
{
    using E=ETownBusinessResult;
    if (bOpen) return E::Open;
    auto* Ledger=Part<UTownLedgerComponent>(User);
    auto* Wallet=Part<UTownWalletComponent>(User);
    if (!IsOwner(User) || !Ledger || !Wallet) return E::NotFounded;
    const int32 Till=Ledger->Get().Till;
    Settlement.bKept=!Wallet->CanEarn(Till);
    if (Settlement.bKept) return E::PurseFull;
    if (Till<=0) return E::Ok;
    // Emptied first, so no listener of the purse can collect it twice.
    Settlement.Income=Ledger->Collect();
    verify(Wallet->Earn(Settlement.Income));
    return E::Ok;
}

void UTownBusinessSubsystem::PayWages()
{
    auto* Staff=Part<UTownStaffComponent>(Owner.Get());
    auto* Ledger=Part<UTownLedgerComponent>(Owner.Get());
    if (!Staff || !Ledger || Ledger->Get().Day!=Today || Ledger->Get().Sold<=0) return;
    for (const auto& Contract : TArray<FTownContract>(Staff->Contracts()))
        if (Worked.Contains(Contract.Resident) && Staff->MarkPaid(Contract.Resident,Today))
            Settlement.Wages+=Ledger->PayWage(Contract.Wage);
}

// ---- Staff

void UTownBusinessSubsystem::Employ(ATownCharacterBase& Worker)
{
    if (Hands.Contains(&Worker)) return;
    auto* ASC=Worker.GetAbilitySystemComponent();
    if (!ASC->FindAbilitySpecFromClass(UTownServeAbility::StaticClass()))
        ASC->GiveAbility(FGameplayAbilitySpec(UTownServeAbility::StaticClass(),1));
    Hands.Add(&Worker,ASC->OnAbilityEnded.AddUObject(this,&ThisClass::OnServed));
}

void UTownBusinessSubsystem::Dismiss(ATownCharacterBase& Worker)
{
    auto* ASC=Worker.GetAbilitySystemComponent();
    ASC->CancelAbility(GetMutableDefault<UTownServeAbility>());
    if (const auto* Handle=Hands.Find(&Worker)) ASC->OnAbilityEnded.Remove(*Handle);
    Hands.Remove(&Worker);
}

void UTownBusinessSubsystem::Place(ATownNPCCharacter& Resident,int32 Side)
{
    auto* Routines=GetWorld()->GetSubsystem<UTownRoutineSubsystem>();
    if (IsVisible())
    {
        const FVector Spot=Stand->StaffSpot(Side);
        Routines->StepIn(Resident,&Spot,Stand->GetActorRotation(),TownTopics::StaffWork);
    }
    else Routines->StepIn(Resident,nullptr,Resident.GetActorRotation(),TownTopics::StaffWork);
}

void UTownBusinessSubsystem::SendHome(ATownNPCCharacter& Resident)
{
    GetWorld()->GetSubsystem<UTownInteractionSubsystem>()->CancelFor(&Resident);
    GetWorld()->GetSubsystem<UTownRoutineSubsystem>()->StepOut(Resident,Hall);
}

void UTownBusinessSubsystem::Attend()
{
    const auto* Staff=Part<UTownStaffComponent>(Owner.Get());
    if (!Staff) return;
    const auto Phase=GetWorld()->GetSubsystem<UTownClockSubsystem>()->Phase();
    for (int32 I=Duty.Num()-1;I>=0;--I)
    {
        auto* Resident=Person(Duty[I]);
        if (Resident && Staff->Find(Duty[I]) && UTownRoutineSubsystem::IsAwake(Resident->Resident->Personality,Phase) &&
            Resident->Routine->Stance()==ETownStance::Away) continue;
        Duty.RemoveAt(I);
        if (!Resident) continue;
        Dismiss(*Resident);
        SendHome(*Resident);
    }
    for (int32 I=0;I<Staff->Contracts().Num();++I)
    {
        const FName Id=Staff->Contracts()[I].Resident;
        auto* Resident=Person(Id);
        if (!Resident || Duty.Contains(Id) || !UTownRoutineSubsystem::IsAwake(Resident->Resident->Personality,Phase)) continue;
        // Let them finish a chat, a cup or a visit at home first.
        if (Resident->Routine->HasGuest() || Resident->Routine->Stance()==ETownStance::Away ||
            Resident->GetAbilitySystemComponent()->HasMatchingGameplayTag(TownTags::Talking) ||
            GetWorld()->GetSubsystem<UTownCafeSubsystem>()->Orders().ContainsByPredicate([&](const FTownOrder& O){ return O.Resident==Id; })) continue;
        Duty.Add(Id);
        Worked.Add(Id);
        Employ(*Resident);
        Place(*Resident,I+1);
    }
}

// ---- Customers

bool UTownBusinessSubsystem::CanCome(const ATownNPCCharacter& Resident) const
{
    const FName Id=Resident.Resident->Id;
    const auto* Staff=Part<UTownStaffComponent>(Owner.Get());
    return !(Staff && Staff->Find(Id)) && GetWorld()->GetSubsystem<UTownNeighborSubsystem>()->IsFree(Resident) &&
        !GetWorld()->GetSubsystem<UTownCafeSubsystem>()->Orders().ContainsByPredicate([&](const FTownOrder& O){ return O.Resident==Id; });
}

bool UTownBusinessSubsystem::IsQuiet() const
{
    if (!Tickets.IsEmpty()) return false;
    for (const auto* Resident : GetWorld()->GetSubsystem<UTownNeighborSubsystem>()->Residents())
        if (CanCome(*Resident)) return false;
    return true;
}

int32 UTownBusinessSubsystem::FreeSeat() const
{
    for (const int32 Index : {1,0,2})
        if (!Tickets.ContainsByPredicate([&](const FTownSale& T){ return T.Seat==Index; })) return Index;
    return INDEX_NONE;
}

FName UTownBusinessSubsystem::Choose(const ATownNPCCharacter& Resident)
{
    const auto& Plan=Part<UTownBusinessComponent>(Owner.Get())->Get();
    const auto& Goods=TownTrades::Find(Plan.Trade)->Goods;
    // Every personality has a favourite, as long as it is on the menu.
    const FName Favourite=Goods[int32(Resident.Resident->Personality)%Goods.Num()].Id;
    if (Plan.Menu.Contains(Favourite) && Random.FRand()<.5f) return Favourite;
    return Plan.Menu[Random.RandRange(0,Plan.Menu.Num()-1)];
}

bool UTownBusinessSubsystem::Invite()
{
    const int32 Seat=FreeSeat();
    const auto* Door=Front();
    if (Seat==INDEX_NONE || !Door) return false;
    TArray<ATownNPCCharacter*> Pool;
    for (auto* Resident : GetWorld()->GetSubsystem<UTownNeighborSubsystem>()->Residents())
        if (CanCome(*Resident) && Resting.FindRef(Resident->Resident->Id)<=Now() &&
            !Tickets.ContainsByPredicate([&](const FTownSale& T){ return T.Resident==Resident->Resident->Id; })) Pool.Add(Resident);
    while (!Pool.IsEmpty())
    {
        const int32 Pick=Random.RandRange(0,Pool.Num()-1);
        auto* Resident=Pool[Pick];
        Pool.RemoveAt(Pick);
        // From inside the shop nobody sees the walk, so the owner does not have to wait for it.
        if (!GetWorld()->GetSubsystem<UTownRoutineSubsystem>()->SendTo(*Resident,ETownErrand::Trade,Door->Landing(),IsWatched()))
        {
            Resting.Add(Resident->Resident->Id,Now()+15.);
            continue;
        }
        auto& Sale=Tickets.AddDefaulted_GetRef();
        Sale.Id=++LastSale;
        Sale.Guest=Resident;
        Sale.Resident=Resident->Resident->Id;
        Sale.Name=Resident->Resident->DisplayName;
        Sale.Seat=Seat;
        Sale.Good=Choose(*Resident);
        Sale.Since=Now();
        return true;
    }
    return false;
}

int32 UTownBusinessSubsystem::Seat(ATownNPCCharacter& Resident,FName Good)
{
    const int32 Place=FreeSeat();
    const auto* Business=Part<UTownBusinessComponent>(Owner.Get());
    if (!bOpen || Place==INDEX_NONE || !Business || !Business->Sells(Good)) return 0;
    auto& Sale=Tickets.AddDefaulted_GetRef();
    Sale.Id=++LastSale;
    Sale.Guest=&Resident;
    Sale.Resident=Resident.Resident->Id;
    Sale.Name=Resident.Resident->DisplayName;
    Sale.Seat=Place;
    Sale.Good=Good;
    Admit(Sale);
    return LastSale;
}

void UTownBusinessSubsystem::PlaceGuest(FTownSale& Sale)
{
    auto* Guest=Sale.Guest.Get();
    if (!Guest) return;
    auto* Routines=GetWorld()->GetSubsystem<UTownRoutineSubsystem>();
    if (IsVisible())
    {
        const FVector Spot=Stand->CustomerSpot(Sale.Seat);
        Routines->StepIn(*Guest,&Spot,(-Stand->GetActorForwardVector()).Rotation(),NAME_None);
    }
    else Routines->StepIn(*Guest,nullptr,Guest->GetActorRotation(),NAME_None);
}

void UTownBusinessSubsystem::Admit(FTownSale& Sale)
{
    Sale.Stage=ETownSaleStage::Waiting;
    Sale.Since=Now();
    PlaceGuest(Sale);
    Say(Sale,TownTopics::ShopOrder);
    if (IsWatched()) GetWorld()->GetSubsystem<UTownFeedback>()->Play(TEXT("Chat"));
}

void UTownBusinessSubsystem::Say(const FTownSale& Sale,FName Topic)
{
    const auto* Guest=Sale.Guest.Get();
    if (!Guest) return;
    SpeakerName=Sale.Name;
    Speech=GetWorld()->GetSubsystem<UTownNeighborSubsystem>()->Line(*Guest,Owner.Get(),Topic);
}

void UTownBusinessSubsystem::ShowGood(int32 Seat,FName Good)
{
    OnCounter.SetNum(ATownCounter::Seats);
    if (OnCounter.IsValidIndex(Seat)) OnCounter[Seat]=Good;
    if (!Stand.IsValid()) return;
    const auto* Spec=TownTrades::FindGood(TradeHere(),Good);
    UStaticMesh* Mesh=nullptr;
    if (Spec)
    {
        const auto* Item=TownItems::Find(Spec->Icon);
        const FString Name=(Item ? Item->Art : Spec->Icon).ToString();
        const TCHAR* Folder=Item ? (Item->IsFurniture() ? TEXT("Object/Furniture") : TEXT("Object/Collectible")) :
            Name.StartsWith(TEXT("Drink")) ? TEXT("Business/Cafe") : TEXT("Business/Startup");
        Mesh=LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/SubProject/%s/SM_%s.SM_%s"),Folder,*Name,*Name));
    }
    Stand->SetGoods(Seat,Mesh,GetWorld()->GetSubsystem<UTownDecorationSubsystem>()->RoomFinish());
}

void UTownBusinessSubsystem::Drop(int32 Id,float Rest)
{
    const auto* Found=Find(Id);
    if (!Found) return;
    const FTownSale Sale=*Found;
    // Removed first. A cancelled ability then finds nothing left to put back.
    Tickets.RemoveAll([&](const FTownSale& T){ return T.Id==Id; });
    if (auto* Shelf=Part<UTownCafeStockComponent>(Owner.Get())) Shelf->Release(Id);
    if (auto* Server=Sale.Server.Get(); Server && Sale.Stage==ETownSaleStage::Serving)
        Server->GetAbilitySystemComponent()->CancelAbility(GetMutableDefault<UTownServeAbility>());
    ShowGood(Sale.Seat,NAME_None);
    Resting.Add(Sale.Resident,Now()+Rest);
    if (auto* Guest=Sale.Guest.Get(); Guest && Sale.Stage!=ETownSaleStage::Coming) SendHome(*Guest);
}

ETownBusinessResult UTownBusinessSubsystem::Serve(ATownCharacterBase* User,int32 Id)
{
    using E=ETownBusinessResult;
    if (!bOpen) return E::Closed;
    const auto* Neighbor=Cast<ATownNPCCharacter>(User);
    if (!(IsOwner(User) && IsAtShop(User)) && !(Neighbor && Neighbor->Resident && Duty.Contains(Neighbor->Resident->Id))) return E::NotHere;
    auto* Sale=Edit(Id);
    if (!Sale || Sale->Stage!=ETownSaleStage::Waiting) return E::NoOrder;
    auto* ASC=User->GetAbilitySystemComponent();
    if (ASC->HasMatchingGameplayTag(TownTags::Serving)) return E::Busy;
    auto* Shelf=Part<UTownCafeStockComponent>(Owner.Get());
    if (!Shelf->Reserve(Id)) return E::NoStock;
    Sale->Stage=ETownSaleStage::Serving;
    Sale->Server=User;
    if (!ASC->TryActivateAbilityByClass(UTownServeAbility::StaticClass()))
    {
        Shelf->Release(Id);
        if (auto* Same=Edit(Id)) Same->Stage=ETownSaleStage::Waiting;
        return E::Busy;
    }
    ShowGood(Sale->Seat,Sale->Good);
    if (User->IsPlayerControlled()) GetWorld()->GetSubsystem<UTownFeedback>()->Play(TEXT("Serve"));
    return E::Ok;
}

void UTownBusinessSubsystem::OnServed(const FAbilityEndedData& Data)
{
    const auto* Ability=Cast<UTownServeAbility>(Data.AbilityThatEnded);
    if (!Ability) return;
    const auto* Server=Ability->GetAvatarActorFromActorInfo();
    auto* Sale=Tickets.FindByPredicate([&](const FTownSale& T){ return T.Stage==ETownSaleStage::Serving && T.Server.Get()==Server; });
    if (!Sale) return;
    auto* Shelf=Part<UTownCafeStockComponent>(Owner.Get());
    auto* Ledger=Part<UTownLedgerComponent>(Owner.Get());
    const auto* Good=Shelf ? TownTrades::FindGood(Part<UTownBusinessComponent>(Owner.Get())->Get().Trade,Sale->Good) : nullptr;
    if (Data.bWasCancelled || !Good || !Shelf->Commit(Sale->Id))
    {
        if (Shelf) Shelf->Release(Sale->Id);
        Sale->Stage=ETownSaleStage::Waiting;
        Sale->Since=Now();
        ShowGood(Sale->Seat,NAME_None);
        return;
    }
    // From here on the goods are sold. Nothing can sell this order again.
    Sale->Stage=ETownSaleStage::Leaving;
    Sale->Since=Now();
    Resting.Add(Sale->Resident,Now()+Random.FRandRange(60.f,100.f));
    const int32 Cost=TownTrades::Cost(Good->Price);
    ++Settlement.Sold;
    Settlement.Sales+=Good->Price;
    Settlement.Cost+=Cost;
    Say(*Sale,TownTopics::ShopServed);
    if (auto* Guest=Sale->Guest.Get()) Guest->Routine->Say(LOCTEXT("Thanks","고마워!"),Now()+Farewell);
    if (auto* Bond=Part<UTownFriendshipComponent>(Owner.Get()); Bond && Server==Owner.Get())
        Bond->Talk(Sale->Resident,GetWorld()->GetSubsystem<UTownClockSubsystem>()->Quarter(),false);
    if (IsWatched()) GetWorld()->GetSubsystem<UTownFeedback>()->Play(TEXT("Coin"));
    Ledger->Sell(Good->Price,Cost);
}

void UTownBusinessSubsystem::Look()
{
    auto* User=Owner.Get();
    if (!bOpen || !User)
    {
        Finish();
        return;
    }
    const auto* Clock=GetWorld()->GetSubsystem<UTownClockSubsystem>();
    if (Clock->Day()!=Today)
    {
        // Open past six in the morning. Yesterday is settled out of the till before a new page begins.
        PayWages();
        Today=Clock->Day();
        Worked=TSet<FName>(Duty);
        Part<UTownLedgerComponent>(User)->Turn(Today);
    }
    auto* Shelf=Part<UTownCafeStockComponent>(User);
    Shelf->Refill(Clock->Quarter());
    Attend();
    if (Duty.IsEmpty() && !IsAtShop(User) && !GetWorld()->GetSubsystem<UTownRoomSubsystem>()->IsChangingRooms())
    {
        Finish();
        GetWorld()->GetSubsystem<UTownFeedback>()->Notify(Settlement.Income>0 ?
            FText::Format(LOCTEXT("ClosedPaid","가게 볼 사람이 없어 문을 닫았어요. +{0}"),UTownWalletComponent::Format(Settlement.Income)) :
            LOCTEXT("ClosedAlone","가게 볼 사람이 없어 문을 닫았어요."),TEXT("Coin"));
        return;
    }

    const auto* Door=Front();
    TArray<TPair<int32,float>,TInlineAllocator<4>> Gone;
    TArray<int32,TInlineAllocator<4>> Ready;
    for (auto& Sale : Tickets)
    {
        auto* Guest=Sale.Guest.Get();
        if (!Guest || Guest->Routine->Errand()!=ETownErrand::Trade)
        {
            Gone.Emplace(Sale.Id,20.f);
            continue;
        }
        const auto Stance=Guest->Routine->Stance();
        const double Waited=Now()-Sale.Since;
        if (Sale.Stage==ETownSaleStage::Coming)
        {
            if (Stance==ETownStance::Walking) continue;
            if (Stance==ETownStance::Idle && Door && FVector::Dist2D(Guest->GetActorLocation(),Door->Landing())<200. &&
                !Guest->GetAbilitySystemComponent()->HasMatchingGameplayTag(TownTags::Talking)) Admit(Sale);
            else if (Stance!=ETownStance::Idle || Waited>120.) Gone.Emplace(Sale.Id,20.f);
        }
        else if (Stance!=ETownStance::Away) Gone.Emplace(Sale.Id,20.f);
        else if (Sale.Stage==ETownSaleStage::Leaving && Waited>Farewell) Gone.Emplace(Sale.Id,Random.FRandRange(60.f,100.f));
        else if (Sale.Stage==ETownSaleStage::Waiting)
        {
            // Nobody is cross about waiting. They just come back another time.
            if (Waited>Patience) Gone.Emplace(Sale.Id,20.f);
            else if (Waited>(IsWatched() ? 4. : 2.)) Ready.Add(Sale.Id);
        }
    }
    for (const auto& Entry : Gone) Drop(Entry.Key,Entry.Value);
    // The owner has the first few seconds. Then staff take the oldest order each.
    for (const FName Id : TArray<FName>(Duty))
    {
        auto* Resident=Person(Id);
        const auto* ASC=Resident ? Resident->GetAbilitySystemComponent() : nullptr;
        if (Ready.IsEmpty()) break;
        if (!ASC || ASC->HasMatchingGameplayTag(TownTags::Talking) || ASC->HasMatchingGameplayTag(TownTags::Serving)) continue;
        if (Serve(Resident,Ready[0])==ETownBusinessResult::Ok) Ready.RemoveAt(0);
    }

    int32 Waiting=0;
    for (const auto& Sale : Tickets) Waiting+=Sale.Stage==ETownSaleStage::Coming || Sale.Stage==ETownSaleStage::Waiting;
    if (Now()<NextInvite || Shelf->Left()<=Waiting) return;
    const bool bCame=Invite();
    NextInvite=Now()+(!bCame ? 2. : IsWatched() ? Random.FRandRange(4.f,8.f) : Random.FRandRange(25.f,50.f));
}

// ---- The room comes and goes with its visitors. Everybody at the shop stays, seen or unseen.

void UTownBusinessSubsystem::OnOccupied(FName Address)
{
    if (Address!=Hall) return;
    Build();
    if (!bOpen) return;
    const auto* Staff=Part<UTownStaffComponent>(Owner.Get());
    for (const FName Id : Duty)
        if (auto* Resident=Person(Id))
            Place(*Resident,1+FMath::Max(0,Staff->Contracts().IndexOfByPredicate([&](const FTownContract& C){ return C.Resident==Id; })));
    for (auto& Sale : Tickets) if (Sale.Stage!=ETownSaleStage::Coming) PlaceGuest(Sale);
}

void UTownBusinessSubsystem::OnEmptied(FName Address)
{
    if (Address!=Hall || !Stand.IsValid()) return;
    Stand->Destroy();
    Stand.Reset();
    if (!bOpen) return;
    for (const FName Id : Duty) if (auto* Resident=Person(Id)) Place(*Resident,0);
    for (auto& Sale : Tickets) if (Sale.Stage!=ETownSaleStage::Coming) PlaceGuest(Sale);
}
#undef LOCTEXT_NAMESPACE
