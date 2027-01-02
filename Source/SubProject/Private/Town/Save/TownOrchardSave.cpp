#include "Town/Save/TownOrchardSave.h"
#include "Town/Session/TownNameSubsystem.h"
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
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "EngineUtils.h"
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
#include "Town/Save/TownSaveClaims.h"
#include "TimerManager.h"
#include "Player/Catalog/TownFurnitureBookComponent.h"
#include "Player/Customization/TownStyleSubsystem.h"
#include "Player/Customization/TownWardrobeComponent.h"
#include "Player/Customization/TownWardrobeSubsystem.h"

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
    TArray<FName> Known=Save.Personal.Version>=9 ? Save.Personal.DiscoveredFurniture : TArray<FName>{};
    for (FName Id : Save.Personal.StarterReceived) Known.AddUnique(Id);
    for (const auto& Stack : Save.Personal.Bag)
        if (const auto* Spec=TownItems::Find(Stack.Item); Spec && Spec->IsFurniture()) Known.AddUnique(Stack.Item);
    for (const auto& Piece : Save.Island.Layout.Furniture) Known.AddUnique(Piece.Item);
    for (const auto& Room : Save.Island.Layout.Rooms)
        for (const auto& Piece : Room.Value.Furniture) Known.AddUnique(Piece.Item);
    for (const auto& Stack : Save.Personal.Storage)
        if (const auto* Spec=TownItems::Find(Stack.Item); Spec && Spec->IsFurniture()) Known.AddUnique(Stack.Item);
    return Known;
}

// The same for finds. What lies on the ground may never have been picked up.
TArray<FName> FindEvidence(const UTownOrchardSave& Save)
{
    TArray<FName> Known=Save.Personal.DiscoveredFinds;
    const auto Note=[&](FName Id)
    {
        const auto* Spec=TownItems::Find(Id);
        if (Spec && !Spec->IsFurniture() && Id!=TownItems::Rod) Known.AddUnique(Id);
    };
    for (const auto& Stack : Save.Personal.Bag) Note(Stack.Item);
    for (const auto& Stack : Save.Personal.Storage) Note(Stack.Item);
    for (const FName Id : Save.Island.Museum) Note(Id);
    return Known;
}

bool ValidVersions(const UTownOrchardSave& Save)
{
    const auto& Island=Save.Island;
    if (Save.Version<1 || Save.Version>UTownOrchardSave::CurrentVersion || Save.Personal.Version<1 ||
        Save.Personal.Version>Save.Version || Island.Version<0 || Island.Version>Save.Version) return false;
    // No island yet means nothing of one either. Anything else is a damaged file.
    return Island.IsFounded() || (Island.IslandSeed==0 && Island.SavedUtc==FDateTime() && Island.Drops.IsEmpty() &&
        Island.Layout.Furniture.IsEmpty() && Island.Layout.Paths.IsEmpty() && Island.Layout.Rooms.IsEmpty());
}

// Reads the island only for what an old file proves about its owner.
bool ValidPersonal(const UTownOrchardSave& Save)
{
    const auto& Person=Save.Personal;
    if (!UTownInventoryComponent::IsValidSnapshot(Person.Bag)) return false;
    for (FName Id : Person.StarterReceived)
        if (!TownItems::Find(Id) || !TownItems::Find(Id)->IsFurniture()) return false;
    if (!Person.Bag.ContainsByPredicate([](const FTownStack& S){return S.Item==TownItems::Rod;})) return false;
    return UTownFriendshipComponent::IsValidSnapshot(Person.Friends) && UTownWalletComponent::IsValidBalance(Person.Coins) &&
        UTownRecipeBookComponent::IsValidSnapshot(Person.Recipes) && UTownWorkRecordComponent::IsValidSnapshot(Person.Work) &&
        UTownStorageComponent::IsValidSnapshot(Person.Storage) &&
        UTownFurnitureBookComponent::IsValidSnapshot(FurnitureEvidence(Save)) &&
        UTownFurnitureBookComponent::IsValidFinds(FindEvidence(Save));
}
}

void UTownOrchardSave::Serialize(FArchive& Ar)
{
#if WITH_DEV_AUTOMATION_TESTS
    // Tests write real old files. The game itself only saves the current version.
    if (Ar.IsSaving() && Ar.IsPersistent() && Version<SplitVersion)
    {
        Sort(false);
        const auto Held=MakeTuple(MoveTemp(Island),MoveTemp(Personal));
        Island={};
        Personal={};
        const uint32 Flags=Ar.GetPortFlags();
        Ar.SetPortFlags(Flags|PPF_UseDeprecatedProperties);
        Super::Serialize(Ar);
        Ar.SetPortFlags(Flags);
        Island=Held.Get<0>();
        Personal=Held.Get<1>();
        return;
    }
#endif
    Super::Serialize(Ar);
    if (Ar.IsLoading() && Ar.IsPersistent() && Version<SplitVersion)
    {
        Sort(true);
        SetVersion(Version);
    }
}

void UTownOrchardSave::Sort(bool bIntoRecords)
{
    // Every flat field has the same name in exactly one of the records.
    const TPair<UScriptStruct*,void*> Records[]={{FTownIslandRecord::StaticStruct(),&Island},{FTownPersonalRecord::StaticStruct(),&Personal}};
    for (TFieldIterator<FProperty> Flat(StaticClass(),EFieldIterationFlags::IncludeDeprecated);Flat;++Flat)
    {
        if (!Flat->HasAnyPropertyFlags(CPF_Deprecated)) continue;
        int32 Homes=0;
        for (const auto& Record : Records)
        {
            const auto* Home=Record.Key->FindPropertyByName(Flat->GetFName());
            if (!Home || !Home->SameType(*Flat)) continue;
            ++Homes;
            void* Old=Flat->ContainerPtrToValuePtr<void>(this);
            void* New=Home->ContainerPtrToValuePtr<void>(Record.Value);
            if (bIntoRecords) Home->CopyCompleteValue(New,Old);
            else Flat->CopyCompleteValue(Old,New);
        }
        checkf(Homes==1,TEXT("Saved field %s has %d homes"),*Flat->GetName(),Homes);
    }
}

#if WITH_DEV_AUTOMATION_TESTS
FString UTownOrchardSaveSubsystem::TestSlot;
#endif

// Empty when this world is not written to disk.
FString UTownOrchardSaveSubsystem::SlotFor(const UWorld& World)
{
#if WITH_DEV_AUTOMATION_TESTS
    // Only ever inside a disposable profile.
    if (!TestSlot.IsEmpty() && FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()).Contains(TEXT("/Saved/DecorQA/"))) return TestSlot;
#endif
    if (GIsAutomationTesting || FParse::Param(FCommandLine::Get(),TEXT("TownNoSave"))) return {};
    return World.WorldType==EWorldType::PIE ? TEXT("Orchard_Editor") : TEXT("Orchard");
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
    if (!OpenFile()) return;
    bool bUpgradeGifts=false;
    bool bFounded=false;
    if (File.Exists())
    {
        const auto* Data=File.Read();
        bFounded=!Data || Data->Island.IsFounded();
        if (!(bFounded ? Restore(Player,Data) : RestorePersonal(Player,Data)))
        {
            Refuse(NSLOCTEXT("Town","NoLoad","저장 파일을 읽지 못해 자동 저장을 중지했어요."));
            return;
        }
        if (!KeepOld(*Data)) return;
        bUpgradeGifts=Data->Personal.Version<9;
    }
    if (!bFounded)
    {
        // Nobody has lived here yet. The seed is written with the first save.
        GetWorld()->GetSubsystem<UTownClockSubsystem>()->StartNew();
        GetWorld()->GetSubsystem<UTownIslandSubsystem>()->Discover();
        GetWorld()->GetSubsystem<UTownStyleSubsystem>()->GiveFirstClothes(*Player);
    }
    Owner = Player;
    bNewIsland = !bFounded;
    WatchPerson(*Player);
    WatchIsland(*Player);
    // Old profiles still get their queued upgrades. A new player opens the parcel explicitly.
    if (bUpgradeGifts) OfferFurniture(Player);
    Write();
    UE_LOG(LogTemp,Display,TEXT("At home on island %d at %s, saved as %s"),GetWorld()->GetSubsystem<UTownIslandSubsystem>()->Seed(),
        *GetWorld()->GetSubsystem<UTownClockSubsystem>()->Calendar().ToString(),*File.GetName());
}

void UTownOrchardSaveSubsystem::StartAway(ATownCharacterBase* Player)
{
    if (!Player || Owner.IsValid()) return;
    // The host fills only its own copy of the bag.
    if (!Player->Inventory->Count(TownItems::Rod)) Player->Inventory->TryAdd(TownItems::Rod);
    if (!OpenFile()) return;
    bool bUpgradeGifts=false;
    if (File.Exists())
    {
        auto* Data=File.Read();
        if (!RestorePersonal(Player,Data))
        {
            Refuse(NSLOCTEXT("Town","NoLoad","저장 파일을 읽지 못해 자동 저장을 중지했어요."));
            return;
        }
        if (!KeepOld(*Data)) return;
        bUpgradeGifts=Data->Personal.Version<9;
        Home=Data;
    }
    else
    {
        // Visiting before ever living on an island of our own.
        Home=NewObject<UTownOrchardSave>(this);
        Home->SetVersion(UTownOrchardSave::CurrentVersion);
        Home->Island.Version=0;
    }
    Owner=Player;
    WatchPerson(*Player);
    // A lost connection takes the character away before the world ends.
    Player->OnEndPlay.AddDynamic(this,&ThisClass::OnGone);
    if (bUpgradeGifts) OfferFurniture(Player);
    Write();
}

// False when this world is not saved at all.
bool UTownOrchardSaveSubsystem::OpenFile()
{
    const FString Slot=SlotFor(*GetWorld());
    if (Slot.IsEmpty()) return false;
    const auto* Game=GetWorld()->GetGameInstance();
    const FString Mine=Game ? Game->GetSubsystem<UTownSaveClaims>()->Claim(Slot) : Slot;
    if (Mine!=Slot)
        GetWorld()->GetSubsystem<UTownFeedback>()->Notify(
            Mine.IsEmpty() ? NSLOCTEXT("Town","NoWindow","게임이 너무 많이 열려 있어 이 창은 저장하지 않아요.") :
                NSLOCTEXT("Town","OtherWindow","게임이 이미 열려 있어 이 창은 따로 저장해요."),TEXT("Full"));
    File.Open(Mine);
    return !Mine.IsEmpty();
}

bool UTownOrchardSaveSubsystem::KeepOld(const UTownOrchardSave& Data)
{
    if (Data.Version>=UTownOrchardSave::CurrentVersion || File.Preserve(Data.Version)) return true;
    Refuse(NSLOCTEXT("Town","NoCopy","이전 저장의 사본을 만들지 못해 자동 저장을 중지했어요."));
    return false;
}

// Everything that belongs to one person, wherever they are.
void UTownOrchardSaveSubsystem::WatchPerson(ATownCharacterBase& Player)
{
    Player.Inventory->OnChanged.AddDynamic(this,&ThisClass::Schedule);
    Player.GetAbilitySystemComponent()->RegisterGameplayTagEvent(TownTags::Rod).AddWeakLambda(
        this,[this](FGameplayTag,int32) { Schedule(); });
    if (auto* Book=Player.FindComponentByClass<UTownFurnitureBookComponent>()) Book->OnChanged.AddUObject(this,&ThisClass::Schedule);
    if (auto* Bond=Player.FindComponentByClass<UTownFriendshipComponent>()) Bond->OnChanged.AddUObject(this,&ThisClass::Schedule);
    if (auto* Wallet=Player.FindComponentByClass<UTownWalletComponent>()) Wallet->OnChanged.AddUObject(this,&ThisClass::Schedule);
    if (auto* Book=Player.FindComponentByClass<UTownRecipeBookComponent>()) Book->OnChanged.AddUObject(this,&ThisClass::Schedule);
    if (auto* Work=Player.FindComponentByClass<UTownWorkRecordComponent>()) Work->OnChanged.AddUObject(this,&ThisClass::Schedule);
    if (auto* Storage=Player.FindComponentByClass<UTownStorageComponent>()) Storage->OnChanged.AddUObject(this,&ThisClass::Schedule);
    if (auto* Closet=Player.FindComponentByClass<UTownWardrobeComponent>()) Closet->OnChanged.AddUObject(this,&ThisClass::Schedule);
    FWorldDelegates::OnWorldBeginTearDown.AddUObject(this,&ThisClass::OnLeaving);
}

void UTownOrchardSaveSubsystem::WatchIsland(ATownCharacterBase& Host)
{
    GetWorld()->GetSubsystem<UTownNetSubsystem>()->OnChanged.AddUObject(this,&ThisClass::Schedule);
    GetWorld()->GetSubsystem<UTownGardenSubsystem>()->OnChanged.AddUObject(this,&ThisClass::Schedule);
    GetWorld()->GetSubsystem<UTownDigSubsystem>()->OnChanged.AddUObject(this,&ThisClass::Schedule);
    GetWorld()->GetSubsystem<UTownHarvestSubsystem>()->OnWorldItemsChanged.AddUObject(this,&ThisClass::Schedule);
    GetWorld()->GetSubsystem<UTownDecorationSubsystem>()->OnChanged.AddUObject(this,&ThisClass::Schedule);
    GetWorld()->GetSubsystem<UTownClockSubsystem>()->OnPhaseChanged.AddWeakLambda(this,[this](int32,ETownPhase) { Schedule(); });
    GetWorld()->GetSubsystem<UTownShopSubsystem>()->OnChanged.AddUObject(this,&ThisClass::Schedule);
    GetWorld()->GetSubsystem<UTownMuseumSubsystem>()->OnChanged.AddUObject(this,&ThisClass::Schedule);
    GetWorld()->GetSubsystem<UTownCafeStaffSubsystem>()->OnChanged.AddUObject(this,&ThisClass::Schedule);
    if (auto* Cafe=GetWorld()->GetSubsystem<UTownCafeSubsystem>()->Building()) Cafe->Stock->OnChanged.AddUObject(this,&ThisClass::Schedule);
    if (auto* Business=Host.FindComponentByClass<UTownBusinessComponent>()) Business->OnChanged.AddUObject(this,&ThisClass::Schedule);
    if (auto* Staff=Host.FindComponentByClass<UTownStaffComponent>()) Staff->OnChanged.AddUObject(this,&ThisClass::Schedule);
    if (auto* Ledger=Host.FindComponentByClass<UTownLedgerComponent>()) Ledger->OnChanged.AddUObject(this,&ThisClass::Schedule);
    if (auto* Shelf=Host.FindComponentByClass<UTownCafeStockComponent>()) Shelf->OnChanged.AddUObject(this,&ThisClass::Schedule);
    if (auto* Loan=Host.FindComponentByClass<UTownLoanComponent>()) Loan->OnChanged.AddUObject(this,&ThisClass::Schedule);
    // Time passes without any other change. Lose at most a minute of it.
    GetWorld()->GetTimerManager().SetTimer(Heartbeat,this,&ThisClass::Schedule,60.f,true);
}

void UTownOrchardSaveSubsystem::Refuse(const FText& Reason) const
{
    UE_LOG(LogTemp,Warning,TEXT("Cannot read %s. Autosave disabled to preserve the original."),*File.GetName());
    GetWorld()->GetSubsystem<UTownFeedback>()->Notify(Reason,TEXT("Full"));
}

int32 UTownOrchardSaveSubsystem::PendingGifts() const
{
    int32 Count=0;
    for (const auto& Gift : MovingGifts()) Count+=!StarterReceived.Contains(Gift.Item);
    return Count;
}

FGuid UTownOrchardSaveSubsystem::VisitorId()
{
    if (!Visitor.IsValid())
    {
        Visitor=FGuid::NewGuid();
        Schedule();
    }
    return Visitor;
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
    Data->Island=CaptureIsland(*Player);
    Data->Personal=CapturePersonal(*Player);
    Data->SetVersion(UTownOrchardSave::CurrentVersion);
    return Data;
}

FTownPersonalRecord UTownOrchardSaveSubsystem::CapturePersonal(const ATownCharacterBase& Player) const
{
    FTownPersonalRecord Data;
    Data.Version=UTownOrchardSave::CurrentVersion;
    if (const auto* Book=Player.FindComponentByClass<UTownFurnitureBookComponent>())
    {
        Data.DiscoveredFurniture=Book->Snapshot();
        Data.DiscoveredFinds=Book->FoundSnapshot();
    }
    if (const auto* Storage=Player.FindComponentByClass<UTownStorageComponent>()) Data.Storage=Storage->Snapshot();
    if (const auto* Bond=Player.FindComponentByClass<UTownFriendshipComponent>()) Data.Friends=Bond->Snapshot();
    if (const auto* Wallet=Player.FindComponentByClass<UTownWalletComponent>()) Data.Coins=Wallet->Balance();
    if (const auto* Book=Player.FindComponentByClass<UTownRecipeBookComponent>()) Data.Recipes=Book->Snapshot();
    if (const auto* Work=Player.FindComponentByClass<UTownWorkRecordComponent>()) Data.Work=Work->Snapshot();
    Data.StarterReceived=StarterReceived;
    Data.Visitor=Visitor;
    Data.Name=UTownNameSubsystem::Chosen(&Player);
    Data.Style=UTownStyleSubsystem::Chosen(&Player);
    Data.Clothes=GetWorld()->GetSubsystem<UTownWardrobeSubsystem>()->Owned(Player);
    Data.Bag=Player.Inventory->Snapshot();
    Data.bRodEquipped=Player.GetAbilitySystemComponent()->HasMatchingGameplayTag(TownTags::Rod);
    return Data;
}

FTownIslandRecord UTownOrchardSaveSubsystem::CaptureIsland(const ATownCharacterBase& Host) const
{
    FTownIslandRecord Data;
    Data.Version=UTownOrchardSave::CurrentVersion;
    const auto* Clock=GetWorld()->GetSubsystem<UTownClockSubsystem>();
    Data.Clock=Clock->Elapsed();
    Data.FirstDate=Clock->Epoch();
    Data.SavedUtc=Clock->UtcStamp();
    Data.Plants=GetWorld()->GetSubsystem<UTownGardenSubsystem>()->Snapshot();
    Data.Net=GetWorld()->GetSubsystem<UTownNetSubsystem>()->Snapshot();
    Data.Buried=GetWorld()->GetSubsystem<UTownDigSubsystem>()->Snapshot();
    Data.Shop=GetWorld()->GetSubsystem<UTownShopSubsystem>()->Snapshot();
    Data.Forage=GetWorld()->GetSubsystem<UTownForageSubsystem>()->LastQuarter();
    if (const auto* Cafe=GetWorld()->GetSubsystem<UTownCafeSubsystem>()->Building()) Data.Cafe=Cafe->Stock->Snapshot();
    // The host's shop and loan live on the host's character.
    if (const auto* Business=Host.FindComponentByClass<UTownBusinessComponent>()) Data.Business=Business->Get();
    if (const auto* Staff=Host.FindComponentByClass<UTownStaffComponent>()) Data.Staff=Staff->Contracts();
    if (const auto* Ledger=Host.FindComponentByClass<UTownLedgerComponent>()) Data.Ledger=Ledger->Get();
    if (const auto* Shelf=Host.FindComponentByClass<UTownCafeStockComponent>()) Data.Shelf=Shelf->Snapshot();
    if (const auto* Loan=Host.FindComponentByClass<UTownLoanComponent>()) Data.Loan=Loan->Owed();
    Data.Museum=GetWorld()->GetSubsystem<UTownMuseumSubsystem>()->Snapshot();
    Data.Layout=GetWorld()->GetSubsystem<UTownDecorationSubsystem>()->Snapshot();
    const auto* Barista=GetWorld()->GetSubsystem<UTownCafeStaffSubsystem>();
    Data.CafeEmployee=Barista->Employee();
    Data.CafeTill=Barista->Till();
    Data.IslandSeed=GetWorld()->GetSubsystem<UTownIslandSubsystem>()->Seed();
    for (TActorIterator<ATownAppleTree> Tree(GetWorld()); Tree; ++Tree)
        if (!Tree->TreeId.IsNone() && !Tree->IsRipe()) Data.FruitTimers.Add(Tree->TreeId,Tree->Remaining());
    auto* Rooms = GetWorld()->GetSubsystem<UTownRoomSubsystem>();
    for (TActorIterator<ATownPickup> Drop(GetWorld()); Drop; ++Drop)
    {
        if (Drop->ItemId().IsNone()) continue;
        auto& Record = Data.Drops.AddDefaulted_GetRef();
        Record.Item = Drop->ItemId();
        Record.Position = Drop->RestLocation();
        Record.Address = Rooms->ToLocalPosition(Record.Position);
    }
    return Data;
}

bool UTownOrchardSaveSubsystem::Restore(ATownCharacterBase* Player,const UTownOrchardSave* Save)
{
    TArray<FName> Lifted;
    if (!IsValid(Player) || Player->GetWorld()!=GetWorld() || !Save || !ValidVersions(*Save) || !Save->Island.IsFounded() ||
        !ValidPersonal(*Save) || !BuildIsland(Player,Save->Island,Lifted)) return false;
    Equip(Player,*Save);
    HandOver(Player,Lifted);
    return true;
}

bool UTownOrchardSaveSubsystem::RestoreIsland(ATownCharacterBase* Host,const UTownOrchardSave* Save)
{
    TArray<FName> Lifted;
    if (!IsValid(Host) || Host->GetWorld()!=GetWorld() || !Save || !ValidVersions(*Save) || !Save->Island.IsFounded() ||
        !BuildIsland(Host,Save->Island,Lifted)) return false;
    HandOver(Host,Lifted);
    return true;
}

bool UTownOrchardSaveSubsystem::RestorePersonal(ATownCharacterBase* Player,const UTownOrchardSave* Save)
{
    if (!IsValid(Player) || Player->GetWorld()!=GetWorld() || !Save || !ValidVersions(*Save) || !ValidPersonal(*Save)) return false;
    Equip(Player,*Save);
    return true;
}

// Furniture that had to give way to new scenery goes back to the bag, or is paid for in full.
void UTownOrchardSaveSubsystem::HandOver(ATownCharacterBase* Player,const TArray<FName>& Lifted)
{
    auto* Wallet=Player->FindComponentByClass<UTownWalletComponent>();
    for (const FName Item : Lifted)
        if (const auto* Spec=TownItems::Find(Item); Spec && !Player->Inventory->TryAdd(Item) && Wallet) Wallet->Earn(Spec->Price);
}

void UTownOrchardSaveSubsystem::Equip(ATownCharacterBase* Player,const UTownOrchardSave& Save)
{
    const auto& Person=Save.Personal;
    const auto Known=FurnitureEvidence(Save),Found=FindEvidence(Save);
    auto* ASC=Player->GetAbilitySystemComponent();
    if (auto* Spec=ASC->FindAbilitySpecFromClass(UTownFieldAbility::StaticClass())) ASC->CancelAbilityHandle(Spec->Handle);
    StarterReceived=Person.StarterReceived;
    Visitor=Person.Visitor;
    GetWorld()->GetSubsystem<UTownNameSubsystem>()->Restore(*Player,Person.Name);
    GetWorld()->GetSubsystem<UTownStyleSubsystem>()->Restore(*Player,Person.Style);
    GetWorld()->GetSubsystem<UTownWardrobeSubsystem>()->Restore(*Player,Person.Clothes);
    if (auto* Bond=Player->FindComponentByClass<UTownFriendshipComponent>()) Bond->Restore(Person.Friends);
    if (auto* Wallet=Player->FindComponentByClass<UTownWalletComponent>()) Wallet->Restore(Person.Coins);
    if (auto* Book=Player->FindComponentByClass<UTownRecipeBookComponent>()) Book->Restore(Person.Recipes);
    if (auto* Work=Player->FindComponentByClass<UTownWorkRecordComponent>()) Work->Restore(Person.Work);
    if (Person.Version<4)
    {
        // Doors were open to everyone before invitations. Never lock the player's own belongings inside.
        const auto* Neighbors=GetWorld()->GetSubsystem<UTownNeighborSubsystem>();
        for (const auto& Entry : Save.Island.Layout.Rooms) Neighbors->OpenHome(Player,Entry.Key);
        for (const auto& Record : Save.Island.Drops) Neighbors->OpenHome(Player,Record.Address);
    }
    if (auto* Book=Player->FindComponentByClass<UTownFurnitureBookComponent>()) verify(Book->Restore(Known,Found));
    if (auto* Storage=Player->FindComponentByClass<UTownStorageComponent>()) verify(Storage->Restore(Person.Storage));
    verify(Player->Inventory->Restore(Person.Bag));
    for (const auto& Tool : TownFieldTools::List())
        ASC->SetLooseGameplayTagCount(Tool.Tag,Tool.Tag==TownTags::Rod && Person.bRodEquipped ? 1 : 0);
}

bool UTownOrchardSaveSubsystem::BuildIsland(ATownCharacterBase* Host,const FTownIslandRecord& Record,TArray<FName>& Lifted)
{
    for (const auto& Drop : Record.Drops)
        if (!TownItems::IsPickup(Drop.Item) || Drop.Position.ContainsNaN()) return false;
    for (const auto& Entry : Record.FruitTimers)
        if (!FMath::IsFinite(Entry.Value) || Entry.Value<0.f) return false;
    // Furniture, plants and drops are checked against the island they were left on.
    auto* Ground=GetWorld()->GetSubsystem<UTownIslandSubsystem>();
    const int32 Before=Ground->Seed();
    if (!Ground->Restore(Record.IslandSeed)) return false;
    bool bSettled=false;
    ON_SCOPE_EXIT { if (!bSettled) Ground->Restore(Before); };
    using Time=UTownClockSubsystem;
    const bool bField=Record.Version>=12;
    const auto Epoch=bField ? Record.FirstDate : Time::LegacyDate();
    if (!Time::ValidTime(Record.Clock,Epoch)) return false;
    const int32 SavedDay=TownField::Date(Time::CalendarAt(Record.Clock,Epoch));
    auto* Garden=GetWorld()->GetSubsystem<UTownGardenSubsystem>();
    auto* Dig=GetWorld()->GetSubsystem<UTownDigSubsystem>();
    if (bField && (Record.SavedUtc.GetTicks()<0 || Record.SavedUtc>FDateTime::MaxValue() ||
        !Garden->Valid(Record.Plants,SavedDay,Record.Layout) || !Dig->Valid(Record.Buried,SavedDay) ||
        !UTownNetSubsystem::Valid(Record.Net,SavedDay))) return false;
    const double Resumed=bField ? Time::ResumeAt(Record.Clock,Epoch,Record.SavedUtc,Time::UtcStamp()) : Record.Clock;
    const double Offline=Resumed-Record.Clock;
    if (!UTownShopSubsystem::IsValidSnapshot(Record.Shop) || !UTownCafeStockComponent::IsValidSnapshot(Record.Cafe) ||
        !UTownBusinessComponent::IsValidSnapshot(Record.Business) || !UTownStaffComponent::IsValidSnapshot(Record.Staff) ||
        !UTownLedgerComponent::IsValidSnapshot(Record.Ledger) || !UTownCafeStockComponent::IsValidSnapshot(Record.Shelf) ||
        !UTownLoanComponent::IsValidSnapshot(Record.Loan) || !UTownMuseumSubsystem::IsValidSnapshot(Record.Museum) ||
        !UTownCafeStaffSubsystem::IsValidSnapshot(Record.CafeTill)) return false;

    auto* Decoration=GetWorld()->GetSubsystem<UTownDecorationSubsystem>();
    auto Layout=Record.Layout;
    // The stall (5), the cafe (6), the three public buildings and the village manager (8) came after these saves.
    if (Record.Version<8) Lifted=Decoration->MakeRoom(Layout);

    TArray<ATownPickup*> Previous;
    for (TActorIterator<ATownPickup> It(GetWorld()); It; ++It) Previous.Add(*It);
    TArray<ATownPickup*> Created;
    auto* Harvest = GetWorld()->GetSubsystem<UTownHarvestSubsystem>();
    auto* Rooms = GetWorld()->GetSubsystem<UTownRoomSubsystem>();
    for (const auto& Drop : Record.Drops)
    {
        FVector Position = Drop.Position;
        if (!Rooms->ToWorldPosition(Drop.Address,Position)) break;
        if (Record.Version<8 && Drop.Address.IsNone()) Position=Decoration->ClearSpot(Position);
        auto* Item = Harvest->SpawnItem(Drop.Item,Position,Position,0.f,true);
        if (!Item) break;
        Created.Add(Item);
    }
    if (Created.Num()!=Record.Drops.Num() || !Decoration->Restore(Layout))
    {
        for (auto* Item : Created) Item->Destroy();
        return false;
    }
    bSettled=true;
    // Settled into the old purse. Nobody is left at a counter from before the load.
    if (auto* Shop=GetWorld()->GetSubsystem<UTownBusinessSubsystem>()) Shop->Close(Host);
    if (auto* Spec=Host->GetAbilitySystemComponent()->FindAbilitySpecFromClass(UTownFieldAbility::StaticClass()))
        Host->GetAbilitySystemComponent()->CancelAbilityHandle(Spec->Handle);
    verify(GetWorld()->GetSubsystem<UTownClockSubsystem>()->Restore(Resumed,Epoch));
    GetWorld()->GetSubsystem<UTownShopSubsystem>()->Restore(Record.Shop,Record.Version<9);
    GetWorld()->GetSubsystem<UTownForageSubsystem>()->Restore(Record.Forage);
    if (auto* Cafe=GetWorld()->GetSubsystem<UTownCafeSubsystem>()->Building()) Cafe->Stock->Restore(Record.Cafe);
    if (auto* Shop=GetWorld()->GetSubsystem<UTownBusinessSubsystem>())
    {
        if (auto* Business=Host->FindComponentByClass<UTownBusinessComponent>()) Business->Restore(Record.Business);
        if (auto* Staff=Host->FindComponentByClass<UTownStaffComponent>()) Staff->Restore(Record.Staff);
        if (auto* Ledger=Host->FindComponentByClass<UTownLedgerComponent>()) Ledger->Restore(Record.Ledger);
        if (auto* Shelf=Host->FindComponentByClass<UTownCafeStockComponent>()) Shelf->Restore(Record.Shelf);
        Shop->Adopt(Host);
    }
    if (auto* Loan=Host->FindComponentByClass<UTownLoanComponent>()) Loan->Restore(Record.Loan);
    GetWorld()->GetSubsystem<UTownMuseumSubsystem>()->Restore(Record.Museum);
    Garden->Restore(bField ? Record.Plants : TArray<FTownPlant>{});
    Dig->Restore(bField ? Record.Buried : FTownDigRecord{});
    GetWorld()->GetSubsystem<UTownNetSubsystem>()->Restore(bField ? Record.Net : FTownNetRecord{});
    verify(GetWorld()->GetSubsystem<UTownCafeStaffSubsystem>()->Restore(Record.CafeEmployee,Record.CafeTill));
    for (auto* Item : Previous) Item->Destroy();
    for (TActorIterator<ATownAppleTree> Tree(GetWorld()); Tree; ++Tree)
    {
        const float Left = Record.FruitTimers.FindRef(Tree->TreeId);
        Tree->SetRemaining(FMath::Min(Left, Tree->RegrowSeconds)-float(Offline));
    }
    return true;
}

void UTownOrchardSaveSubsystem::Schedule()
{
    // Never serialize midway through a pickup or a group of three falling fruit.
    if (Owner.IsValid()) GetWorld()->GetTimerManager().SetTimer(Pending,this,&ThisClass::Write,.35f,false);
}

void UTownOrchardSaveSubsystem::Write()
{
    auto* Data=Home.Get();
    if (!Data) Data=Capture(Owner.Get());
    else if (const auto* Guest=Owner.Get())
    {
        Data->Personal=CapturePersonal(*Guest);
        Data->Version=UTownOrchardSave::CurrentVersion;
    }
    else return;
    if (Data && !File.Write(Data))
        GetWorld()->GetSubsystem<UTownFeedback>()->Notify(
            NSLOCTEXT("Town","NoSave","가방을 저장하지 못했어요."),TEXT("Full"));
}

void UTownOrchardSaveSubsystem::OnLeaving(UWorld* World)
{
    if (World == GetWorld()) Write();
}

void UTownOrchardSaveSubsystem::OnGone(AActor* Player,EEndPlayReason::Type Reason)
{
    if (Player==Owner.Get()) Write();
}

void UTownOrchardSaveSubsystem::Deinitialize()
{
    FWorldDelegates::OnWorldBeginTearDown.RemoveAll(this);
    GetWorld()->GetTimerManager().ClearTimer(Pending);
    GetWorld()->GetTimerManager().ClearTimer(Heartbeat);
    if (Owner.IsValid())
    {
        Owner->OnEndPlay.RemoveDynamic(this,&ThisClass::OnGone);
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
        if (auto* Closet=Owner->FindComponentByClass<UTownWardrobeComponent>()) Closet->OnChanged.RemoveAll(this);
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
