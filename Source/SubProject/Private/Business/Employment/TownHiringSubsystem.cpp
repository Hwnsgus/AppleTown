#include "Business/Employment/TownHiringSubsystem.h"
#include "AbilitySystemComponent.h"
#include "Business/Employment/TownStaffComponent.h"
#include "Business/Startup/TownBusinessSubsystem.h"
#include "Core/Audio/TownFeedback.h"
#include "Core/Character/TownCharacterBase.h"
#include "Core/GAS/TownInteractAbility.h"
#include "Core/Interaction/TownInteractionSubsystem.h"
#include "Core/Wallet/TownWalletComponent.h"
#include "Engine/World.h"
#include "NPC/Character/TownNPCCharacter.h"
#include "NPC/Dialogue/TownDialogue.h"
#include "NPC/Personality/TownResidentData.h"
#include "NPC/Schedule/TownRoutineSubsystem.h"
#include "NPC/TownNeighborSubsystem.h"
#include "Object/Building/TownCounter.h"
#include "Player/Friendship/TownFriendshipComponent.h"
#include "Town/Housing/TownRoomSubsystem.h"

FTownTerms UTownHiringSubsystem::Terms(int32 Closeness)
{
    FTownTerms Result;
    Result.Closeness=FMath::Clamp(Closeness,0,UTownFriendshipComponent::Full);
    Result.bFriend=Result.Closeness>=FriendFrom;
    if (Result.bFriend) Result.Wage=30-(Result.Closeness-FriendFrom)/2;
    else
    {
        // A little cheaper with every step closer, in round numbers.
        Result.Fee=(300-Result.Closeness*2)/10*10;
        Result.Wage=(80-Result.Closeness*3/10)/5*5;
    }
    return Result;
}

FTownTerms UTownHiringSubsystem::TermsFor(const ATownCharacterBase* User,FName Resident) const
{
    const auto* Bond=User ? User->FindComponentByClass<UTownFriendshipComponent>() : nullptr;
    const auto* Staff=User ? User->FindComponentByClass<UTownStaffComponent>() : nullptr;
    auto Result=Terms(Bond ? Bond->Closeness(Resident) : 0);
    if (const auto* Old=Staff ? Staff->Find(Resident) : nullptr)
    {
        Result.Fee=0;
        Result.Wage=FMath::Min(Result.Wage,Old->Wage);
        Result.bFriend|=Old->bFriend;
    }
    return Result;
}

bool UTownHiringSubsystem::CanImprove(const ATownCharacterBase* User,FName Resident) const
{
    const auto* Staff=User ? User->FindComponentByClass<UTownStaffComponent>() : nullptr;
    const auto* Old=Staff ? Staff->Find(Resident) : nullptr;
    return Old && TermsFor(User,Resident).Wage<Old->Wage;
}

void UTownHiringSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
    // The visitor is sent out before the room closes.
    Collection.InitializeDependency<UTownRoomSubsystem>()->OnVacateRoom.AddUObject(this,&ThisClass::Clear);
}

void UTownHiringSubsystem::Deinitialize()
{
    if (auto* Rooms=GetWorld()->GetSubsystem<UTownRoomSubsystem>()) Rooms->OnVacateRoom.RemoveAll(this);
    Super::Deinitialize();
}

void UTownHiringSubsystem::Say(FName Topic)
{
    if (const auto* Resident=Visitor.Get())
        Speech=GetWorld()->GetSubsystem<UTownNeighborSubsystem>()->Line(*Resident,Boss.Get(),Topic);
    GetWorld()->GetSubsystem<UTownFeedback>()->Play(TEXT("Chat"));
}

ETownHiringResult UTownHiringSubsystem::Meet(ATownCharacterBase* User,FName Id)
{
    using E=ETownHiringResult;
    auto* Business=GetWorld()->GetSubsystem<UTownBusinessSubsystem>();
    const auto* Staff=User ? User->FindComponentByClass<UTownStaffComponent>() : nullptr;
    if (!Staff || !Business->IsAtShop(User) || !Business->IsOwner(User) || !Business->Counter()) return E::NotHere;
    if (Business->IsTrading()) return E::Trading;
    const bool bHired=Staff->Find(Id)!=nullptr;
    if (!bHired && Staff->IsFull()) return E::Full;
    ATownNPCCharacter* Resident=nullptr;
    for (auto* Someone : GetWorld()->GetSubsystem<UTownNeighborSubsystem>()->Residents())
        if (Someone->Resident->Id==Id) Resident=Someone;
    Clear();
    if (!Resident || Resident->Routine->HasGuest() || Resident->Routine->Stance()==ETownStance::Away ||
        Resident->GetAbilitySystemComponent()->HasMatchingGameplayTag(TownTags::Talking)) return E::Away;
    Boss=User;
    Visitor=Resident;
    Current=TermsFor(User,Id);
    Talk=!bHired || CanImprove(User,Id) ? ETownTalk::Offer : ETownTalk::Chat;
    // Side by side in front of the counter, turned to each other and a little to the view.
    const auto* Counter=Business->Counter();
    const FVector Spot=Counter->CustomerSpot(2);
    FVector Beside=Counter->CustomerSpot(0);
    Beside.Z=User->GetActorLocation().Z;
    const FRotator Out=Counter->GetActorRotation();
    const float Turn=FRotator::NormalizeAxis((Beside-Spot).Rotation().Yaw-Out.Yaw)>0 ? 40.f : -40.f;
    GetWorld()->GetSubsystem<UTownInteractionSubsystem>()->CancelFor(User);
    User->SetActorLocationAndRotation(Beside,Out+FRotator(0,-Turn,0),false,nullptr,ETeleportType::TeleportPhysics);
    GetWorld()->GetSubsystem<UTownRoutineSubsystem>()->StepIn(*Resident,&Spot,Out+FRotator(0,Turn,0),NAME_None);
    Say(Talk==ETownTalk::Chat ? TownTopics::StaffWork : Current.bFriend ? TownTopics::StaffFriend : TownTopics::StaffTerms);
    return E::Ok;
}

ETownHiringResult UTownHiringSubsystem::Accept(ATownCharacterBase* User)
{
    using E=ETownHiringResult;
    if (Stage(User)!=ETownTalk::Offer || !Visitor.IsValid()) return E::NoTalk;
    auto* Staff=User->FindComponentByClass<UTownStaffComponent>();
    auto* Wallet=User->FindComponentByClass<UTownWalletComponent>();
    if (!Staff || !Wallet) return E::NoTalk;
    const FName Id=Visitor->Resident->Id;
    if (!Staff->Find(Id) && Staff->IsFull()) return E::Full;
    if (!Wallet->CanPay(Current.Fee)) return E::Poor;
    // Closed before anything changes hands, so a second click cannot pay twice.
    Talk=ETownTalk::Done;
    if (!Wallet->Pay(Current.Fee))
    {
        Talk=ETownTalk::Offer;
        return E::Poor;
    }
    if (!Staff->Sign(Id,Current.Wage,Current.bFriend))
    {
        verify(Wallet->Earn(Current.Fee));
        Talk=ETownTalk::Offer;
        return E::Full;
    }
    Say(TownTopics::StaffYes);
    GetWorld()->GetSubsystem<UTownFeedback>()->Notify(FText::Format(NSLOCTEXT("TownHiring","Signed","{0}|hpp(과,와) 함께 일하게 됐어요!"),
        Visitor->Resident->DisplayName),TEXT("Catch"));
    return E::Ok;
}

void UTownHiringSubsystem::Postpone(ATownCharacterBase* User)
{
    if (Stage(User)!=ETownTalk::Offer) return;
    Talk=ETownTalk::Done;
    Say(TownTopics::StaffLater);
}

ETownHiringResult UTownHiringSubsystem::EndContract(ATownCharacterBase* User)
{
    if (Stage(User)==ETownTalk::None || !Visitor.IsValid()) return ETownHiringResult::NoTalk;
    auto* Staff=User->FindComponentByClass<UTownStaffComponent>();
    if (!Staff || !Staff->End(Visitor->Resident->Id)) return ETownHiringResult::NoTalk;
    Talk=ETownTalk::Done;
    Say(TownTopics::StaffBye);
    return ETownHiringResult::Ok;
}

void UTownHiringSubsystem::Leave(ATownCharacterBase* User)
{
    if (Stage(User)!=ETownTalk::None) Clear();
}

void UTownHiringSubsystem::Clear()
{
    auto* Resident=Visitor.Get();
    Visitor.Reset();
    Boss.Reset();
    Talk=ETownTalk::None;
    if (!Resident) return;
    GetWorld()->GetSubsystem<UTownInteractionSubsystem>()->CancelFor(Resident);
    GetWorld()->GetSubsystem<UTownRoutineSubsystem>()->StepOut(*Resident,UTownBusinessSubsystem::Hall);
}
