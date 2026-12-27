#include "NPC/TownNeighborSubsystem.h"
#include "AbilitySystemComponent.h"
#include "Business/Employment/TownWorkRecordComponent.h"
#include "Core/Audio/TownFeedback.h"
#include "Core/GAS/TownInteractAbility.h"
#include "Core/GAS/TownRestAbility.h"
#include "Core/Interaction/TownInteractionPoint.h"
#include "Core/Time/TownClockSubsystem.h"
#include "Engine/DataTable.h"
#include "Engine/World.h"
#include "NPC/Character/TownNPCCharacter.h"
#include "NPC/Dialogue/TownDialogue.h"
#include "NPC/Schedule/TownRoutineComponent.h"
#include "Player/Friendship/TownFriendshipComponent.h"
#include "Town/Decoration/TownDecorationSubsystem.h"
#include "Town/Environment/TownGrid.h"
#include "Town/Housing/TownRoomSubsystem.h"

void UTownNeighborSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
    Collection.InitializeDependency<UTownRoomSubsystem>()->Admit.BindUObject(this,&ThisClass::Admit);
    if (!GetWorld()->IsGameWorld()) return;
    Random.GenerateNewSeed();
    Lines=LoadObject<UDataTable>(nullptr,TEXT("/Game/SubProject/NPC/Dialogue/DT_Dialogue.DT_Dialogue"),nullptr,LOAD_NoWarn);
}

void UTownNeighborSubsystem::Deinitialize()
{
    if (auto* Rooms=GetWorld()->GetSubsystem<UTownRoomSubsystem>()) Rooms->Admit.Unbind();
    Roster.Reset();
    Super::Deinitialize();
}

void UTownNeighborSubsystem::Join(ATownNPCCharacter* Resident)
{
    if (!IsValid(Resident) || !Resident->Resident || Resident->Resident->Id.IsNone()) return;
    for (const auto* Other : Residents())
        if (Other->Resident->Id==Resident->Resident->Id)
        {
            UE_LOG(LogTemp,Warning,TEXT("Resident %s is already in the village"),*Resident->Resident->Id.ToString());
            return;
        }
    Roster.Add(Resident);
    Resident->TalkPoint->OnStarted.AddUniqueDynamic(this,&ThisClass::Speak);
}

void UTownNeighborSubsystem::Leave(ATownNPCCharacter* Resident)
{
    Roster.Remove(Resident);
    if (Resident) Resident->TalkPoint->OnStarted.RemoveDynamic(this,&ThisClass::Speak);
}

TArray<ATownNPCCharacter*> UTownNeighborSubsystem::Residents() const
{
    TArray<ATownNPCCharacter*> Result;
    for (const auto& Weak : Roster)
        if (auto* Resident=Weak.Get()) Result.Add(Resident);
    return Result;
}

ATownNPCCharacter* UTownNeighborSubsystem::ResidentAt(FName Address) const
{
    for (auto* Resident : Residents())
        if (!Address.IsNone() && Resident->Resident->Address==Address) return Resident;
    return nullptr;
}

bool UTownNeighborSubsystem::IsFree(const ATownNPCCharacter& Resident) const
{
    const auto& Routine=*Resident.Routine;
    const auto* ASC=Resident.GetAbilitySystemComponent();
    return !Routine.IsInside() && !Routine.HasGuest() &&
        !(Routine.Stance()==ETownStance::Walking && Routine.Errand()==ETownErrand::Home) &&
        !ASC->HasMatchingGameplayTag(TownTags::Asleep) && !ASC->HasMatchingGameplayTag(TownTags::Talking);
}

void UTownNeighborSubsystem::OpenHome(ATownCharacterBase* Player,FName Address) const
{
    auto* Bond=Player ? Player->FindComponentByClass<UTownFriendshipComponent>() : nullptr;
    if (const auto* Resident=ResidentAt(Address); Bond && Resident) Bond->Invite(Resident->Resident->Id);
}

bool UTownNeighborSubsystem::Admit(ATownCharacterBase* User,FName Address,FText& Refusal) const
{
    // Only a resident's own house is private. The player's home and the empty shop have no resident.
    const auto* Resident=ResidentAt(Address);
    const auto* Bond=User ? User->FindComponentByClass<UTownFriendshipComponent>() : nullptr;
    if (!Resident || !Bond || Bond->IsInvited(Resident->Resident->Id)) return true;
    Refusal=FText::Format(Bond->Tier(Resident->Resident->Id)>=ETownFriendTier::Friend ?
        NSLOCTEXT("TownNeighbor","Ask","문이 잠겨 있어요. {0}에게 말을 걸어 볼까요?") :
        NSLOCTEXT("TownNeighbor","Locked","문이 잠겨 있어요. {0}|hpp(과,와) 친구가 되면 초대받아요."),Resident->Resident->DisplayName);
    return false;
}

FName UTownNeighborSubsystem::TopicFor(const ATownNPCCharacter& Resident) const
{
    if (Resident.GetAbilitySystemComponent()->HasMatchingGameplayTag(TownTags::Asleep)) return TownTopics::Asleep;
    if (const FName Topic=Resident.Routine->Topic(); !Topic.IsNone()) return Topic;
    const auto* Layout=GetWorld()->GetSubsystem<UTownDecorationSubsystem>();
    FIntPoint Cell;
    if (const auto* Grid=Layout->IslandGrid(); Grid && Grid->WorldToCell(Resident.GetActorLocation(),Cell) &&
        Layout->IslandPath(Cell)!=ETownPath::Grass && Random.FRand()<.6f) return TownTopics::Path;
    return TownTopics::Daily;
}

FText UTownNeighborSubsystem::Line(const ATownNPCCharacter& Resident,const AActor* Listener,FName Topic)
{
    return Resident.Resident ? Line(*Resident.Resident,Listener,Topic) : FText::GetEmpty();
}

FText UTownNeighborSubsystem::Line(const UTownResidentData& Speaker,const AActor* Listener,FName Topic)
{
    const auto* Data=&Speaker;
    if (!Lines) return {};
    const auto* Bond=Listener ? Listener->FindComponentByClass<UTownFriendshipComponent>() : nullptr;
    TownDialogue::FQuery Query{Data,Topic,GetWorld()->GetSubsystem<UTownClockSubsystem>()->Phase(),
        Bond ? int32(Bond->Tier(Data->Id)) : 0,LastLine.FindRef(Data->Id)};
    FName Row=TownDialogue::Pick(Lines,Query,Random);
    if (Row.IsNone() && Topic.ToString().StartsWith(TEXT("Furniture.")))
    {
        // A new kind of furniture works before it has lines of its own.
        Query.Topic=TownTopics::Furniture;
        Row=TownDialogue::Pick(Lines,Query,Random);
    }
    if (Row.IsNone())
    {
        Query.Topic=TownTopics::Daily;
        Row=TownDialogue::Pick(Lines,Query,Random);
    }
    if (Row.IsNone()) return {};
    LastLine.Add(Data->Id,Row);
    return Lines->FindRow<FTownLine>(Row,TEXT("Line"))->Text;
}

void UTownNeighborSubsystem::Speak(AActor* User,UTownInteractionPoint* Point,FGuid Id)
{
    auto* Resident=Cast<ATownNPCCharacter>(Point->GetOwner());
    auto* Bond=User ? User->FindComponentByClass<UTownFriendshipComponent>() : nullptr;
    if (!Resident || !Resident->Resident || !Bond) return;
    const auto* Data=Resident->Resident.Get();
    const auto* Clock=GetWorld()->GetSubsystem<UTownClockSubsystem>();
    FName Topic=TopicFor(*Resident);
    Bond->Talk(Data->Id,Clock->Quarter(),Topic!=TownTopics::Daily && Topic!=TownTopics::Asleep && Topic!=TownTopics::AtHome &&
        Topic!=TownTopics::Market && Topic!=TownTopics::Cafe && Topic!=TownTopics::StaffWork);
    const bool bInvite=Topic!=TownTopics::Asleep && Bond->Tier(Data->Id)>=ETownFriendTier::Friend && !Bond->IsInvited(Data->Id);
    if (bInvite) Topic=TownTopics::Invite;
    const auto* Work=User->FindComponentByClass<UTownWorkRecordComponent>();
    if (Topic==TownTopics::Daily && Work && Work->IsRegular(Data->Id) && Random.FRand()<.35f) Topic=TownTopics::Regular;

    if (const FText Words=Line(*Resident,User,Topic); !Words.IsEmpty()) Point->Dialogue=Words;
    if (bInvite)
    {
        Bond->Invite(Data->Id);
        GetWorld()->GetSubsystem<UTownFeedback>()->Notify(FText::Format(
            NSLOCTEXT("TownNeighbor","Invited","{0}의 집에 초대받았어요!"),Data->DisplayName),TEXT("Catch"));
    }
}
