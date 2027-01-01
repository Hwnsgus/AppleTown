#include "Town/Save/TownOrchardSave.h"
#include "AbilitySystemComponent.h"
#include "Core/Audio/TownFeedback.h"
#include "Core/Character/TownCharacterBase.h"
#include "Core/Crafting/TownRecipeBookComponent.h"
#include "Core/GAS/TownInteractAbility.h"
#include "Core/Interaction/TownFieldTools.h"
#include "Core/GAS/TownFieldAbility.h"
#include "Town/Harvest/TownField.h"
#include "Core/Inventory/TownInventoryComponent.h"
#include "Core/Inventory/TownStorageComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Business/Cafe/TownCafeStaffSubsystem.h"
#include "Business/Cafe/TownCafeSubsystem.h"
#include "Business/Startup/TownBusinessSubsystem.h"
#include "NPC/TownNeighborSubsystem.h"
#include "Object/Building/TownCafe.h"
#include "Object/Collectible/TownAppleTree.h"
#include "Object/Collectible/TownPickup.h"
#include "Town/Decoration/TownDecorationSubsystem.h"
#include "Town/Environment/TownIslandSubsystem.h"
#include "Town/Harvest/TownForageSubsystem.h"
#include "Town/Harvest/TownHarvestSubsystem.h"
#include "Town/Housing/TownRoomSubsystem.h"
#include "Town/Museum/TownMuseumSubsystem.h"
#include "TimerManager.h"
#include "Player/Catalog/TownFurnitureBookComponent.h"

namespace
{
TConstArrayView<FTownStack> MovingGifts()
{
    static const FTownStack Gifts[]={{TownItems::Fence,30},{TownItems::Chair,6},{TownItems::Lamp,6},
        {TownItems::Bench,4},{TownItems::Sign,4},{TownItems::Bed,8},{TownItems::Desk,8},{TownItems::Sofa,8},{TownItems::Workbench,1}};
    return MakeArrayView(Gifts);
}

// Pre-book saves can prove ownership even when a piece was installed or displaced by a new building.
TArray<FName> FurnitureEvidence(const UTownOrchardSave& Save)
{
    TArray<FName> Known=Save.Version>=9 ? Save.DiscoveredFurniture : TArray<FName>{};
    for (FName Id : Save.StarterReceived) Known.AddUnique(Id);
    for (const auto& Stack : Save.Bag)
        if (const auto* Spec=TownItems::Find(Stack.Item); Spec && Spec->IsFurniture()) Known.AddUnique(Stack.Item);
    for (const auto& Piece : Save.Layout.Furniture) Known.AddUnique(Piece.Item);
    for (const auto& Room : Save.Layout.Rooms)
        for (const auto& Piece : Room.Value.Furniture) Known.AddUnique(Piece.Item);
    for (const auto& Stack : Save.Storage)
        if (const auto* Spec=TownItems::Find(Stack.Item); Spec && Spec->IsFurniture()) Known.AddUnique(Stack.Item);
    return Known;
}

// The same for finds. What lies on the ground may never have been picked up.
TArray<FName> FindEvidence(const UTownOrchardSave& Save)
{
    TArray<FName> Known=Save.DiscoveredFinds;
    const auto Note=[&](FName Id)
    {
        const auto* Spec=TownItems::Find(Id);
        if (Spec && !Spec->IsFurniture() && Id!=TownItems::Rod) Known.AddUnique(Id);
    };
    for (const auto& Stack : Save.Bag) Note(Stack.Item);
    for (const auto& Stack : Save.Storage) Note(Stack.Item);
    for (const FName Id : Save.Museum) Note(Id);
    return Known;
}
}

void UTownOrchardSaveSubsystem::Start(ATownCharacterBase* Player)
{
    if (!Player || Owner.IsValid()) return;
    if (!GetWorld()->GetMapName().EndsWith(TEXT("L_Orchard")))
    {
        // A designer pressing Play directly in a room gets a disposable bag.
        if (GetWorld()->GetSubsystem<UTownRoomSubsystem>()->CurrentAddress()==TEXT("Preview"))
            OfferFurniture(Player);
        return;
    }
    if (GIsAutomationTesting || FParse::Param(FCommandLine::Get(),TEXT("TownNoSave"))) return;
    bool bUpgradeGifts=false;
    Slot = GetWorld()->WorldType == EWorldType::PIE ? TEXT("Orchard_Editor") : TEXT("Orchard");
    if (UGameplayStatics::DoesSaveGameExist(Slot,0))
    {
        auto* Data = Cast<UTownOrchardSave>(UGameplayStatics::LoadGameFromSlot(Slot,0));
        if (!Restore(Player,Data))
        {
            UE_LOG(LogTemp,Warning,TEXT("Cannot read %s. Autosave disabled to preserve the original."),*Slot);
            GetWorld()->GetSubsystem<UTownFeedback>()->Notify(
                NSLOCTEXT("Town","NoLoad","저장 파일을 읽지 못해 자동 저장을 중지했어요."),TEXT("Full"));
            return;
        }
        bUpgradeGifts=Data->Version<9;
    }
    else GetWorld()->GetSubsystem<UTownClockSubsystem>()->StartNew();
    // Nobody has lived here yet. The seed is written with the first save.
    if (!UGameplayStatics::DoesSaveGameExist(Slot,0)) GetWorld()->GetSubsystem<UTownIslandSubsystem>()->Discover();
    Owner = Player;
    GetWorld()->GetSubsystem<UTownNetSubsystem>()->OnChanged.AddUObject(this,&ThisClass::Schedule);
    GetWorld()->GetSubsystem<UTownGardenSubsystem>()->OnChanged.AddUObject(this,&ThisClass::Schedule);
    GetWorld()->GetSubsystem<UTownDigSubsystem>()->OnChanged.AddUObject(this,&ThisClass::Schedule);
    if (auto* Book=Player->FindComponentByClass<UTownFurnitureBookComponent>()) Book->OnChanged.AddUObject(this,&ThisClass::Schedule);
    Player->Inventory->OnChanged.AddDynamic(this,&ThisClass::Schedule);
    GetWorld()->GetSubsystem<UTownHarvestSubsystem>()->OnWorldItemsChanged.AddUObject(this,&ThisClass::Schedule);
    GetWorld()->GetSubsystem<UTownDecorationSubsystem>()->OnChanged.AddUObject(this,&ThisClass::Schedule);
    Player->GetAbilitySystemComponent()->RegisterGameplayTagEvent(TownTags::Rod).AddWeakLambda(
        this,[this](FGameplayTag,int32) { Schedule(); });
    GetWorld()->GetSubsystem<UTownClockSubsystem>()->OnPhaseChanged.AddWeakLambda(this,[this](int32,ETownPhase) { Schedule(); });
    if (auto* Bond=Player->FindComponentByClass<UTownFriendshipComponent>()) Bond->OnChanged.AddUObject(this,&ThisClass::Schedule);
    if (auto* Wallet=Player->FindComponentByClass<UTownWalletComponent>()) Wallet->OnChanged.AddUObject(this,&ThisClass::Schedule);
    if (auto* Book=Player->FindComponentByClass<UTownRecipeBookComponent>()) Book->OnChanged.AddUObject(this,&ThisClass::Schedule);
    GetWorld()->GetSubsystem<UTownShopSubsystem>()->OnChanged.AddUObject(this,&ThisClass::Schedule);
    if (auto* Work=Player->FindComponentByClass<UTownWorkRecordComponent>()) Work->OnChanged.AddUObject(this,&ThisClass::Schedule);
    if (auto* Business=Player->FindComponentByClass<UTownBusinessComponent>()) Business->OnChanged.AddUObject(this,&ThisClass::Schedule);
    if (auto* Staff=Player->FindComponentByClass<UTownStaffComponent>()) Staff->OnChanged.AddUObject(this,&ThisClass::Schedule);
    if (auto* Ledger=Player->FindComponentByClass<UTownLedgerComponent>()) Ledger->OnChanged.AddUObject(this,&ThisClass::Schedule);
    if (auto* Shelf=Player->FindComponentByClass<UTownCafeStockComponent>()) Shelf->OnChanged.AddUObject(this,&ThisClass::Schedule);
    if (auto* Loan=Player->FindComponentByClass<UTownLoanComponent>()) Loan->OnChanged.AddUObject(this,&ThisClass::Schedule);
    if (auto* Storage=Player->FindComponentByClass<UTownStorageComponent>()) Storage->OnChanged.AddUObject(this,&ThisClass::Schedule);
    GetWorld()->GetSubsystem<UTownMuseumSubsystem>()->OnChanged.AddUObject(this,&ThisClass::Schedule);
    GetWorld()->GetSubsystem<UTownCafeStaffSubsystem>()->OnChanged.AddUObject(this,&ThisClass::Schedule);
    if (auto* Cafe=GetWorld()->GetSubsystem<UTownCafeSubsystem>()->Building()) Cafe->Stock->OnChanged.AddUObject(this,&ThisClass::Schedule);
    // Time passes without any other change. Lose at most a minute of it.
    GetWorld()->GetTimerManager().SetTimer(Heartbeat,this,&ThisClass::Schedule,60.f,true);
    FWorldDelegates::OnWorldBeginTearDown.AddUObject(this,&ThisClass::OnLeaving);
    // Old profiles still get their queued upgrades. A new player opens the parcel explicitly.
    if (bUpgradeGifts) OfferFurniture(Player);
    Write();
}

int32 UTownOrchardSaveSubsystem::PendingGifts() const
{
    int32 Count=0;
    for (const auto& Gift : MovingGifts()) Count+=!StarterReceived.Contains(Gift.Item);
    return Count;
}

bool UTownOrchardSaveSubsystem::OfferFurniture(ATownCharacterBase* Player)
{
    // Leave unclaimed stacks in the parcel when the bag is full.
    if (bOffering || !IsValid(Player) || !Player->IsPlayerControlled() || Player->GetWorld()!=GetWorld()
        || !GetWorld()->GetSubsystem<UTownDecorationSubsystem>()->IsAvailable()) return false;
    TGuardValue<bool> Guard(bOffering,true);
    auto* Bag=Player->Inventory.Get();
    bool bComplete=true;
    const auto Gifts=MovingGifts();
    for (int32 I=0;I<Gifts.Num();++I)
    {
        const auto& Gift=Gifts[I];
        if (StarterReceived.Contains(Gift.Item)) continue;
        const bool bNew=Bag->Count(Gift.Item)==0;
        if (!Bag->TryAdd(Gift.Item,Gift.Quantity))
        {
            bComplete=false;
            continue;
        }
        StarterReceived.Add(Gift.Item);
        // Preserve the original five bottom-row shortcuts and fill the row above.
        const int32 Preferred=Bag->Capacity-5*(1+I/5)+I%5;
        if (bNew && Bag->GetSlot(Preferred).IsEmpty()) Bag->MoveStack(Bag->FindSlot(Gift.Item),Preferred);
    }
    return bComplete;
}

UTownOrchardSave* UTownOrchardSaveSubsystem::Capture(ATownCharacterBase* Player) const
{
    if (!IsValid(Player)) return nullptr;
    auto* Data = NewObject<UTownOrchardSave>();
    Data->Version=UTownOrchardSave::CurrentVersion;
    if (const auto* Book=Player->FindComponentByClass<UTownFurnitureBookComponent>())
    {
        Data->DiscoveredFurniture=Book->Snapshot();
        Data->DiscoveredFinds=Book->FoundSnapshot();
    }
    if (const auto* Storage=Player->FindComponentByClass<UTownStorageComponent>()) Data->Storage=Storage->Snapshot();
    const auto* Clock=GetWorld()->GetSubsystem<UTownClockSubsystem>();
    Data->Clock=Clock->Elapsed();
    Data->FirstDate=Clock->Epoch();
    Data->SavedUtc=Clock->UtcStamp();
    Data->Plants=GetWorld()->GetSubsystem<UTownGardenSubsystem>()->Snapshot();
    Data->Net=GetWorld()->GetSubsystem<UTownNetSubsystem>()->Snapshot();
    Data->Buried=GetWorld()->GetSubsystem<UTownDigSubsystem>()->Snapshot();
    if (const auto* Bond=Player->FindComponentByClass<UTownFriendshipComponent>()) Data->Friends=Bond->Snapshot();
    if (const auto* Wallet=Player->FindComponentByClass<UTownWalletComponent>()) Data->Coins=Wallet->Balance();
    if (const auto* Book=Player->FindComponentByClass<UTownRecipeBookComponent>()) Data->Recipes=Book->Snapshot();
    Data->Shop=GetWorld()->GetSubsystem<UTownShopSubsystem>()->Snapshot();
    Data->Forage=GetWorld()->GetSubsystem<UTownForageSubsystem>()->LastQuarter();
    if (const auto* Cafe=GetWorld()->GetSubsystem<UTownCafeSubsystem>()->Building()) Data->Cafe=Cafe->Stock->Snapshot();
    if (const auto* Work=Player->FindComponentByClass<UTownWorkRecordComponent>()) Data->Work=Work->Snapshot();
    if (const auto* Business=Player->FindComponentByClass<UTownBusinessComponent>()) Data->Business=Business->Get();
    if (const auto* Staff=Player->FindComponentByClass<UTownStaffComponent>()) Data->Staff=Staff->Contracts();
    if (const auto* Ledger=Player->FindComponentByClass<UTownLedgerComponent>()) Data->Ledger=Ledger->Get();
    if (const auto* Shelf=Player->FindComponentByClass<UTownCafeStockComponent>()) Data->Shelf=Shelf->Snapshot();
    if (const auto* Loan=Player->FindComponentByClass<UTownLoanComponent>()) Data->Loan=Loan->Owed();
    Data->Museum=GetWorld()->GetSubsystem<UTownMuseumSubsystem>()->Snapshot();
    Data->Layout=GetWorld()->GetSubsystem<UTownDecorationSubsystem>()->Snapshot();
    const auto* Barista=GetWorld()->GetSubsystem<UTownCafeStaffSubsystem>();
    Data->CafeEmployee=Barista->Employee();
    Data->CafeTill=Barista->Till();
    Data->IslandSeed=GetWorld()->GetSubsystem<UTownIslandSubsystem>()->Seed();
    Data->StarterReceived=StarterReceived;
    Data->Bag = Player->Inventory->Snapshot();
    Data->bRodEquipped = Player->GetAbilitySystemComponent()->HasMatchingGameplayTag(TownTags::Rod);
    for (TActorIterator<ATownAppleTree> Tree(GetWorld()); Tree; ++Tree)
        if (!Tree->TreeId.IsNone() && !Tree->IsRipe()) Data->FruitTimers.Add(Tree->TreeId,Tree->Remaining());
    auto* Rooms = GetWorld()->GetSubsystem<UTownRoomSubsystem>();
    for (TActorIterator<ATownPickup> Drop(GetWorld()); Drop; ++Drop)
    {
        if (Drop->ItemId().IsNone()) continue;
        auto& Record = Data->Drops.AddDefaulted_GetRef();
        Record.Item = Drop->ItemId();
        Record.Position = Drop->RestLocation();
        Record.Address = Rooms->ToLocalPosition(Record.Position);
    }
    return Data;
}

bool UTownOrchardSaveSubsystem::Restore(ATownCharacterBase* Player,const UTownOrchardSave* Save)
{
    if (!IsValid(Player) || Player->GetWorld()!=GetWorld() || !Save || Save->Version<1 || Save->Version>UTownOrchardSave::CurrentVersion ||
        !UTownInventoryComponent::IsValidSnapshot(Save->Bag)) return false;
    for (FName Id : Save->StarterReceived)
        if (!TownItems::Find(Id) || !TownItems::Find(Id)->IsFurniture()) return false;
    if (!Save->Bag.ContainsByPredicate([](const FTownStack& S){return S.Item==TownItems::Rod;})) return false;
    for (const auto& Record : Save->Drops)
        if (!TownItems::IsPickup(Record.Item) || Record.Position.ContainsNaN()) return false;
    for (const auto& Entry : Save->FruitTimers)
        if (!FMath::IsFinite(Entry.Value) || Entry.Value<0.f) return false;
    // Furniture, plants and drops are checked against the island they were left on.
    auto* Ground=GetWorld()->GetSubsystem<UTownIslandSubsystem>();
    const int32 Before=Ground->Seed();
    if (!Ground->Restore(Save->IslandSeed)) return false;
    bool bSettled=false;
    ON_SCOPE_EXIT { if (!bSettled) Ground->Restore(Before); };
    using Time=UTownClockSubsystem;
    const bool bField=Save->Version>=12;
    const auto Epoch=bField ? Save->FirstDate : Time::LegacyDate();
    if (!UTownFriendshipComponent::IsValidSnapshot(Save->Friends) || !Time::ValidTime(Save->Clock,Epoch)) return false;
    const int32 SavedDay=TownField::Date(Time::CalendarAt(Save->Clock,Epoch));
    auto* Garden=GetWorld()->GetSubsystem<UTownGardenSubsystem>();
    auto* Dig=GetWorld()->GetSubsystem<UTownDigSubsystem>();
    if (bField && (Save->SavedUtc.GetTicks()<0 || Save->SavedUtc>FDateTime::MaxValue() ||
        !Garden->Valid(Save->Plants,SavedDay,Save->Layout) || !Dig->Valid(Save->Buried,SavedDay) ||
        !UTownNetSubsystem::Valid(Save->Net,SavedDay))) return false;
    const double Resumed=bField ? Time::ResumeAt(Save->Clock,Epoch,Save->SavedUtc,Time::UtcStamp()) : Save->Clock;
    const double Offline=Resumed-Save->Clock;
    if (!UTownWalletComponent::IsValidBalance(Save->Coins) || !UTownRecipeBookComponent::IsValidSnapshot(Save->Recipes) ||
        !UTownShopSubsystem::IsValidSnapshot(Save->Shop) || !UTownCafeStockComponent::IsValidSnapshot(Save->Cafe) ||
        !UTownWorkRecordComponent::IsValidSnapshot(Save->Work)) return false;
    if (!UTownBusinessComponent::IsValidSnapshot(Save->Business) || !UTownStaffComponent::IsValidSnapshot(Save->Staff) ||
        !UTownLedgerComponent::IsValidSnapshot(Save->Ledger) || !UTownCafeStockComponent::IsValidSnapshot(Save->Shelf) ||
        !UTownLoanComponent::IsValidSnapshot(Save->Loan) || !UTownMuseumSubsystem::IsValidSnapshot(Save->Museum)) return false;
    if (!UTownCafeStaffSubsystem::IsValidSnapshot(Save->CafeTill)) return false;

    const auto Known=FurnitureEvidence(*Save);
    if (!UTownStorageComponent::IsValidSnapshot(Save->Storage) || !UTownFurnitureBookComponent::IsValidSnapshot(Known)) return false;
    const auto Found=FindEvidence(*Save);
    if (!UTownFurnitureBookComponent::IsValidFinds(Found)) return false;
    auto* Decoration=GetWorld()->GetSubsystem<UTownDecorationSubsystem>();
    auto Layout=Save->Layout;
    auto Bag=Save->Bag;
    int32 Coins=Save->Coins;
    if (Save->Version<8)
    {
        // The stall (5), the cafe (6), the three public buildings and the village manager (8) came
        // after these saves. Furniture in their way goes back to the bag, or is paid for in full.
        auto* Spare=NewObject<UTownInventoryComponent>();
        verify(Spare->Restore(Bag));
        for (const FName Item : Decoration->MakeRoom(Layout))
            if (!Spare->TryAdd(Item)) Coins+=TownItems::Find(Item)->Price;
        Bag=Spare->Snapshot();
    }

    TArray<ATownPickup*> Previous;
    for (TActorIterator<ATownPickup> It(GetWorld()); It; ++It) Previous.Add(*It);
    TArray<ATownPickup*> Created;
    auto* Harvest = GetWorld()->GetSubsystem<UTownHarvestSubsystem>();
    auto* Rooms = GetWorld()->GetSubsystem<UTownRoomSubsystem>();
    for (const auto& Record : Save->Drops)
    {
        FVector Position = Record.Position;
        if (!Rooms->ToWorldPosition(Record.Address,Position)) break;
        if (Save->Version<8 && Record.Address.IsNone()) Position=Decoration->ClearSpot(Position);
        auto* Item = Harvest->SpawnItem(Record.Item,Position,Position,0.f,true);
        if (!Item) break;
        Created.Add(Item);
    }
    if (Created.Num()!=Save->Drops.Num() || !Decoration->Restore(Layout))
    {
        for (auto* Item : Created) Item->Destroy();
        return false;
    }
    // Settled into the old purse. Nobody is left at a counter from before the load.
    if (auto* Shop=GetWorld()->GetSubsystem<UTownBusinessSubsystem>()) Shop->Close(Player);
    StarterReceived=Save->StarterReceived;
    if (auto* Spec=Player->GetAbilitySystemComponent()->FindAbilitySpecFromClass(UTownFieldAbility::StaticClass()))
        Player->GetAbilitySystemComponent()->CancelAbilityHandle(Spec->Handle);
    verify(GetWorld()->GetSubsystem<UTownClockSubsystem>()->Restore(Resumed,Epoch));
    if (auto* Bond=Player->FindComponentByClass<UTownFriendshipComponent>()) Bond->Restore(Save->Friends);
    if (auto* Wallet=Player->FindComponentByClass<UTownWalletComponent>()) Wallet->Restore(Coins);
    if (auto* Book=Player->FindComponentByClass<UTownRecipeBookComponent>()) Book->Restore(Save->Recipes);
    GetWorld()->GetSubsystem<UTownShopSubsystem>()->Restore(Save->Shop,Save->Version<9);
    GetWorld()->GetSubsystem<UTownForageSubsystem>()->Restore(Save->Forage);
    if (auto* Cafe=GetWorld()->GetSubsystem<UTownCafeSubsystem>()->Building()) Cafe->Stock->Restore(Save->Cafe);
    if (auto* Work=Player->FindComponentByClass<UTownWorkRecordComponent>()) Work->Restore(Save->Work);
    if (auto* Shop=GetWorld()->GetSubsystem<UTownBusinessSubsystem>())
    {
        if (auto* Business=Player->FindComponentByClass<UTownBusinessComponent>()) Business->Restore(Save->Business);
        if (auto* Staff=Player->FindComponentByClass<UTownStaffComponent>()) Staff->Restore(Save->Staff);
        if (auto* Ledger=Player->FindComponentByClass<UTownLedgerComponent>()) Ledger->Restore(Save->Ledger);
        if (auto* Shelf=Player->FindComponentByClass<UTownCafeStockComponent>()) Shelf->Restore(Save->Shelf);
        Shop->Adopt(Player);
    }
    if (auto* Loan=Player->FindComponentByClass<UTownLoanComponent>()) Loan->Restore(Save->Loan);
    GetWorld()->GetSubsystem<UTownMuseumSubsystem>()->Restore(Save->Museum);
    bSettled=true;
    Garden->Restore(bField ? Save->Plants : TArray<FTownPlant>{});
    Dig->Restore(bField ? Save->Buried : FTownDigRecord{});
    GetWorld()->GetSubsystem<UTownNetSubsystem>()->Restore(bField ? Save->Net : FTownNetRecord{});
    verify(GetWorld()->GetSubsystem<UTownCafeStaffSubsystem>()->Restore(Save->CafeEmployee,Save->CafeTill));
    if (Save->Version<4)
    {
        // Doors were open to everyone before invitations. Never lock the player's own belongings inside.
        const auto* Neighbors=GetWorld()->GetSubsystem<UTownNeighborSubsystem>();
        for (const auto& Entry : Save->Layout.Rooms) Neighbors->OpenHome(Player,Entry.Key);
        for (const auto& Record : Save->Drops) Neighbors->OpenHome(Player,Record.Address);
    }
    if (auto* Book=Player->FindComponentByClass<UTownFurnitureBookComponent>()) verify(Book->Restore(Known,Found));
    if (auto* Storage=Player->FindComponentByClass<UTownStorageComponent>()) verify(Storage->Restore(Save->Storage));
    verify(Player->Inventory->Restore(Bag));
    for (auto* Item : Previous) Item->Destroy();
    for (TActorIterator<ATownAppleTree> Tree(GetWorld()); Tree; ++Tree)
    {
        const float Left = Save->FruitTimers.FindRef(Tree->TreeId);
        Tree->SetRemaining(FMath::Min(Left, Tree->RegrowSeconds)-float(Offline));
    }
    for (const auto& Tool : TownFieldTools::List())
        Player->GetAbilitySystemComponent()->SetLooseGameplayTagCount(Tool.Tag,Tool.Tag==TownTags::Rod && Save->bRodEquipped ? 1 : 0);
    return true;
}

void UTownOrchardSaveSubsystem::Schedule()
{
    // Never serialize midway through a pickup or a group of three falling fruit.
    if (Owner.IsValid()) GetWorld()->GetTimerManager().SetTimer(Pending,this,&ThisClass::Write,.35f,false);
}

void UTownOrchardSaveSubsystem::Write()
{
    if (auto* Data = Capture(Owner.Get()))
        if (!UGameplayStatics::SaveGameToSlot(Data,Slot,0))
            GetWorld()->GetSubsystem<UTownFeedback>()->Notify(
                NSLOCTEXT("Town","NoSave","가방을 저장하지 못했어요."),TEXT("Full"));
}

void UTownOrchardSaveSubsystem::OnLeaving(UWorld* World)
{
    if (World == GetWorld()) Write();
}

void UTownOrchardSaveSubsystem::Deinitialize()
{
    FWorldDelegates::OnWorldBeginTearDown.RemoveAll(this);
    GetWorld()->GetTimerManager().ClearTimer(Pending);
    GetWorld()->GetTimerManager().ClearTimer(Heartbeat);
    if (Owner.IsValid())
    {
        if (auto* Book=Owner->FindComponentByClass<UTownFurnitureBookComponent>()) Book->OnChanged.RemoveAll(this);
        Owner->Inventory->OnChanged.RemoveDynamic(this,&ThisClass::Schedule);
        if (auto* Bond=Owner->FindComponentByClass<UTownFriendshipComponent>()) Bond->OnChanged.RemoveAll(this);
        if (auto* Wallet=Owner->FindComponentByClass<UTownWalletComponent>()) Wallet->OnChanged.RemoveAll(this);
        if (auto* Book=Owner->FindComponentByClass<UTownRecipeBookComponent>()) Book->OnChanged.RemoveAll(this);
        if (auto* Work=Owner->FindComponentByClass<UTownWorkRecordComponent>()) Work->OnChanged.RemoveAll(this);
        if (auto* Plan=Owner->FindComponentByClass<UTownBusinessComponent>()) Plan->OnChanged.RemoveAll(this);
        if (auto* Staff=Owner->FindComponentByClass<UTownStaffComponent>()) Staff->OnChanged.RemoveAll(this);
        if (auto* Ledger=Owner->FindComponentByClass<UTownLedgerComponent>()) Ledger->OnChanged.RemoveAll(this);
        if (auto* Shelf=Owner->FindComponentByClass<UTownCafeStockComponent>()) Shelf->OnChanged.RemoveAll(this);
        if (auto* Loan=Owner->FindComponentByClass<UTownLoanComponent>()) Loan->OnChanged.RemoveAll(this);
        if (auto* Storage=Owner->FindComponentByClass<UTownStorageComponent>()) Storage->OnChanged.RemoveAll(this);
        Owner->GetAbilitySystemComponent()->RegisterGameplayTagEvent(TownTags::Rod).RemoveAll(this);
    }
    if (auto* Shop=GetWorld()->GetSubsystem<UTownShopSubsystem>()) Shop->OnChanged.RemoveAll(this);
    if (auto* Business=GetWorld()->GetSubsystem<UTownCafeSubsystem>(); Business && Business->Building())
        Business->Building()->Stock->OnChanged.RemoveAll(this);
    if (auto* Museum=GetWorld()->GetSubsystem<UTownMuseumSubsystem>()) Museum->OnChanged.RemoveAll(this);
    if (auto* Barista=GetWorld()->GetSubsystem<UTownCafeStaffSubsystem>()) Barista->OnChanged.RemoveAll(this);
    if (auto* Harvest=GetWorld()->GetSubsystem<UTownHarvestSubsystem>())
        Harvest->OnWorldItemsChanged.RemoveAll(this);
    if (auto* Decoration=GetWorld()->GetSubsystem<UTownDecorationSubsystem>())
        Decoration->OnChanged.RemoveAll(this);
    if (auto* Garden=GetWorld()->GetSubsystem<UTownGardenSubsystem>()) Garden->OnChanged.RemoveAll(this);
    if (auto* Net=GetWorld()->GetSubsystem<UTownNetSubsystem>()) Net->OnChanged.RemoveAll(this);
    if (auto* Dig=GetWorld()->GetSubsystem<UTownDigSubsystem>()) Dig->OnChanged.RemoveAll(this);
    Owner.Reset();
    Super::Deinitialize();
}
