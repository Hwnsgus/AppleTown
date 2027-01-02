#pragma once

#include "Business/Cafe/TownCafeStockComponent.h"
#include "Business/Employment/TownStaffComponent.h"
#include "Business/Employment/TownWorkRecordComponent.h"
#include "Business/Startup/TownBusinessComponent.h"
#include "Business/Startup/TownLedgerComponent.h"
#include "GameFramework/SaveGame.h"
#include "Core/Inventory/TownItems.h"
#include "Subsystems/WorldSubsystem.h"
#include "Core/Time/TownClockSubsystem.h"
#include "Core/Wallet/TownWalletComponent.h"
#include "Player/Customization/TownClothes.h"
#include "Player/Customization/TownStyle.h"
#include "Player/Friendship/TownFriendshipComponent.h"
#include "Town/Decoration/TownDecorationTypes.h"
#include "Town/Housing/TownLoanComponent.h"
#include "Town/Save/TownSaveSlot.h"
#include "Town/Shop/TownShopSubsystem.h"
#include "Town/Harvest/TownGardenSubsystem.h"
#include "Town/Harvest/TownDigSubsystem.h"
#include "Town/Harvest/TownNetSubsystem.h"
#include "TownOrchardSave.generated.h"

class ATownCharacterBase;

USTRUCT()
struct FTownDroppedRecord
{
    GENERATED_BODY()

    UPROPERTY(SaveGame)
    FName Item;

    UPROPERTY(SaveGame)
    FVector Position = FVector::ZeroVector;

    // Unset on the island, including saves from before interiors were added.
    UPROPERTY(SaveGame)
    FName Address;
};

// Everything that belongs to the island and stays with its host.
USTRUCT()
struct SUBPROJECT_API FTownIslandRecord
{
    GENERATED_BODY()

    // The rules this island was last written under. Zero means its owner has only visited others so far.
    UPROPERTY(SaveGame)
    int32 Version = 0;

    UPROPERTY(SaveGame)
    TArray<FTownDroppedRecord> Drops;
    UPROPERTY(SaveGame)
    TMap<FName,float> FruitTimers;
    UPROPERTY(SaveGame)
    FTownIslandLayout Layout;

    UPROPERTY(SaveGame)
    double Clock = UTownClockSubsystem::FirstMorning;
    // A local calendar anchor and an independent UTC offline stamp.
    UPROPERTY(SaveGame)
    FDateTime FirstDate = UTownClockSubsystem::LegacyDate();
    UPROPERTY(SaveGame)
    FDateTime SavedUtc;
    // Zero is the original hand-made island.
    UPROPERTY(SaveGame)
    int32 IslandSeed = 0;

    UPROPERTY(SaveGame)
    FTownShopRecord Shop;
    // The quarter whose materials already lie on the island.
    UPROPERTY(SaveGame)
    int32 Forage = INDEX_NONE;

    UPROPERTY(SaveGame)
    FTownCafeRecord Cafe;
    UPROPERTY(SaveGame)
    FName CafeEmployee;
    UPROPERTY(SaveGame)
    int32 CafeTill = 0;

    // The host's own shop.
    UPROPERTY(SaveGame)
    FTownBusinessPlan Business;
    UPROPERTY(SaveGame)
    TArray<FTownContract> Staff;
    UPROPERTY(SaveGame)
    FTownLedger Ledger;
    UPROPERTY(SaveGame)
    FTownCafeRecord Shelf;

    UPROPERTY(SaveGame)
    int32 Loan = UTownLoanComponent::Principal;
    UPROPERTY(SaveGame)
    TArray<FName> Museum;

    UPROPERTY(SaveGame)
    TArray<FTownPlant> Plants;
    UPROPERTY(SaveGame)
    FTownDigRecord Buried;
    UPROPERTY(SaveGame)
    FTownNetRecord Net;

    bool IsFounded() const { return Version>0; }
};

// Everything that travels with one person, also to somebody else's island.
USTRUCT()
struct SUBPROJECT_API FTownPersonalRecord
{
    GENERATED_BODY()

    UPROPERTY(SaveGame)
    int32 Version = 0;

    UPROPERTY(SaveGame)
    TArray<FTownStack> Bag;
    UPROPERTY(SaveGame)
    bool bRodEquipped = false;
    UPROPERTY(SaveGame)
    TArray<FTownStack> Storage;
    UPROPERTY(SaveGame)
    int32 Coins = UTownWalletComponent::Starting;
    UPROPERTY(SaveGame)
    TArray<FName> Recipes;
    UPROPERTY(SaveGame)
    TArray<FTownFriendship> Friends;
    UPROPERTY(SaveGame)
    FTownWorkHistory Work;
    // Moving gifts already handed over.
    UPROPERTY(SaveGame)
    TSet<FName> StarterReceived;
    // IDs remain here even after the last copy is sold or installed.
    UPROPERTY(SaveGame)
    TArray<FName> DiscoveredFurniture;
    UPROPERTY(SaveGame)
    TArray<FName> DiscoveredFinds;
    // Made up once. Hosts tell visitors apart by it. Older files get one when they are next written.
    UPROPERTY(SaveGame)
    FGuid Visitor;
    // What friends call this player. Empty until they have been asked.
    UPROPERTY(SaveGame)
    FString Name;
    // What they look like. Files from before this, and IDs that are no longer in the list, show the original look.
    UPROPERTY(SaveGame)
    FTownStyle Style;
    // Hats and outfits of their own. Empty only in files from before the clothes shop: what they wear was all they had.
    UPROPERTY(SaveGame)
    TArray<FTownOwnedCloth> Clothes;
};

// One file holds both records, so an item can never be written in one place and missing from the other.
UCLASS()
class SUBPROJECT_API UTownOrchardSave : public USaveGame
{
    GENERATED_BODY()
public:
    static constexpr int32 CurrentVersion=13;

    // The layout of the file. Each record also keeps the version of its own contents.
    UPROPERTY(SaveGame)
    int32 Version = 1;

    UPROPERTY(SaveGame)
    FTownIslandRecord Island;

    UPROPERTY(SaveGame)
    FTownPersonalRecord Personal;

    void SetVersion(int32 Number) { Version=Island.Version=Personal.Version=Number; }
    // Versions before 13 are sorted into the two records while they are read.
    virtual void Serialize(FArchive& Ar) override;

private:
    static constexpr int32 SplitVersion=13;
    void Sort(bool bIntoRecords);

    // The flat layout of versions 1 to 12. Read, never written. Names and defaults must stay as they were,
    // because a file leaves out everything that equals its default.
    UPROPERTY()
    TArray<FTownStack> Bag_DEPRECATED;
    UPROPERTY()
    bool bRodEquipped_DEPRECATED = false;
    UPROPERTY()
    TArray<FTownDroppedRecord> Drops_DEPRECATED;
    UPROPERTY()
    TMap<FName,float> FruitTimers_DEPRECATED;
    UPROPERTY()
    FTownIslandLayout Layout_DEPRECATED;
    UPROPERTY()
    TSet<FName> StarterReceived_DEPRECATED;
    // Version 4.
    UPROPERTY()
    double Clock_DEPRECATED = UTownClockSubsystem::FirstMorning;
    UPROPERTY()
    TArray<FTownFriendship> Friends_DEPRECATED;
    // Version 5. Older files start with the same coins as a new village.
    UPROPERTY()
    int32 Coins_DEPRECATED = UTownWalletComponent::Starting;
    UPROPERTY()
    TArray<FName> Recipes_DEPRECATED;
    UPROPERTY()
    FTownShopRecord Shop_DEPRECATED;
    UPROPERTY()
    int32 Forage_DEPRECATED = INDEX_NONE;
    // Version 6. Older files have never worked at the cafe.
    UPROPERTY()
    FTownCafeRecord Cafe_DEPRECATED;
    UPROPERTY()
    FTownWorkHistory Work_DEPRECATED;
    // Version 7. Older files have no shop of their own.
    UPROPERTY()
    FTownBusinessPlan Business_DEPRECATED;
    UPROPERTY()
    TArray<FTownContract> Staff_DEPRECATED;
    UPROPERTY()
    FTownLedger Ledger_DEPRECATED;
    UPROPERTY()
    FTownCafeRecord Shelf_DEPRECATED;
    // Version 8. Older files start with the whole loan and an empty museum.
    UPROPERTY()
    int32 Loan_DEPRECATED = UTownLoanComponent::Principal;
    UPROPERTY()
    TArray<FName> Museum_DEPRECATED;
    // Version 9.
    UPROPERTY()
    TArray<FName> DiscoveredFurniture_DEPRECATED;
    // Version 10. Older files start with an empty storage and only the finds that can be proven.
    UPROPERTY()
    TArray<FName> DiscoveredFinds_DEPRECATED;
    UPROPERTY()
    TArray<FTownStack> Storage_DEPRECATED;
    // Version 11. Older files have nobody at the cafe yet, an empty till there, and the original island (0).
    UPROPERTY()
    FName CafeEmployee_DEPRECATED;
    UPROPERTY()
    int32 CafeTill_DEPRECATED = 0;
    UPROPERTY()
    int32 IslandSeed_DEPRECATED = 0;
    // Version 12.
    UPROPERTY()
    FDateTime FirstDate_DEPRECATED = UTownClockSubsystem::LegacyDate();
    UPROPERTY()
    FDateTime SavedUtc_DEPRECATED;
    UPROPERTY()
    TArray<FTownPlant> Plants_DEPRECATED;
    UPROPERTY()
    FTownDigRecord Buried_DEPRECATED;
    UPROPERTY()
    FTownNetRecord Net_DEPRECATED;
};

// A local snapshot for one orchard. The editor and standalone game have separate profiles.
UCLASS()
class SUBPROJECT_API UTownOrchardSaveSubsystem : public UWorldSubsystem
{
    GENERATED_BODY()
public:
    void Start(ATownCharacterBase* Player);
    // On somebody else's island. Only the belongings in the file are read and written. Our own island in it stays untouched.
    void StartAway(ATownCharacterBase* Player);
    virtual void Deinitialize() override;
    UTownOrchardSave* Capture(ATownCharacterBase* Player) const;
    FTownIslandRecord CaptureIsland(const ATownCharacterBase& Host) const;
    FTownPersonalRecord CapturePersonal(const ATownCharacterBase& Player) const;
    // Each of these changes nothing unless it returns true.
    bool Restore(ATownCharacterBase* Player,const UTownOrchardSave* Save);
    bool RestoreIsland(ATownCharacterBase* Host,const UTownOrchardSave* Save);
    bool RestorePersonal(ATownCharacterBase* Player,const UTownOrchardSave* Save);
    bool OfferFurniture(ATownCharacterBase* Player);
    int32 PendingGifts() const;
    FGuid VisitorId();
    // What happens from now on is written to disk.
    bool IsKeeping() const { return Owner.IsValid(); }
    // The player has moved here just now. False from the next start on.
    bool IsNewIsland() const { return bNewIsland; }
    UFUNCTION()
    void Schedule();
#if WITH_DEV_AUTOMATION_TESTS
    // Lets a test write to its own file although saving is off during automation.
    static FString TestSlot;
#endif
private:
    static FString SlotFor(const UWorld& World);
    TWeakObjectPtr<ATownCharacterBase> Owner;
    TSet<FName> StarterReceived;
    FGuid Visitor;
    bool bOffering = false;
    bool bNewIsland = false;
    FTownSaveSlot File;
    // The file as it was when a visit began. Its island goes back to disk unchanged.
    UPROPERTY()
    TObjectPtr<UTownOrchardSave> Home;
    FTimerHandle Pending;
    FTimerHandle Heartbeat;
    bool BuildIsland(ATownCharacterBase* Host,const FTownIslandRecord& Record,TArray<FName>& Lifted);
    void Equip(ATownCharacterBase* Player,const UTownOrchardSave& Save);
    void HandOver(ATownCharacterBase* Player,const TArray<FName>& Lifted);
    void Refuse(const FText& Reason) const;
    bool OpenFile();
    bool KeepOld(const UTownOrchardSave& Data);
    void WatchPerson(ATownCharacterBase& Player);
    void WatchIsland(ATownCharacterBase& Host);
    UFUNCTION()
    void OnGone(AActor* Player,EEndPlayReason::Type Reason);
    void Write();
    void OnLeaving(UWorld* World);
};
