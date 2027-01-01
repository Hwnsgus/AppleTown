#include "Core/Interaction/TownHostLineComponent.h"
#include "Core/Audio/TownFeedback.h"
#include "Core/Character/TownCharacterBase.h"
#include "Core/Interaction/TownGuestSubsystem.h"
#include "Core/Interaction/TownInteractionPoint.h"
#include "Core/Interaction/TownInteractionSubsystem.h"
#include "Engine/World.h"
#include "Net/UnrealNetwork.h"

UTownHostLineComponent::UTownHostLineComponent()
{
    PrimaryComponentTick.bCanEverTick=false;
    SetIsReplicatedByDefault(true);
}

ATownCharacterBase* UTownHostLineComponent::User() const { return Cast<ATownCharacterBase>(GetOwner()); }
UTownGuestSubsystem* UTownHostLineComponent::Desk() const { return UWorld::GetSubsystem<UTownGuestSubsystem>(GetWorld()); }
UTownDealSubsystem* UTownHostLineComponent::Deals() const { return UWorld::GetSubsystem<UTownDealSubsystem>(GetWorld()); }

void UTownHostLineComponent::BeginPlay()
{
    Super::BeginPlay();
    if (auto* Guests=Desk()) Guests->Join(*this);
    if (auto* Trade=Deals()) Trade->Join(*this);
}

void UTownHostLineComponent::EndPlay(const EEndPlayReason::Type Reason)
{
    if (auto* Trade=Deals()) Trade->Leave(*this);
    if (auto* Guests=Desk()) Guests->Leave(*this,Reason);
    Super::EndPlay(Reason);
}

void UTownHostLineComponent::PreReplication(IRepChangedPropertyTracker& Tracker)
{
    Super::PreReplication(Tracker);
    if (const auto* Guests=Desk(); Guests && User() && User()->IsRemoteGuest()) Action=Guests->Describe(*this);
}

void UTownHostLineComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME_CONDITION(UTownHostLineComponent,Action,COND_OwnerOnly);
}

void UTownHostLineComponent::OnRep_Action()
{
    if (auto* Guests=Desk(); Guests && User()) Guests->OnAction(*User(),Action);
}

void UTownHostLineComponent::ServerShowBag_Implementation(const TArray<FTownStack>& Slots,int32 Received)
{
    if (auto* Guests=Desk()) Guests->OnBag(*this,Slots,Received);
}

void UTownHostLineComponent::ServerAdvance_Implementation(FTownPointNote Point,bool bNamed,int32 Number)
{
    if (auto* Guests=Desk(); Guests && User()) Guests->OnAdvance(*this,Point,bNamed,Number);
}

void UTownHostLineComponent::ServerStop_Implementation(int32 Number)
{
    if (auto* Guests=Desk(); Guests && User()) Guests->OnStop(*this,Number);
}

void UTownHostLineComponent::ServerSwung_Implementation(int32 Number)
{
    if (auto* Guests=Desk()) Guests->OnHeard(*this,Number);
}

void UTownHostLineComponent::ServerRefuse_Implementation(int32 Number)
{
    if (auto* Guests=Desk()) Guests->OnRefused(*this,Number);
}

void UTownHostLineComponent::ServerBuy_Implementation(FTownDeal Deal)
{
    if (auto* Trade=Deals()) Trade->OnAsked(*this,Deal);
}

void UTownHostLineComponent::ServerPaid_Implementation(int32 Number,bool bPaid)
{
    if (auto* Trade=Deals()) Trade->OnPaid(*this,Number,bPaid);
}

void UTownHostLineComponent::ClientBill_Implementation(const FTownDeal& Deal)
{
    if (auto* Trade=Deals()) Trade->OnBill(*this,Deal);
}

void UTownHostLineComponent::ClientDecline_Implementation(int32 Number,uint8 Reason)
{
    if (auto* Trade=Deals()) Trade->OnDeclined(*this,Number,Reason);
}

void UTownHostLineComponent::ClientSettled_Implementation(int32 Number)
{
    if (auto* Trade=Deals()) Trade->OnSettled(Number);
}

void UTownHostLineComponent::ClientReceive_Implementation(int32 Number,FName Item,int32 Quantity)
{
    if (auto* Guests=Desk()) Guests->OnDelivery(*this,Number,Item,Quantity);
}

void UTownHostLineComponent::ClientTell_Implementation(const FText& Message,FName Cue,FName Item)
{
    if (User()) User()->Tell(Message,Cue,Item);
}

void UTownHostLineComponent::ClientHear_Implementation(FName Cue,float Pitch,float Gain)
{
    if (User()) User()->Hear(Cue,Pitch,Gain);
}

void UTownHostLineComponent::ClientFace_Implementation(float Yaw,int32 Heard)
{
    if (!IsPast(Heard)) GetOwner()->SetActorRotation(FRotator(0,Yaw,0));
}

void UTownHostLineComponent::ClientTellDoing_Implementation(const FText& Message,FName Cue,FName Item,int32 Heard)
{
    if (User() && !IsPast(Heard)) User()->Tell(Message,Cue,Item);
}

void UTownHostLineComponent::ClientHearDoing_Implementation(FName Cue,int32 Heard)
{
    if (User() && !IsPast(Heard)) User()->Hear(Cue);
}

bool UTownHostLineComponent::IsPast(int32 Heard) const
{
    const auto* Actions=UWorld::GetSubsystem<UTownInteractionSubsystem>(GetWorld());
    return Actions && Actions->IsPast(Heard);
}
