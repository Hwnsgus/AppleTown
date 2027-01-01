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
#include "Player/Friendship/TownFriendshipComponent.h"
#include "Town/Decoration/TownDecorationTypes.h"
#include "Town/Housing/TownLoanComponent.h"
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

UCLASS()
class SUBPROJECT_API UTownOrchardSave : public USaveGame
{
    GENERATED_BODY()
public:
    static constexpr int32 CurrentVersion=12;

    UPROPERTY(SaveGame)
    int32 Version = 1;

    UPROPERTY(SaveGame)
    TArray<FTownStack> Bag;

    UPROPERTY(SaveGame)
    bool bRodEquipped = false;

    UPROPERTY(SaveGame)
    TArray<FTownDroppedRecord> Drops;

    UPROPERTY(SaveGame)
    TMap<FName,float> FruitTimers;

    UPROPERTY(SaveGame)
    FTownIslandLayout Layout;

    UPROPERTY(SaveGame)
    TSet<FName> StarterReceived;

    // Version 4. Older files keep these defaults.
    UPROPERTY(SaveGame)
    double Clock = UTownClockSubsystem::FirstMorning;

    UPROPERTY(SaveGame)
    TArray<FTownFriendship> Friends;

    // Version 5. Older files start with the same coins as a new village.
    UPROPERTY(SaveGame)
    int32 Coins = UTownWalletComponent::Starting;

    UPROPERTY(SaveGame)
    TArray<FName> Recipes;

    UPROPERTY(SaveGame)
    FTownShopRecord Shop;

    // The quarter whose materials already lie on the island.
    UPROPERTY(SaveGame)
    int32 Forage = INDEX_NONE;

    // Version 6. Older files have never worked at the cafe.
    UPROPERTY(SaveGame)
    FTownCafeRecord Cafe;

    UPROPERTY(SaveGame)
    FTownWorkHistory Work;

    // Version 7. Older files have no shop of their own.
    UPROPERTY(SaveGame)
    FTownBusinessPlan Business;

    UPROPERTY(SaveGame)
    TArray<FTownContract> Staff;

    UPROPERTY(SaveGame)
    FTownLedger Ledger;

    UPROPERTY(SaveGame)
    FTownCafeRecord Shelf;

    // Version 8. Older files start with the whole loan and an empty museum.
    UPROPERTY(SaveGame)
    int32 Loan = UTownLoanComponent::Principal;

    UPROPERTY(SaveGame)
    TArray<FName> Museum;

    // Version 9. IDs remain here even after the last copy is sold or installed.
    UPROPERTY(SaveGame)
    TArray<FName> DiscoveredFurniture;

    // Version 10. Older files start with an empty storage and only the finds that can be proven.
    UPROPERTY(SaveGame)
    TArray<FName> DiscoveredFinds;

    UPROPERTY(SaveGame)
    TArray<FTownStack> Storage;

    // Version 11. Older files have nobody at the cafe yet, an empty till there, and the original island (0).
    UPROPERTY(SaveGame)
    FName CafeEmployee;

    UPROPERTY(SaveGame)
    int32 CafeTill = 0;

    UPROPERTY(SaveGame)
    int32 IslandSeed = 0;

    // Version 12. A local calendar anchor and an independent UTC offline stamp.
    UPROPERTY(SaveGame)
    FDateTime FirstDate = UTownClockSubsystem::LegacyDate();
    UPROPERTY(SaveGame)
    FDateTime SavedUtc;
    UPROPERTY(SaveGame)
    TArray<FTownPlant> Plants;
    UPROPERTY(SaveGame)
    FTownDigRecord Buried;
    UPROPERTY(SaveGame)
    FTownNetRecord Net;
};

// A local snapshot for one orchard. The editor and standalone game have separate profiles.
UCLASS()
class SUBPROJECT_API UTownOrchardSaveSubsystem : public UWorldSubsystem
{
    GENERATED_BODY()
public:
    void Start(ATownCharacterBase* Player);
    virtual void Deinitialize() override;
    UTownOrchardSave* Capture(ATownCharacterBase* Player) const;
    bool Restore(ATownCharacterBase* Player,const UTownOrchardSave* Save);
    bool OfferFurniture(ATownCharacterBase* Player);
    int32 PendingGifts() const;
    UFUNCTION()
    void Schedule();
private:
    TWeakObjectPtr<ATownCharacterBase> Owner;
    TSet<FName> StarterReceived;
    bool bOffering = false;
    FString Slot;
    FTimerHandle Pending;
    FTimerHandle Heartbeat;
    void Write();
    void OnLeaving(UWorld* World);
};
