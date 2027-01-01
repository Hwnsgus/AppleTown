#pragma once

#include "TownVisitParty.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
#include "Engine/NetDriver.h"
#include "Object/Collectible/TownPickup.h"

// Things on the ground that guests can take, and where each of them has gone.
namespace TownVisitTest
{
// Everything this window sends takes this many milliseconds, and some of it is lost.
inline void Slow(const FWindow& In,int32 Lag,int32 Loss=0)
{
    FPacketSimulationSettings Settings;
    Settings.PktLag=Lag;
    Settings.PktLoss=Loss;
    In.World()->GetNetDriver()->SetPacketSimulationSettings(Settings);
}

inline int32 Held(const FWindow& In,FName Item) { return In.Player()->Inventory->Count(Item); }

inline int32 Lying(const FWindow& In,FName Item)
{
    int32 Count=0;
    for (TActorIterator<ATownPickup> It(In.World());It;++It) Count+=It->ItemId()==Item && It->Point->bEnabled && !It->IsActorBeingDestroyed();
    return Count;
}

// In every bag and on the host's ground.
inline int32 Everywhere(FParty& P,FName Item)
{
    int32 Count=Lying(P[0],Item);
    for (const auto& Window : P.Windows) Count+=Held(Window,Item);
    return Count;
}

// Somebody beside one thing on the ground, found by its place.
inline bool StandBy(FParty& P,int32 Who,const FVector& Place,int32 Side=0)
{
    return Stand(P,Who,ETownAction::Pickup,[&](const AActor& Owner)
    {
        const auto* Drop=Cast<ATownPickup>(&Owner);
        return Drop && FVector::Dist2D(Drop->RestLocation(),Place)<2. && Drop->Point->bEnabled;
    },Side)!=nullptr;
}

// A find far from the others that this many people can stand around.
inline bool Gather(FParty& P,TConstArrayView<int32> Who,FName& Item,FVector& Place)
{
    TArray<TPair<FName,FVector>> Finds;
    for (TActorIterator<ATownPickup> It(P[0].World());It;++It)
        if (It->ItemId()==TownItems::Stone || It->ItemId()==TownItems::Flower || It->ItemId()==TownItems::Branch) Finds.Emplace(It->ItemId(),It->RestLocation());
    for (const auto& Find : Finds)
    {
        bool bAll=true;
        for (int32 I=0;I<Who.Num() && bAll;++I) bAll=StandBy(P,Who[I],Find.Value,I);
        for (int32 A=0;A<Who.Num();++A)
            for (int32 B=A+1;B<Who.Num();++B)
                bAll=bAll && FVector::Dist2D(P[Who[A]].Player()->GetActorLocation(),P[Who[B]].Player()->GetActorLocation())>75.;
        if (!bAll) continue;
        Item=Find.Key;
        Place=Find.Value;
        return true;
    }
    return false;
}
}
#endif
