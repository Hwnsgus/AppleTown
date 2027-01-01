#include "Town/Session/TownCardComponent.h"
#include "Core/Character/TownCharacterBase.h"
#include "Engine/World.h"
#include "Town/Session/TownNameSubsystem.h"

bool FTownCard::NetSerialize(FArchive& Ar,UPackageMap* Map,bool& bOutSuccess)
{
    uint8 Count=uint8(FMath::Min(Name.Len(),Limit));
    Ar << Count;
    bOutSuccess=Count<=Limit;
    if (!bOutSuccess) Ar.SetError();
    if (Ar.IsError()) return true;
    if (Ar.IsLoading()) Name.Reset(Count);
    for (int32 Index=0;Index<Count && !Ar.IsError();++Index)
    {
        uint16 Letter=Ar.IsLoading() ? 0 : uint16(Name[Index]);
        Ar << Letter;
        if (Ar.IsLoading() && Letter) Name+=TCHAR(Letter);
    }
    return Style.NetSerialize(Ar,Map,bOutSuccess);
}

UTownCardComponent::UTownCardComponent()
{
    PrimaryComponentTick.bCanEverTick=false;
    SetIsReplicatedByDefault(true);
}

void UTownCardComponent::ServerShow_Implementation(const FTownCard& Shown)
{
    auto* Names=UWorld::GetSubsystem<UTownNameSubsystem>(GetWorld());
    if (auto* User=Cast<ATownCharacterBase>(GetOwner()); User && Names) Names->OnShown(*User,Shown);
}
