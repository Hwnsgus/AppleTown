#pragma once

#include "Core/Time/TownClockSubsystem.h"
#include "Engine/DataTable.h"
#include "NPC/Personality/TownResidentData.h"
#include "TownDialogue.generated.h"

// One spoken line. The source is Data/NPC/Dialogue.csv.
USTRUCT(BlueprintType)
struct SUBPROJECT_API FTownLine : public FTableRowBase
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Line")
    ETownPersonality Personality = ETownPersonality::Any;

    // Unset means anybody with this personality.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Line")
    FName Resident;

    // Daily, Asleep, AtHome, Invite, New, Path, Market, Cafe, CafeOrder, CafeServed, CafeWrong, Regular, Staff..., Shop..., Furniture, or the ID of one item such as Furniture.Bench.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Line")
    FName Topic;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Line")
    ETownPhase Phase = ETownPhase::Any;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Line")
    int32 MinTier = 0;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Line")
    FText Text;
};

namespace TownTopics
{
    inline const FName Daily(TEXT("Daily"));
    inline const FName Asleep(TEXT("Asleep"));
    inline const FName AtHome(TEXT("AtHome"));
    inline const FName Invite(TEXT("Invite"));
    inline const FName New(TEXT("New"));
    inline const FName Path(TEXT("Path"));
    inline const FName Market(TEXT("Market"));
    // At the cafe without a ticket, ordering, tasting the right cup, and tasting a surprise.
    inline const FName Cafe(TEXT("Cafe"));
    inline const FName CafeOrder(TEXT("CafeOrder"));
    inline const FName CafeServed(TEXT("CafeServed"));
    inline const FName CafeWrong(TEXT("CafeWrong"));
    // Anywhere on the island, to somebody who has poured several cups for them.
    inline const FName Regular(TEXT("Regular"));
    // The talk about a contract: ordinary wages, a friend offering help, agreement, another time, and goodbye.
    inline const FName StaffTerms(TEXT("StaffTerms"));
    inline const FName StaffFriend(TEXT("StaffFriend"));
    inline const FName StaffYes(TEXT("StaffYes"));
    inline const FName StaffLater(TEXT("StaffLater"));
    inline const FName StaffBye(TEXT("StaffBye"));
    // Behind the player's counter, and in front of it.
    inline const FName StaffWork(TEXT("StaffWork"));
    inline const FName ShopOrder(TEXT("ShopOrder"));
    inline const FName ShopServed(TEXT("ShopServed"));
    // Service NPCs. Greetings use Daily, and {0} is the name of the shop.
    inline const FName ShopTrade(TEXT("ShopTrade"));
    inline const FName ShopName(TEXT("ShopName"));
    inline const FName ShopConfirm(TEXT("ShopConfirm"));
    inline const FName ShopFounded(TEXT("ShopFounded"));
    inline const FName ShopChanged(TEXT("ShopChanged"));
    inline const FName Loan(TEXT("Loan"));
    inline const FName LoanPaid(TEXT("LoanPaid"));
    inline const FName LoanDone(TEXT("LoanDone"));
    inline const FName Museum(TEXT("Museum"));
    inline const FName MuseumThanks(TEXT("MuseumThanks"));
    inline const FName MuseumFull(TEXT("MuseumFull"));
    // At the counter of the clothes shop.
    inline const FName BoutiqueBuy(TEXT("BoutiqueBuy"));
    inline const FName BoutiqueBought(TEXT("BoutiqueBought"));
    inline const FName BoutiqueSell(TEXT("BoutiqueSell"));
    inline const FName BoutiqueSold(TEXT("BoutiqueSold"));
    inline const FName Furniture(TEXT("Furniture"));
}

namespace TownDialogue
{
    struct FQuery
    {
        const UTownResidentData* Resident = nullptr;
        FName Topic;
        ETownPhase Phase = ETownPhase::Any;
        int32 Tier = 0;
        FName Previous;
    };
    // Prefers lines written for this resident, this time of day and the closest friendship.
    SUBPROJECT_API FName Pick(const UDataTable* Table, const FQuery& Query, FRandomStream& Random);
}
