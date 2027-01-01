#include "Player/Friendship/TownFriendshipComponent.h"
#include "Core/Time/TownClockSubsystem.h"

const FTownFriendship* UTownFriendshipComponent::Find(FName Resident) const
{
    return Records.FindByPredicate([&](const auto& R){ return R.Resident==Resident; });
}

FTownFriendship& UTownFriendshipComponent::Edit(FName Resident)
{
    if (auto* Known=Records.FindByPredicate([&](const auto& R){ return R.Resident==Resident; })) return *Known;
    auto& Added=Records.AddDefaulted_GetRef();
    Added.Resident=Resident;
    return Added;
}

int32 UTownFriendshipComponent::Points(FName Resident) const
{
    const auto* Record=Find(Resident);
    return Record ? Record->Points : 0;
}

ETownFriendTier UTownFriendshipComponent::Tier(FName Resident) const
{
    const int32 Now=Points(Resident);
    int32 Result=0;
    while (Result+1<UE_ARRAY_COUNT(Thresholds) && Now>=Thresholds[Result+1]) ++Result;
    return ETownFriendTier(Result);
}

bool UTownFriendshipComponent::IsInvited(FName Resident) const
{
    const auto* Record=Find(Resident);
    return Record && Record->bInvited;
}

float UTownFriendshipComponent::Progress(FName Resident) const
{
    const int32 Now=int32(Tier(Resident));
    if (Now+1>=UE_ARRAY_COUNT(Thresholds)) return 1.f;
    return float(Points(Resident)-Thresholds[Now])/(Thresholds[Now+1]-Thresholds[Now]);
}

int32 UTownFriendshipComponent::Closeness(FName Resident) const
{
    constexpr int32 Best=Thresholds[UE_ARRAY_COUNT(Thresholds)-1];
    return FMath::Min(Points(Resident),Best)*Full/Best;
}

FText UTownFriendshipComponent::TierName(ETownFriendTier Tier)
{
    switch (Tier)
    {
    case ETownFriendTier::Acquaintance: return NSLOCTEXT("TownFriend","Acquaintance","아는 사이");
    case ETownFriendTier::Friend: return NSLOCTEXT("TownFriend","Friend","친구");
    case ETownFriendTier::BestFriend: return NSLOCTEXT("TownFriend","Best","단짝");
    default: return NSLOCTEXT("TownFriend","Neighbor","이웃");
    }
}

void UTownFriendshipComponent::Renew(FTownFriendship& Record,FDateTime Utc)
{
    Record.Talks=0;
    Record.bPraised=false;
    Record.Since=Utc.GetTicks();
}

int32 UTownFriendshipComponent::Talk(FName Resident,int32 Quarter,bool bUsingDecoration,FDateTime Utc)
{
    if (Resident.IsNone()) return 0;
    auto& Record=Edit(Resident);
    if (Record.Quarter!=Quarter) Renew(Record,Utc);
    Record.Quarter=Quarter;
    return Count(Record,bUsingDecoration);
}

int32 UTownFriendshipComponent::TalkAway(FName Resident,bool bUsingDecoration,FDateTime Utc)
{
    if (Resident.IsNone()) return 0;
    auto& Record=Edit(Resident);
    // A start in the future comes from a computer clock that was set back.
    Record.Since=FMath::Min(Record.Since,Utc.GetTicks());
    if (Utc-FDateTime(Record.Since)>=FTimespan::FromSeconds(UTownClockSubsystem::PhaseSeconds)) Renew(Record,Utc);
    return Count(Record,bUsingDecoration);
}

int32 UTownFriendshipComponent::Count(FTownFriendship& Record,bool bUsingDecoration)
{
    int32 Gain=Record.Talks==0 ? 10 : Record.Talks<3 ? 1 : 0;
    if (Record.Talks<3) ++Record.Talks;
    if (bUsingDecoration && !Record.bPraised)
    {
        Record.bPraised=true;
        Gain+=3;
    }
    if (Gain>0)
    {
        Record.Points=FMath::Min(Record.Points+Gain,1000000);
        OnChanged.Broadcast();
    }
    return Gain;
}

void UTownFriendshipComponent::Invite(FName Resident)
{
    if (Resident.IsNone() || IsInvited(Resident)) return;
    Edit(Resident).bInvited=true;
    OnChanged.Broadcast();
}

bool UTownFriendshipComponent::IsValidSnapshot(const TArray<FTownFriendship>& Saved)
{
    TSet<FName> Seen;
    for (const auto& Record : Saved)
    {
        if (Record.Resident.IsNone() || Record.Points<0 || Record.Talks<0 || Record.Since<0 || Seen.Contains(Record.Resident)) return false;
        Seen.Add(Record.Resident);
    }
    return true;
}

bool UTownFriendshipComponent::Restore(const TArray<FTownFriendship>& Saved)
{
    if (!IsValidSnapshot(Saved)) return false;
    Records=Saved;
    return true;
}
