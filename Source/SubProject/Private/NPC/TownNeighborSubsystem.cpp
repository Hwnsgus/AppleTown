#include "NPC/TownNeighborSubsystem.h"
#include "AbilitySystemComponent.h"
#include "Business/Employment/TownWorkRecordComponent.h"
#include "Core/GAS/TownInteractAbility.h"
#include "Core/GAS/TownRestAbility.h"
#include "Core/Interaction/TownGuestSubsystem.h"
#include "Core/Interaction/TownInteractionPoint.h"
#include "Core/Time/TownClockSubsystem.h"
#include "Engine/DataTable.h"
#include "Engine/World.h"
#include "NPC/Character/TownNPCCharacter.h"
#include "NPC/Dialogue/TownDialogue.h"
#include "NPC/Schedule/TownRoutineSubsystem.h"
#include "Object/Building/TownDoor.h"
#include "Player/Friendship/TownFriendshipComponent.h"
#include "Town/Decoration/TownDecorationSubsystem.h"
#include "Town/Environment/TownGrid.h"
#include "Town/Housing/TownRoomSubsystem.h"

void UTownNeighborSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
    Collection.InitializeDependency<UTownRoomSubsystem>()->Admit.BindUObject(this,&ThisClass::Admit);
    auto* Guests=Collection.InitializeDependency<UTownGuestSubsystem>();
    Guests->IsWelcome.BindUObject(this,&ThisClass::IsWelcome);
    Guests->Vouch.BindUObject(this,&ThisClass::Vouch);
    if (!GetWorld()->IsGameWorld()) return;
    Random.GenerateNewSeed();
    Lines=LoadObject<UDataTable>(nullptr,TEXT("/Game/SubProject/NPC/Dialogue/DT_Dialogue.DT_Dialogue"),nullptr,LOAD_NoWarn);
}

void UTownNeighborSubsystem::Deinitialize()
{
    if (auto* Rooms=GetWorld()->GetSubsystem<UTownRoomSubsystem>()) Rooms->Admit.Unbind();
    if (auto* Guests=GetWorld()->GetSubsystem<UTownGuestSubsystem>())
    {
        Guests->IsWelcome.Unbind();
        Guests->Vouch.Unbind();
    }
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

bool UTownNeighborSubsystem::IsWelcome(const ATownCharacterBase* User,const UTownInteractionPoint* Point) const
{
    const auto* Door=Cast<ATownDoor>(Point->GetOwner());
    const auto* Resident=Door && !Door->bExit && !Door->bPassage ? ResidentAt(Door->Address) : nullptr;
    const auto* Bond=User && Resident ? User->FindComponentByClass<UTownFriendshipComponent>() : nullptr;
    return Bond && Bond->IsInvited(Resident->Resident->Id);
}

void UTownNeighborSubsystem::Vouch(ATownCharacterBase* User,const UTownInteractionPoint* Point)
{
    if (const auto* Door=Cast<ATownDoor>(Point->GetOwner()); Door && User->IsRemoteGuest()) OpenHome(User,Door->Address);
}

UTownNeighborSubsystem::FTownConversation* UTownNeighborSubsystem::ConversationOf(const ATownNPCCharacter& Resident)
{
    for (auto& Convo : Conversations)
        if (Convo.A.Get()==&Resident || Convo.B.Get()==&Resident) return &Convo;
    return nullptr;
}

const UTownNeighborSubsystem::FTownConversation* UTownNeighborSubsystem::ConversationOf(const ATownNPCCharacter& Resident) const
{
    return const_cast<UTownNeighborSubsystem*>(this)->ConversationOf(Resident);
}

void UTownNeighborSubsystem::StartConversation(ATownNPCCharacter& Speaker,ATownNPCCharacter& Listener)
{
    if (IsConversing(Speaker) || IsConversing(Listener)) return;
    const bool bGrumpyA=Speaker.Resident && Speaker.Resident->Personality==ETownPersonality::Grumpy;
    const bool bGrumpyB=Listener.Resident && Listener.Resident->Personality==ETownPersonality::Grumpy;
    FTownConversation Convo;
    Convo.A=&Speaker;
    Convo.B=&Listener;
    Convo.Script={
        NSLOCTEXT("TownNeighbor","Chat","있잖아, 있잖아!"),
        bGrumpyB ? NSLOCTEXT("TownNeighbor","AnswerGrumpy","…그래서?") : NSLOCTEXT("TownNeighbor","Answer","응, 응!"),
        bGrumpyA ? NSLOCTEXT("TownNeighbor","FollowGrumpy","흠, 그랬군") : NSLOCTEXT("TownNeighbor","Follow","진짜? 신기하다!"),
        bGrumpyB ? NSLOCTEXT("TownNeighbor","CloseGrumpy","…그만 가 볼게") : NSLOCTEXT("TownNeighbor","Close","다음에 또 얘기하자!")};
    Convo.Step=0;
    Convo.NextAt=GetWorld()->GetTimeSeconds()+4.5;
    Speaker.GetAbilitySystemComponent()->AddLooseGameplayTag(TownTags::Talking);
    Listener.GetAbilitySystemComponent()->AddLooseGameplayTag(TownTags::Talking);
    if (Listener.Routine->Stance()==ETownStance::Idle)
    {
        const FVector Toward=(Speaker.GetActorLocation()-Listener.GetActorLocation()).GetSafeNormal2D();
        if (!Toward.IsNearlyZero()) Listener.SetActorRotation(Toward.Rotation());
    }
    Speaker.Routine->Say(Convo.Script[0],Convo.NextAt);
    for (auto* N : {&Speaker,&Listener}) N->Routine->Chat(Convo.Script[0]);
    if (IsValid(Speaker.TalkPoint)) Speaker.TalkPoint->Dialogue=Convo.Script[0];
    if (IsValid(Listener.TalkPoint)) Listener.TalkPoint->Dialogue=Convo.Script[0];
    Conversations.Add(MoveTemp(Convo));
}

void UTownNeighborSubsystem::EndConversation(int32 Index)
{
    const FTownConversation Convo=Conversations[Index];
    Conversations.RemoveAt(Index);
    for (const auto& Weak : {Convo.A,Convo.B})
        if (auto* N=Weak.Get())
        {
            N->GetAbilitySystemComponent()->RemoveLooseGameplayTag(TownTags::Talking);
            N->Routine->Chat({});
        }
}

void UTownNeighborSubsystem::TickConversations(double Now)
{
    for (int32 I=Conversations.Num()-1;I>=0;--I)
    {
        auto& Convo=Conversations[I];
        auto* A=Convo.A.Get();
        auto* B=Convo.B.Get();
        const auto bGone=[](const ATownNPCCharacter* N)
        {
            return !IsValid(N) || N->Routine->IsInside() || !N->GetAbilitySystemComponent()->HasMatchingGameplayTag(TownTags::Talking);
        };
        if (bGone(A) || bGone(B))
        {
            EndConversation(I);
            continue;
        }
        if (Now<Convo.NextAt) continue;
        ++Convo.Step;
        if (!Convo.Script.IsValidIndex(Convo.Step))
        {
            EndConversation(I);
            continue;
        }
        auto* Speaker=Convo.Step%2==0 ? A : B;
        Speaker->Routine->Say(Convo.Script[Convo.Step],Now+4.5);
        for (auto* N : {A,B}) N->Routine->Chat(Convo.Script[Convo.Step]);
        if (IsValid(A->TalkPoint)) A->TalkPoint->Dialogue=Convo.Script[Convo.Step];
        if (IsValid(B->TalkPoint)) B->TalkPoint->Dialogue=Convo.Script[Convo.Step];
        Convo.NextAt=Now+4.5;
    }
}

bool UTownNeighborSubsystem::Admit(ATownCharacterBase* User,FName Address,FText& Refusal) const
{
    // Only a resident's own house is private. The player's home and the empty shop have no resident.
    const auto* Resident=ResidentAt(Address);
    if (!Resident) return true;
    // Awake at home, anybody may drop in. Asleep, nobody may. An empty house opens only to somebody invited.
    const auto* Routines=GetWorld()->GetSubsystem<UTownRoutineSubsystem>();
    if (Routines->IsAsleepAtHome(*Resident))
    {
        Refusal=FText::Format(NSLOCTEXT("TownNeighbor","Sleeping","{0}|hpp(은,는) 자고 있어요. 일어나면 다시 와요."),Resident->Resident->DisplayName);
        return false;
    }
    if (Routines->IsHome(*Resident)) return true;
    const auto* Bond=User ? User->FindComponentByClass<UTownFriendshipComponent>() : nullptr;
    if (Bond && Bond->IsInvited(Resident->Resident->Id)) return true;
    Refusal=FText::Format(Bond && Bond->Tier(Resident->Resident->Id)>=ETownFriendTier::Friend ?
        NSLOCTEXT("TownNeighbor","Ask","지금은 집이 비었어요. {0}에게 말을 걸어 볼까요?") :
        NSLOCTEXT("TownNeighbor","Locked","지금은 집이 비었어요. 집에 있을 때 들러 봐요."),Resident->Resident->DisplayName);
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
    // A guest's friendships are on the guest's own computer, where this runs again.
    const auto* Person=Cast<ATownCharacterBase>(User);
    if (!Person || Person->IsRemoteGuest()) return;
    auto* Bond=User ? User->FindComponentByClass<UTownFriendshipComponent>() : nullptr;
    if (!Resident || !Resident->Resident || !Bond) return;
    const auto* Data=Resident->Resident.Get();
    const auto* Clock=GetWorld()->GetSubsystem<UTownClockSubsystem>();
    const auto Befriend=[&](bool bUsing)
    {
        if (Person->IsVisitor()) Bond->TalkAway(Data->Id,bUsing);
        else Bond->Talk(Data->Id,Clock->Quarter(),bUsing);
    };
    if (const FText& Exchange=Resident->Routine->Overheard(); !Exchange.IsEmpty())
    {
        // Joining somebody else's chat: hear whatever line is current, not a line picked for this visit.
        Point->Dialogue=Exchange;
        Befriend(false);
        return;
    }
    FName Topic=TopicFor(*Resident);
    Befriend(Topic!=TownTopics::Daily && Topic!=TownTopics::Asleep && Topic!=TownTopics::AtHome &&
        Topic!=TownTopics::Market && Topic!=TownTopics::Cafe && Topic!=TownTopics::StaffWork);
    const bool bInvite=Topic!=TownTopics::Asleep && Bond->Tier(Data->Id)>=ETownFriendTier::Friend && !Bond->IsInvited(Data->Id);
    if (bInvite) Topic=TownTopics::Invite;
    const auto* Work=User->FindComponentByClass<UTownWorkRecordComponent>();
    if (Topic==TownTopics::Daily && Work && Work->IsRegular(Data->Id) && Random.FRand()<.35f) Topic=TownTopics::Regular;

    if (const FText Words=Line(*Resident,User,Topic); !Words.IsEmpty()) Point->Dialogue=Words;
    if (bInvite)
    {
        Bond->Invite(Data->Id);
        Person->Tell(FText::Format(
            NSLOCTEXT("TownNeighbor","Invited","{0}의 집에 초대받았어요!"),Data->DisplayName),TEXT("Catch"));
    }
}
