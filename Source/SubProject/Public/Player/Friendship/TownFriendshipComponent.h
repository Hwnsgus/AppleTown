#pragma once

#include "Components/ActorComponent.h"
#include "TownFriendshipComponent.generated.h"

UENUM(BlueprintType)
enum class ETownFriendTier : uint8
{
    Neighbor, Acquaintance, Friend, BestFriend
};

USTRUCT(BlueprintType)
struct SUBPROJECT_API FTownFriendship
{
    GENERATED_BODY()

    UPROPERTY(SaveGame, BlueprintReadOnly, Category="Friendship")
    FName Resident;

    UPROPERTY(SaveGame, BlueprintReadOnly, Category="Friendship")
    int32 Points = 0;

    UPROPERTY(SaveGame, BlueprintReadOnly, Category="Friendship")
    bool bInvited = false;

    // The quarter of the day these limits belong to.
    UPROPERTY(SaveGame)
    int32 Quarter = -1;

    UPROPERTY(SaveGame)
    int32 Talks = 0;

    UPROPERTY(SaveGame)
    bool bPraised = false;

    // When these limits began, in real time (UTC ticks). Zero in saves from before visits to other islands.
    UPROPERTY(SaveGame)
    int64 Since = 0;
};

DECLARE_MULTICAST_DELEGATE(FTownFriendshipChanged);

// One player's bond with each resident. It belongs to the player so each visitor could keep their own.
UCLASS(ClassGroup=(Town), meta=(BlueprintSpawnableComponent))
class SUBPROJECT_API UTownFriendshipComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    static constexpr int32 Thresholds[] = {0,20,60,150};

    UFUNCTION(BlueprintPure, Category="Friendship")
    int32 Points(FName Resident) const;
    UFUNCTION(BlueprintPure, Category="Friendship")
    ETownFriendTier Tier(FName Resident) const;
    UFUNCTION(BlueprintPure, Category="Friendship")
    bool IsInvited(FName Resident) const;
    // 0 to 1 within the current tier. A best friend stays at 1.
    float Progress(FName Resident) const;
    // The same points on a scale of 0 to 100, where 100 is a best friend.
    static constexpr int32 Full = 100;
    UFUNCTION(BlueprintPure, Category="Friendship")
    int32 Closeness(FName Resident) const;
    static FText TierName(ETownFriendTier Tier);

    // Limits are per quarter of the day at home. Returns the points gained.
    int32 Talk(FName Resident,int32 Quarter,bool bUsingDecoration,FDateTime Utc=FDateTime::UtcNow());
    // Another island has another clock. There the limits only begin again once a quarter has really passed,
    // so that going back and forth wins nothing.
    int32 TalkAway(FName Resident,bool bUsingDecoration,FDateTime Utc=FDateTime::UtcNow());
    void Invite(FName Resident);

    const TArray<FTownFriendship>& Snapshot() const { return Records; }
    static bool IsValidSnapshot(const TArray<FTownFriendship>& Saved);
    bool Restore(const TArray<FTownFriendship>& Saved);

    FTownFriendshipChanged OnChanged;

private:
    UPROPERTY()
    TArray<FTownFriendship> Records;
    const FTownFriendship* Find(FName Resident) const;
    FTownFriendship& Edit(FName Resident);
    int32 Count(FTownFriendship& Record,bool bUsingDecoration);
    static void Renew(FTownFriendship& Record,FDateTime Utc);
};
