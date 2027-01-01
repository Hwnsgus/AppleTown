#include "Town/Session/TownTradeNewsSubsystem.h"
#include "Core/Character/TownCharacterBase.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "TimerManager.h"
#include "Town/Session/TownGameState.h"
#include "Town/Session/TownVisitSubsystem.h"

namespace
{
template<typename T> bool Same(const T& A,const T& B) { return T::StaticStruct()->CompareScriptStruct(&A,&B,0); }
}

void UTownTradeNewsSubsystem::OnWorldBeginPlay(UWorld& World)
{
    Super::OnWorldBeginPlay(World);
    World.GetTimerManager().SetTimer(Timer,this,&ThisClass::Update,.1f,true);
}

void UTownTradeNewsSubsystem::Deinitialize()
{
    GetWorld()->GetTimerManager().ClearTimer(Timer);
    Super::Deinitialize();
}

void UTownTradeNewsSubsystem::Update()
{
    auto* State=GetWorld()->GetGameState<ATownGameState>();
    const auto* Visit=GetWorld()->GetSubsystem<UTownVisitSubsystem>();
    if (!State) return;
    if (Visit->IsAway())
    {
        if (!Visit->IsArriving()) Follow(*State);
    }
    else if (GetWorld()->GetNetMode()==NM_ListenServer) Publish(*State);
}

void UTownTradeNewsSubsystem::Publish(ATownGameState& State) const
{
    // Nobody has to open the stall for the day before somebody is there to look.
    ATownCharacterBase* Guest=nullptr;
    for (auto It=GetWorld()->GetPlayerControllerIterator();It && !Guest;++It)
        if (auto* User=It->IsValid() ? (*It)->GetPawn<ATownCharacterBase>() : nullptr; User && User->IsRemoteGuest()) Guest=User;
    if (!Guest) return;
    const auto& Offers=GetWorld()->GetSubsystem<UTownShopSubsystem>()->Offers(Guest);
    bool bSame=Offers.Num()==State.Stall.Num();
    for (int32 I=0;I<Offers.Num() && bSame;++I) bSame=Same(Offers[I],State.Stall[I]);
    if (!bSame) State.Stall=Offers;
    if (auto View=GetWorld()->GetSubsystem<UTownCafeSubsystem>()->View(); !Same(View,State.Cafe))
    {
        State.Cafe=MoveTemp(View);
        bSame=false;
    }
    if (auto View=GetWorld()->GetSubsystem<UTownBusinessSubsystem>()->View(); !Same(View,State.Store))
    {
        State.Store=MoveTemp(View);
        bSame=false;
    }
    if (!bSame) State.ForceNetUpdate();
}

void UTownTradeNewsSubsystem::Follow(const ATownGameState& State) const
{
    GetWorld()->GetSubsystem<UTownShopSubsystem>()->Show(State.Stall);
    GetWorld()->GetSubsystem<UTownCafeSubsystem>()->Show(State.Cafe);
    GetWorld()->GetSubsystem<UTownBusinessSubsystem>()->Show(State.Store);
}
