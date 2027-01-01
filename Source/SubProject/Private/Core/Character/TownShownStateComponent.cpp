#include "Core/Character/TownShownStateComponent.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystemInterface.h"
#include "Core/GAS/TownFieldAbility.h"
#include "Core/GAS/TownInteractAbility.h"
#include "Core/GAS/TownRestAbility.h"
#include "Core/Interaction/TownFieldTools.h"
#include "Core/Interaction/TownGuestSubsystem.h"
#include "Core/Interaction/TownInteractionSubsystem.h"
#include "Core/Character/TownCharacterBase.h"
#include "Engine/World.h"
#include "Net/UnrealNetwork.h"

UTownShownStateComponent::UTownShownStateComponent()
{
    PrimaryComponentTick.bCanEverTick=false;
    SetIsReplicatedByDefault(true);
}

// The tools come first, in the order of their list.
TConstArrayView<FGameplayTag> UTownShownStateComponent::Tags()
{
    static const TArray<FGameplayTag> All=[]
    {
        TArray<FGameplayTag> Result;
        for (const auto& Tool : TownFieldTools::List()) Result.Add(Tool.Tag);
        Result.Append({TownTags::UsingTool,TownTags::Talking,TownTags::Preparing,TownTags::Fishing,TownTags::Finished,
            TownTags::Sitting,TownTags::Lying,TownTags::Asleep});
        check(Result.Num()<=16);
        return Result;
    }();
    return All;
}

UAbilitySystemComponent* UTownShownStateComponent::Abilities() const
{
    const auto* Owner=Cast<IAbilitySystemInterface>(GetOwner());
    return Owner ? Owner->GetAbilitySystemComponent() : nullptr;
}

void UTownShownStateComponent::BeginPlay()
{
    Super::BeginPlay();
    if (auto* ASC=Abilities(); ASC && GetNetMode()==NM_Client)
        for (const auto& Tool : TownFieldTools::List())
            Hands.Add(ASC->RegisterGameplayTagEvent(Tool.Tag).AddUObject(this,&ThisClass::OnHands));
}

void UTownShownStateComponent::EndPlay(const EEndPlayReason::Type Reason)
{
    if (auto* ASC=Abilities())
        for (int32 I=0;I<Hands.Num();++I) ASC->UnregisterGameplayTagEvent(Hands[I],TownFieldTools::List()[I].Tag);
    Hands.Reset();
    Super::EndPlay(Reason);
}

void UTownShownStateComponent::PreReplication(IRepChangedPropertyTracker& Tracker)
{
    Super::PreReplication(Tracker);
    const auto* ASC=Abilities();
    if (!ASC || GetOwnerRole()!=ROLE_Authority) return;
    uint16 Now=0;
    for (int32 I=0;I<Tags().Num();++I)
        if (ASC->HasMatchingGameplayTag(Tags()[I])) Now|=1<<I;
    Shown=Now;
    if (const auto* User=Cast<ATownCharacterBase>(GetOwner()); User && User->IsRemoteGuest())
        Heard=GetWorld()->GetSubsystem<UTownGuestSubsystem>()->HeardFrom(*User);
    bSolid=GetOwner()->GetActorEnableCollision();
}

void UTownShownStateComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(UTownShownStateComponent,Shown);
    DOREPLIFETIME_CONDITION(UTownShownStateComponent,Heard,COND_OwnerOnly);
    DOREPLIFETIME_CONDITION(UTownShownStateComponent,bSolid,COND_SkipOwner);
}

void UTownShownStateComponent::OnRep_Heard() { OnRep_Shown(); }

void UTownShownStateComponent::OnRep_Shown()
{
    auto* ASC=Abilities();
    if (!ASC) return;
    const auto* Actions=UWorld::GetSubsystem<UTownInteractionSubsystem>(GetWorld());
    const int32 Tools=TownFieldTools::List().Num();
    // Our own hands are already right, and what the host says about them is older.
    // What we are in the middle of comes with the answer to our own question. See UTownInteractionSubsystem::Mirror.
    const bool bOwn=GetOwnerRole()==ROLE_AutonomousProxy;
    const FGameplayTag Session[]={TownTags::Talking,TownTags::Preparing,TownTags::Fishing,TownTags::Finished};
    // A swing we have already given up. The host says so itself once it has heard.
    const bool bPast=bOwn && Actions && Actions->IsPast(Heard);
    const uint16 Before=Applied;
    Applied=bPast ? Shown&~(1<<Tools) : Shown;
    for (int32 I=bOwn ? Tools : 0;I<Tags().Num();++I)
        if (!bOwn || !MakeArrayView(Session).Contains(Tags()[I])) ASC->SetLooseGameplayTagCount(Tags()[I],Applied>>I&1);
    if (Actions && (Applied&~Before)>>Tools&1)
        Actions->OnToolSwung.Broadcast(Cast<ATownCharacterBase>(GetOwner()));
}

void UTownShownStateComponent::OnRep_Solid()
{
    GetOwner()->SetActorEnableCollision(bSolid);
}

void UTownShownStateComponent::OnHands(FGameplayTag Tag,int32 Count)
{
    if (const auto* ASC=Abilities(); ASC && GetOwnerRole()==ROLE_AutonomousProxy) ServerHold(TownFieldTools::Equipped(*ASC));
}

void UTownShownStateComponent::ServerHold_Implementation(int32 Tool)
{
    auto* ASC=Abilities();
    const auto Tools=TownFieldTools::List();
    if (!ASC || (Tool!=INDEX_NONE && !Tools.IsValidIndex(Tool))) return;
    for (int32 I=0;I<Tools.Num();++I) ASC->SetLooseGameplayTagCount(Tools[I].Tag,I==Tool ? 1 : 0);
}
