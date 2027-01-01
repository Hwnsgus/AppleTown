#include "TownVisitParty.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
#include "Core/GAS/TownFieldAbility.h"
#include "Core/Interaction/TownFieldTools.h"
#include "Core/Interaction/TownGuestSubsystem.h"
#include "Core/Interaction/TownHostLineComponent.h"
#include "NPC/Personality/TownResidentData.h"
#include "NPC/Schedule/TownRoutineSubsystem.h"
#include "NPC/Service/TownServiceNPC.h"
#include "NPC/TownNeighborSubsystem.h"
#include "Object/Collectible/TownAppleTree.h"
#include "Object/Collectible/TownPickup.h"
#include "Player/Catalog/TownFurnitureBookComponent.h"
#include "Player/Friendship/TownFriendshipComponent.h"
#include "TimerManager.h"
#include "Town/Harvest/TownDigSubsystem.h"
#include "Town/Harvest/TownField.h"
#include "Town/Harvest/TownForageSubsystem.h"
#include "Town/Harvest/TownGardenSubsystem.h"
#include "Town/Harvest/TownNetSubsystem.h"

namespace TownHandsTest
{
using namespace TownVisitTest;

FString Said(const FWindow& In) { return In.Get<UTownFeedback>()->Message().ToString(); }
int32 Held(const FWindow& In,FName Item) { return In.Player()->Inventory->Count(Item); }

int32 Lying(const FWindow& In,FName Item)
{
    int32 Count=0;
    for (TActorIterator<ATownPickup> It(In.World());It;++It) Count+=It->ItemId()==Item && It->Point->bEnabled && !It->IsActorBeingDestroyed();
    return Count;
}

// In every bag and on the host's ground.
int32 Everywhere(FParty& P,FName Item)
{
    int32 Count=Lying(P[0],Item);
    for (const auto& Window : P.Windows) Count+=Held(Window,Item);
    return Count;
}

// A key has to be down for a frame to count.
void Tap(const FWindow& In,FKey Key)
{
    Press(In,Key,true);
    FTimerHandle Up;
    In.World()->GetTimerManager().SetTimer(Up,FTimerDelegate::CreateWeakLambda(In.PC(),[In,Key]{ if (In.PC()) Press(In,Key,false); }),.06f,false);
}

// The host's copy follows a guest who was put somewhere.
void Follow(FParty& P,int32 Who)
{
    if (Who) See(P[0],P[Who])->SetActorLocation(P[Who].Player()->GetActorLocation(),false,nullptr,ETeleportType::TeleportPhysics);
}

UTownInteractionPoint* Stand(FParty& P,int32 Who,ETownAction Action,TFunctionRef<bool(const AActor&)> Suits,int32 Side=0)
{
    auto* Point=StandAt(P[Who],*P[Who].Player(),Action,Suits,Side);
    Follow(P,Who);
    return Point;
}

// Somebody beside one thing on the ground, found by its place.
bool StandBy(FParty& P,int32 Who,const FVector& Place,int32 Side=0)
{
    return Stand(P,Who,ETownAction::Pickup,[&](const AActor& Owner)
    {
        const auto* Drop=Cast<ATownPickup>(&Owner);
        return Drop && FVector::Dist2D(Drop->RestLocation(),Place)<2. && Drop->Point->bEnabled;
    },Side)!=nullptr;
}

// A find far from the others that this many people can stand around.
bool Gather(FParty& P,TConstArrayView<int32> Who,FName& Item,FVector& Place)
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTownGuestHandsTest,"SubProject.Multiplayer.HandsPIE",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FTownGuestHandsTest::RunTest(const FString& Parameters)
{
    using namespace TownHandsTest;
    AddExpectedError(TEXT("BroadcastNetworkFailure"),EAutomationExpectedErrorFlags::Contains,0);
    const auto Party=OpenWindows(this,3);
    if (!Party) return false;
    auto& P=*Party;
    struct FScene
    {
        FName Item;
        FVector Place=FVector::ZeroVector;
        int32 Total=0;
        TArray<int32> Before;
        TArray<FTownStack> Bag;
        TWeakObjectPtr<ATownAppleTree> Tree;
        TWeakObjectPtr<ATownNPCCharacter> Friend;
        TWeakObjectPtr<ATownNPCCharacter> Other;
        TWeakObjectPtr<UTownInteractionPoint> Spot;
        FName Fish;
        int32 Count=0;
    };
    const auto Scene=MakeShared<FScene>();
    auto& S=*Scene;
    const auto Step=[this](const TCHAR* Name,TFunction<bool()> Do){ ADD_LATENT_AUTOMATION_COMMAND(FTownGuestStep(this,Name,0.,MoveTemp(Do))); };
    // Everybody has come to rest in every window.
    const auto Settle=[&]
    {
        Step(TEXT("Settled"),[Party,&P]{ P.Since=FPlatformTime::Seconds(); return true; });
        Step(TEXT("Standing"),[Party,&P]{ return FPlatformTime::Seconds()-P.Since>.6; });
    };
    const auto Remember=[&P,&S]
    {
        S.Before.Reset();
        for (const auto& Window : P.Windows) S.Before.Add(Held(Window,S.Item));
        S.Total=Everywhere(P,S.Item);
        P.Since=FPlatformTime::Seconds();
    };
    Step(TEXT("Two guests"),[this,Party,&P]
    {
        if (FPlatformTime::Seconds()-P.Since<1.) return false;
        return TestTrue(TEXT("On the way"),Visit(P,1) && Visit(P,2));
    });
    Step(TEXT("Arriving"),[Party,&P]
    {
        return P[1].Away() && P[2].Away() && See(P[0],P[1]) && See(P[0],P[2]) && See(P[1],P[2]) && See(P[2],P[1]);
    });
    Step(TEXT("A quiet afternoon"),[this,Party,Scene,&P,&S]
    {
        auto& Host=P[0];
        Host.Get<UTownClockSubsystem>()->Restore(6000.,FDateTime(2026,10,5));
        Host.Get<UTownRoutineSubsystem>()->Start();
        for (auto* Resident : Host.Get<UTownNeighborSubsystem>()->Residents())
            if (!Resident->Routine->IsInside()) Resident->Routine->Arrive(ETownStance::Idle,1e9,NAME_None);
        Host.Get<UTownForageSubsystem>()->Start();
        const int32 Today=TownField::Today(Host.World());
        Host.Get<UTownDigSubsystem>()->Restore({Today});
        Host.Get<UTownNetSubsystem>()->Restore({Today});
        return true;
    });
    Settle();
    Step(TEXT("Under a tree"),[this,Party,Scene,&P,&S]
    {
        auto* Point=Stand(P,1,ETownAction::Tree,[](const AActor& Owner){ const auto* T=Cast<ATownAppleTree>(&Owner); return T && T->IsRipe() && !T->TreeId.IsNone(); });
        if (!TestNotNull(TEXT("A ripe tree"),Point)) return true;
        S.Tree=Named<ATownAppleTree>(P[0],Point->GetOwner()->GetName());
        S.Item=S.Tree->Kind;
        return true;
    });
    Settle();
    Step(TEXT("A guest shakes it"),[this,Party,Scene,Remember,&P,&S]
    {
        if (P[1].PC()->IsInputKeyDown(EKeys::F)) return false;
        Remember();
        TestFalse(TEXT("A prompt"),P[1].Get<UTownInteractionSubsystem>()->GetPrompt(P[1].Player()).IsEmpty());
        Tap(P[1],EKeys::F);
        return true;
    });
    Step(TEXT("Fruit for everybody to see"),[this,Party,Scene,&P,&S]
    {
        if (S.Tree->IsRipe() || Lying(P[0],S.Item)<3 || Lying(P[1],S.Item)!=Lying(P[0],S.Item) || Lying(P[2],S.Item)!=Lying(P[0],S.Item)) return false;
        for (int32 I=0;I<3;++I) TestEqual(TEXT("Nobody has it yet"),Held(P[I],S.Item),S.Before[I]);
        return true;
    });
    Settle();

    // One thing, one guest.
    Step(TEXT("Beside a find"),[this,Party,Scene,&P,&S]{ return TestTrue(TEXT("A find"),Gather(P,{1},S.Item,S.Place)); });
    Settle();
    Step(TEXT("Picks it up"),[Party,Scene,Remember,&P]{ if (P[1].PC()->IsInputKeyDown(EKeys::F)) return false; Remember(); Tap(P[1],EKeys::F); return true; });
    Step(TEXT("In the guest's bag"),[this,Party,Scene,&P,&S]
    {
        if (Held(P[1],S.Item)==S.Before[1] || !Said(P[1]).Contains(TEXT("+1")) || P[0].Get<UTownGuestSubsystem>()->Underway(See(P[0],P[1]))) return false;
        TestTrue(TEXT("Only there"),Held(P[1],S.Item)==S.Before[1]+1 && Held(P[0],S.Item)==S.Before[0] && Held(P[2],S.Item)==S.Before[2] && Everywhere(P,S.Item)==S.Total);
        TestFalse(TEXT("Nobody else is told"),Said(P[0]).Contains(TEXT("+1")) || Said(P[2]).Contains(TEXT("+1")));
        TestTrue(TEXT("In the guest's book"),P[1].Player()->FurnitureBook->Knows(S.Item) && !P[0].Player()->FurnitureBook->Knows(S.Item));
        TestTrue(TEXT("The host knows the bag"),See(P[0],P[1])->Inventory->Snapshot()==P[1].Player()->Inventory->Snapshot());
        return true;
    });

    // Two at once, first two guests, then the host and a guest.
    for (const TArray<int32>& Pair : {TArray<int32>{1,2},TArray<int32>{0,1}})
    {
        Step(TEXT("Around one find"),[this,Party,Scene,Pair,&P,&S]{ return TestTrue(TEXT("Room for both"),Gather(P,Pair,S.Item,S.Place)); });
        Settle();
        Step(TEXT("Both reach for it"),[Party,Scene,Remember,Pair,&P]
        {
            Remember();
            if (Pair[0]) for (int32 Who : Pair) Tap(P[Who],EKeys::F);
            else
            {
                // The guest's request is on its way when the host takes it.
                P[1].Get<UTownInteractionSubsystem>()->Advance(P[1].Player());
                P[0].Get<UTownInteractionSubsystem>()->Advance(P[0].Player());
            }
            return true;
        });
        Step(TEXT("One of them has it"),[this,Party,Scene,Pair,&P,&S]
        {
            if (FPlatformTime::Seconds()-P.Since<.8) return false;
            const int32 A=Held(P[Pair[0]],S.Item)-S.Before[Pair[0]],B=Held(P[Pair[1]],S.Item)-S.Before[Pair[1]];
            TestEqual(TEXT("One each time"),A+B,1);
            TestEqual(TEXT("None lost, none made"),Everywhere(P,S.Item),S.Total);
            TestTrue(TEXT("The other is told"),Said(P[A ? Pair[1] : Pair[0]]).Contains(TEXT("조금 늦었어요")));
            return true;
        });
    }

    // No room.
    Step(TEXT("With a full bag"),[this,Party,Scene,&P,&S]
    {
        auto* Bag=P[1].Player()->Inventory.Get();
        S.Bag=Bag->Snapshot();
        auto Full=S.Bag;
        for (auto& Slot : Full) if (Slot.IsEmpty()) Slot={TownItems::Chair,1};
        // Nothing of the kind, so that it cannot join a stack.
        TestTrue(TEXT("Full"),Gather(P,{1},S.Item,S.Place));
        for (auto& Slot : Full) if (Slot.Item==S.Item) Slot={TownItems::Chair,1};
        return TestTrue(TEXT("Packed"),Bag->Restore(Full) && !Bag->CanAdd(S.Item));
    });
    Settle();
    Step(TEXT("Reaches anyway"),[Party,Scene,Remember,&P]{ if (P[1].PC()->IsInputKeyDown(EKeys::F)) return false; Remember(); Tap(P[1],EKeys::F); return true; });
    Step(TEXT("It stays where it was"),[this,Party,Scene,&P,&S]
    {
        if (!Said(P[1]).Contains(TEXT("가득"))) return false;
        TestTrue(TEXT("Still there"),Everywhere(P,S.Item)==S.Total && Held(P[1],S.Item)==S.Before[1] && Lying(P[0],S.Item)==Lying(P[1],S.Item));
        // Now the bag has room when the guest asks, and is full before the answer.
        auto* Bag=P[1].Player()->Inventory.Get();
        const auto Full=Bag->Snapshot();
        auto Open=Full;
        for (auto& Slot : Open) if (Slot.Item==TownItems::Chair) { Slot={}; break; }
        Bag->Restore(Open);
        P[1].Get<UTownInteractionSubsystem>()->Advance(P[1].Player());
        Bag->Restore(Full);
        P.Since=FPlatformTime::Seconds();
        return true;
    });
    Step(TEXT("Handed back"),[this,Party,Scene,&P,&S]
    {
        if (FPlatformTime::Seconds()-P.Since<1. || P[0].Get<UTownGuestSubsystem>()->Underway(See(P[0],P[1]))) return false;
        TestTrue(TEXT("Back on the ground"),Everywhere(P,S.Item)==S.Total && Held(P[1],S.Item)==S.Before[1]);
        TestTrue(TEXT("Told"),Said(P[1]).Contains(TEXT("가득")));
        return TestTrue(TEXT("Unpacked"),P[1].Player()->Inventory->Restore(S.Bag));
    });

    // Digging.
    Step(TEXT("Beside a mark"),[this,Party,Scene,&P,&S]
    {
        const auto* Grid=P[1].Get<UTownDecorationSubsystem>()->IslandGrid();
        auto* User=P[1].Player();
        bool bThere=false;
        for (const auto& Site : P[1].Get<UTownDigSubsystem>()->Sites())
        {
            const FVector Center=Grid->CellCenter(Site.Key);
            if (bThere || !P[1].Get<UTownDecorationSubsystem>()->FreeSoil(Site.Key)) continue;
            bThere=User->TeleportTo(FVector(Center.X+70,Center.Y,User->GetActorLocation().Z),FRotator::ZeroRotator,false,false);
            S.Item=Site.Value;
        }
        Follow(P,1);
        return TestTrue(TEXT("A magnifying glass"),bThere && P[1].Get<UTownInteractionSubsystem>()->ToggleTool(User,2));
    });
    Settle();
    Step(TEXT("Starts to dig"),[Party,Scene,Remember,&P]{ Remember(); Tap(P[1],EKeys::E); return true; });
    Step(TEXT("Thinks better of it"),[Party,&P]
    {
        if (!P[1].Player()->GetAbilitySystemComponent()->HasMatchingGameplayTag(TownTags::UsingTool)) return false;
        Press(P[1],EKeys::S,true);
        P.Since=FPlatformTime::Seconds();
        return true;
    });
    Step(TEXT("A step away"),[Party,&P]
    {
        if (FPlatformTime::Seconds()-P.Since<.1) return false;
        Press(P[1],EKeys::S,false);
        return true;
    });
    Step(TEXT("Nothing dug"),[this,Party,Scene,&P,&S]
    {
        if (FPlatformTime::Seconds()-P.Since<1.6) return false;
        TestTrue(TEXT("Still buried"),Held(P[1],S.Item)==S.Before[1] && P[0].Get<UTownDigSubsystem>()->Snapshot().Taken.IsEmpty() &&
            !See(P[0],P[1])->GetAbilitySystemComponent()->HasMatchingGameplayTag(TownTags::UsingTool));
        return true;
    });
    Step(TEXT("A guest digs"),[Party,Scene,Remember,&P]{ if (P[1].PC()->IsInputKeyDown(EKeys::E)) return false; Remember(); Tap(P[1],EKeys::E); return true; });
    Step(TEXT("Seen by the other guest"),[Party,&P]
    {
        return See(P[2],P[1])->GetAbilitySystemComponent()->HasMatchingGameplayTag(TownTags::UsingTool) &&
            P[1].Player()->GetAbilitySystemComponent()->HasMatchingGameplayTag(TownTags::UsingTool);
    });
    Step(TEXT("Dug up"),[this,Party,Scene,&P,&S]
    {
        if (Held(P[1],S.Item)==S.Before[1] || P[2].Get<UTownDigSubsystem>()->Snapshot().Taken.Num()!=1) return false;
        TestTrue(TEXT("The guest's find"),Held(P[1],S.Item)==S.Before[1]+1 && Held(P[0],S.Item)==S.Before[0] && P[1].Player()->FurnitureBook->Knows(S.Item));
        TestTrue(TEXT("One hole"),P[0].Get<UTownDigSubsystem>()->Snapshot().Taken.Num()==1);
        return true;
    });
    Step(TEXT("Hands free"),[Party,&P]{ return !P[1].Player()->GetAbilitySystemComponent()->HasMatchingGameplayTag(TownTags::UsingTool); });
    Step(TEXT("The same hole again"),[Party,Scene,Remember,&P]{ if (P[1].PC()->IsInputKeyDown(EKeys::E)) return false; Remember(); Tap(P[1],EKeys::E); return true; });
    Step(TEXT("Nothing left in it"),[this,Party,Scene,&P,&S]
    {
        if (FPlatformTime::Seconds()-P.Since<1.6) return false;
        TestEqual(TEXT("No second find"),Held(P[1],S.Item),S.Before[1]);
        // The host goes indoors, and the guest catches something outside.
        auto& Host=P[0];
        const auto* Door=Stand(P,0,ETownAction::Door,[&Host](const AActor& Owner)
        {
            const auto* D=Cast<ATownDoor>(&Owner);
            return D && !Host.Get<UTownNeighborSubsystem>()->ResidentAt(D->Address);
        });
        if (TestNotNull(TEXT("A door"),Door)) Host.Get<UTownInteractionSubsystem>()->Advance(Host.Player());
        auto* User=P[1].Player();
        bool bThere=false;
        for (const auto& Pair : P[1].Get<UTownNetSubsystem>()->Swarm())
        {
            if (bThere || Pair.Key>=40) continue;
            bThere=User->TeleportTo(FVector(Pair.Value.Center.X+40,Pair.Value.Center.Y,User->GetActorLocation().Z),FRotator::ZeroRotator,false,false);
        }
        Follow(P,1);
        S.Count=P[0].Get<UTownNetSubsystem>()->Swarm().Num();
        return TestTrue(TEXT("A net"),bThere && P[1].Get<UTownInteractionSubsystem>()->ToggleTool(User,3));
    });
    Step(TEXT("The host is inside"),[Party,&P]{ const auto* Rooms=P[0].Get<UTownRoomSubsystem>(); return !Rooms->CurrentAddress().IsNone() && !Rooms->IsChangingRooms(); });
    Settle();
    Step(TEXT("A swing"),[Party,&P]{ if (P[1].PC()->IsInputKeyDown(EKeys::E)) return false; P.Since=FPlatformTime::Seconds(); Tap(P[1],EKeys::E); return true; });
    Step(TEXT("Caught"),[this,Party,Scene,&P,&S]
    {
        if (!Said(P[1]).Contains(TEXT("채집 성공")) || P[2].Get<UTownNetSubsystem>()->Swarm().Num()!=S.Count-1) return false;
        const FName Bug=P[1].Get<UTownFeedback>()->Icon();
        TestTrue(TEXT("The guest's insect"),Held(P[1],Bug)==1 && !Held(P[0],Bug) && P[1].Player()->FurnitureBook->Knows(Bug) && P[0].Get<UTownNetSubsystem>()->Snapshot().Caught.Num()==1);
        P[0].Get<UTownInteractionSubsystem>()->Advance(P[0].Player());
        return true;
    });
    Step(TEXT("The host comes out"),[Party,&P]
    {
        auto& Host=P[0];
        if (Host.Get<UTownRoomSubsystem>()->IsChangingRooms()) return false;
        if (Host.Get<UTownRoomSubsystem>()->CurrentAddress().IsNone()) return true;
        StandAt(Host,*Host.Player(),ETownAction::Door,[&Host](const AActor& Owner){ return FVector::Dist2D(Owner.GetActorLocation(),Host.Player()->GetActorLocation())<1500.; });
        Host.Get<UTownInteractionSubsystem>()->Advance(Host.Player());
        return false;
    });

    // Fishing.
    Step(TEXT("At the water"),[this,Party,Scene,&P,&S]
    {
        auto* Actions=P[1].Get<UTownInteractionSubsystem>();
        TestTrue(TEXT("A rod"),Actions->ToggleTool(P[1].Player(),0));
        const auto* Point=Stand(P,1,ETownAction::Fish,[](const AActor&){ return true; });
        if (!TestNotNull(TEXT("Water"),Point)) return true;
        S.Spot=P[0].Get<UTownInteractionSubsystem>()->WaterAt(Point->GetComponentLocation());
        if (TestTrue(TEXT("The same water"),S.Spot.IsValid())) S.Spot->BiteDelay=.3f;
        return true;
    });
    Settle();
    Step(TEXT("Gets ready"),[Party,&P]{ if (P[1].PC()->IsInputKeyDown(EKeys::F)) return false; Tap(P[1],EKeys::F); return true; });
    Step(TEXT("Casts"),[Party,&P]
    {
        if (P[1].PC()->IsInputKeyDown(EKeys::F)) return false;
        if (!P[1].Get<UTownInteractionSubsystem>()->ActivePoint(P[1].Player()) ||
            !P[1].Player()->GetAbilitySystemComponent()->HasMatchingGameplayTag(TownTags::Preparing)) return false;
        Tap(P[1],EKeys::F);
        return true;
    });
    Step(TEXT("A bite"),[this,Party,&P]
    {
        if (P[1].PC()->IsInputKeyDown(EKeys::F)) return false;
        if (!P[1].Get<UTownInteractionSubsystem>()->HasBite(P[1].Player()) || !P[1].Player()->GetAbilitySystemComponent()->HasMatchingGameplayTag(TownTags::Fishing)) return false;
        TestTrue(TEXT("The guest can see it"),P[1].Get<UTownInteractionSubsystem>()->GetPrompt(P[1].Player()).ToString().Contains(TEXT("입질")));
        Tap(P[1],EKeys::F);
        return true;
    });
    Step(TEXT("A fish"),[this,Party,Scene,&P,&S]
    {
        if (P[1].PC()->IsInputKeyDown(EKeys::F)) return false;
        if (!Said(P[1]).Contains(TEXT("+1")) || P[1].Player()->GetAbilitySystemComponent()->HasMatchingGameplayTag(TownTags::Fishing)) return false;
        S.Fish=P[1].Get<UTownFeedback>()->Icon();
        TestTrue(TEXT("The guest's fish"),S.Fish.ToString().StartsWith(TEXT("Fish")) && Held(P[1],S.Fish)==1 && !Held(P[0],S.Fish) && P[1].Player()->FurnitureBook->Knows(S.Fish));
        Tap(P[1],EKeys::F);
        return true;
    });
    Step(TEXT("Done fishing"),[this,Party,Scene,&P,&S]
    {
        if (P[1].Get<UTownInteractionSubsystem>()->ActivePoint(P[1].Player()) || P[0].Get<UTownInteractionSubsystem>()->ActivePoint(See(P[0],P[1]))) return false;
        TestEqual(TEXT("One fish"),Held(P[1],S.Fish),1);
        P[1].Get<UTownInteractionSubsystem>()->ToggleTool(P[1].Player(),0);
        return true;
    });

    // Talking.
    Step(TEXT("Around a resident"),[this,Party,Scene,&P,&S]
    {
        for (auto* Resident : P[0].Get<UTownNeighborSubsystem>()->Residents())
        {
            if (Resident->Routine->IsInside() || Resident->Routine->HasGuest()) continue;
            bool bAll=true;
            for (int32 I=0;I<3 && bAll;++I)
                bAll=Stand(P,I,ETownAction::Talk,[&](const AActor& Owner){ return Owner.GetName()==Resident->GetName(); },I)!=nullptr;
            if (!bAll) continue;
            S.Friend=Resident;
            break;
        }
        return TestTrue(TEXT("Room for three"),S.Friend.IsValid());
    });
    Settle();
    Step(TEXT("Both guests speak up"),[Party,&P]
    {
        if (P[1].PC()->IsInputKeyDown(EKeys::F)) return false;
        P.Since=FPlatformTime::Seconds();
        Tap(P[1],EKeys::F);
        Tap(P[2],EKeys::F);
        return true;
    });
    Step(TEXT("One conversation"),[this,Party,Scene,&P,&S]
    {
        if (P[0].PC()->IsInputKeyDown(EKeys::F)) return false;
        if (FPlatformTime::Seconds()-P.Since<.8) return false;
        const auto Talks=[&](int32 I){ return P[I].Get<UTownInteractionSubsystem>()->ActivePoint(P[I].Player())!=nullptr; };
        if (!TestTrue(TEXT("Exactly one"),Talks(1)!=Talks(2))) return true;
        const int32 One=Talks(1) ? 1 : 2,Other=3-One;
        const FName Id=S.Friend->Resident->Id;
        TestFalse(TEXT("Something is said"),P[One].Get<UTownInteractionSubsystem>()->ActivePoint(P[One].Player())->Dialogue.IsEmpty());
        TestTrue(TEXT("The other is told"),Said(P[Other]).Contains(TEXT("대화 중")));
        TestTrue(TEXT("A bond of their own"),P[One].Player()->Friendship->Points(Id)>0 && !P[Other].Player()->Friendship->Points(Id) &&
            !P[0].Player()->Friendship->Points(Id) && !See(P[0],P[One])->Friendship->Points(Id));
        TestTrue(TEXT("Seen talking"),See(P[Other],P[One])->GetAbilitySystemComponent()->HasMatchingGameplayTag(TownTags::Talking));
        Tap(P[0],EKeys::F);
        S.Count=One;
        return true;
    });
    Step(TEXT("The host is told too"),[this,Party,Scene,&P,&S]
    {
        if (!Said(P[0]).Contains(TEXT("대화 중"))) return false;
        TestFalse(TEXT("No second conversation"),P[0].Get<UTownInteractionSubsystem>()->ActivePoint(P[0].Player())!=nullptr);
        // Walking off ends it.
        Press(P[S.Count],EKeys::S,true);
        P.Since=FPlatformTime::Seconds();
        return true;
    });
    Step(TEXT("Walks off"),[this,Party,Scene,&P,&S]
    {
        if (FPlatformTime::Seconds()-P.Since<.3) return false;
        Press(P[S.Count],EKeys::S,false);
        return true;
    });
    Step(TEXT("Free again"),[this,Party,Scene,&P,&S]
    {
        if (P[3-S.Count].PC()->IsInputKeyDown(EKeys::F)) return false;
        if (P[0].Get<UTownInteractionSubsystem>()->ActivePoint(See(P[0],P[S.Count])) || P[S.Count].Get<UTownInteractionSubsystem>()->ActivePoint(P[S.Count].Player()) ||
            S.Friend->GetAbilitySystemComponent()->HasMatchingGameplayTag(TownTags::Talking)) return false;
        Tap(P[3-S.Count],EKeys::F);
        return true;
    });
    Step(TEXT("The other's turn"),[this,Party,Scene,&P,&S]
    {
        if (P[3-S.Count].PC()->IsInputKeyDown(EKeys::F)) return false;
        if (!P[3-S.Count].Get<UTownInteractionSubsystem>()->ActivePoint(P[3-S.Count].Player())) return false;
        TestTrue(TEXT("Their own bond"),P[3-S.Count].Player()->Friendship->Points(S.Friend->Resident->Id)>0);
        Tap(P[3-S.Count],EKeys::F);
        return true;
    });
    Step(TEXT("Goodbye"),[Party,Scene,&P,&S]{ return !P[0].Get<UTownInteractionSubsystem>()->ActivePoint(See(P[0],P[3-S.Count])); });

    Step(TEXT("Residents among themselves"),[this,Party,Scene,&P,&S]
    {
        auto& Host=P[0];
        auto* Neighbors=Host.Get<UTownNeighborSubsystem>();
        TArray<ATownNPCCharacter*> Free;
        for (auto* Resident : Neighbors->Residents()) if (Neighbors->IsFree(*Resident)) Free.Add(Resident);
        if (!TestTrue(TEXT("Three free residents"),Free.Num()>=3)) return true;
        // One takes a seat, two have a chat.
        TestTrue(TEXT("A seat"),Host.Get<UTownRoutineSubsystem>()->Send(*Free[0],ETownErrand::Seat,true));
        Free[0]->Routine->Arrive(ETownStance::Resting,1e9,NAME_None);
        Neighbors->StartConversation(*Free[1],*Free[2]);
        S.Friend=Free[0];
        S.Other=Free[1];
        return true;
    });
    Settle();
    Step(TEXT("Beside the seat"),[this,Party,Scene,&P,&S]
    {
        TestTrue(TEXT("Seated"),S.Friend->GetAttachParentActor()!=nullptr);
        const auto By=[](const ATownNPCCharacter& Who){ return [&Who](const AActor& Owner){ return Owner.GetName()==Who.GetName(); }; };
        return TestNotNull(TEXT("The seated one"),Stand(P,1,ETownAction::Talk,By(*S.Friend))) && TestNotNull(TEXT("The chat"),Stand(P,2,ETownAction::Talk,By(*S.Other)));
    });
    Settle();
    Step(TEXT("Guests join in"),[Party,&P]
    {
        if (P[1].PC()->IsInputKeyDown(EKeys::F) || P[2].PC()->IsInputKeyDown(EKeys::F)) return false;
        Tap(P[1],EKeys::F);
        Tap(P[2],EKeys::F);
        return true;
    });
    Step(TEXT("Heard"),[this,Party,Scene,&P,&S]
    {
        const auto* A=P[1].Get<UTownInteractionSubsystem>()->ActivePoint(P[1].Player());
        const auto* B=P[2].Get<UTownInteractionSubsystem>()->ActivePoint(P[2].Player());
        if (!A || !B) return false;
        TestTrue(TEXT("The seated one"),A->GetOwner()->GetName()==S.Friend->GetName() && !A->Dialogue.IsEmpty());
        TestTrue(TEXT("What they were saying"),B->GetOwner()->GetName()==S.Other->GetName() && !S.Other->Routine->Overheard().IsEmpty() &&
            B->Dialogue.EqualTo(S.Other->Routine->Overheard()));
        P[1].Get<UTownInteractionSubsystem>()->CancelFor(P[1].Player());
        P[2].Get<UTownInteractionSubsystem>()->CancelFor(P[2].Player());
        return true;
    });

    // What stays closed, even to a guest whose game asks for it anyway.
    Step(TEXT("Closed to guests"),[this,Party,Scene,&P,&S]
    {
        auto* Copy=See(P[0],P[1]);
        auto* User=P[1].Player();
        auto* Line=User->FindComponentByClass<UTownHostLineComponent>();
        const float Reach=User->InteractionRange;
        User->InteractionRange=Copy->InteractionRange=100000;
        int32 Closed=0;
        for (TObjectIterator<UTownInteractionPoint> It;It;++It)
        {
            const int32 Side=It->GetWorld()==P[0].World() ? 0 : It->GetWorld()==P[1].World() ? 1 : INDEX_NONE;
            if (Side==INDEX_NONE || It->IsShared()) continue;
            ++Closed;
            auto* Who=Side ? User : Copy;
            auto* Actions=P[Side].Get<UTownInteractionSubsystem>();
            TestFalse(It->GetOwner() ? It->GetOwner()->GetName() : TEXT("Point"),Actions->CheckInteraction(Who,*It)==ETownInteractionResult::Available || Actions->StartInteraction(Who,*It).IsValid());
        }
        TestTrue(TEXT("Doors, shops and services"),Closed>12);
        User->InteractionRange=Copy->InteractionRange=Reach;
        for (TActorIterator<ATownServiceNPC> It(P[0].World());It;++It) TestFalse(TEXT("Services are the host's"),It->TalkPoint->IsShared());
        // Too far away.
        for (TActorIterator<ATownAppleTree> It(P[1].World());It;++It)
            if (It->IsRipe() && FVector::Dist2D(It->GetActorLocation(),User->GetActorLocation())>600.)
            {
                S.Tree=Named<ATownAppleTree>(P[0],It->GetName());
                FTownPointNote Note;
                Note.Point=It->Point;
                Line->ServerAdvance(Note,true);
                break;
            }
        // A spade.
        TestTrue(TEXT("A spade"),P[1].Get<UTownInteractionSubsystem>()->ToggleTool(User,1));
        TestFalse(TEXT("Cannot drop"),P[0].Get<UTownHarvestSubsystem>()->PutDown(Copy,0) || P[1].Get<UTownHarvestSubsystem>()->PutDown(User,User->Inventory->FindSlot(TownItems::Apple)));
        P.Since=FPlatformTime::Seconds();
        return true;
    });
    Step(TEXT("Digs up the lawn"),[this,Party,Scene,&P,&S]
    {
        if (P[1].PC()->IsInputKeyDown(EKeys::E)) return false;
        if (FPlatformTime::Seconds()-P.Since<.5) return false;
        TestTrue(TEXT("Out of reach"),S.Tree.IsValid() && S.Tree->IsRipe());
        Tap(P[1],EKeys::E);
        return true;
    });
    Step(TEXT("Not on this island"),[this,Party,&P]
    {
        if (!Said(P[1]).Contains(TEXT("심거나 뽑을 수 없어요"))) return false;
        TestTrue(TEXT("Nothing planted"),P[0].Get<UTownGardenSubsystem>()->Snapshot().IsEmpty() && P[1].Get<UTownGardenSubsystem>()->Snapshot().IsEmpty());
        P[1].Get<UTownInteractionSubsystem>()->ToggleTool(P[1].Player(),1);
        // In front of a door, with nothing else around.
        auto* User=P[2].Player();
        auto* Actions=P[2].Get<UTownInteractionSubsystem>();
        bool bThere=false;
        for (TActorIterator<ATownDoor> It(P[2].World());It && !bThere;++It)
            for (int32 Turn=0;Turn<16 && !bThere;++Turn)
            {
                const auto* Point=It->FindComponentByClass<UTownInteractionPoint>();
                if (!Point || !Point->bEnabled) continue;
                FVector Place=Point->GetComponentLocation()+FRotator(0,Turn*22.5,0).Vector()*(Point->Radius+60.);
                Place.Z=User->GetActorLocation().Z;
                bThere=User->TeleportTo(Place,FRotator::ZeroRotator,false,false) && Point->DistanceSquared(User->GetActorLocation())<FMath::Square(User->InteractionRange) && !Actions->FindNearest(User);
            }
        Follow(P,2);
        return TestTrue(TEXT("At a door"),bThere);
    });
    Settle();
    Step(TEXT("Knocks"),[Party,&P]{ Tap(P[2],EKeys::F); return true; });
    Step(TEXT("Not open to guests yet"),[this,Party,&P]
    {
        if (!Said(P[2]).Contains(TEXT("아직 쓸 수 없어요"))) return false;
        TestFalse(TEXT("Outside"),P[2].Get<UTownRoomSubsystem>()->IsChangingRooms() || P[0].Get<UTownRoomSubsystem>()->IsChangingRooms());
        return true;
    });

    // Gone in the same moment.
    Step(TEXT("One more find"),[this,Party,Scene,&P,&S]{ return TestTrue(TEXT("A find"),Gather(P,{1},S.Item,S.Place)); });
    Settle();
    Step(TEXT("Takes it and leaves"),[Party,Scene,Remember,&P]
    {
        Remember();
        P[1].Get<UTownInteractionSubsystem>()->Advance(P[1].Player());
        P[1].Session()->Leave();
        return true;
    });
    Step(TEXT("At home"),[Party,&P]{ return P[1].AtHome() && P[0].World()->GetGameState()->PlayerArray.Num()==2; });
    // What was put back has to land first.
    Settle();
    Settle();
    Step(TEXT("None lost on the way"),[this,Party,Scene,&P,&S]
    {
        AddInfo(FString::Printf(TEXT("Left with %d, had %d"),Held(P[1],S.Item),S.Before[1]));
        TestEqual(TEXT("All there"),Everywhere(P,S.Item),S.Total);
        return TestTrue(TEXT("A last find"),Gather(P,{2},S.Item,S.Place));
    });
    Settle();
    Step(TEXT("The host closes while handing over"),[this,Party,Scene,Remember,&P,&S]
    {
        Remember();
        auto* Copy=See(P[0],P[2]);
        auto* Actions=P[0].Get<UTownInteractionSubsystem>();
        auto* Point=Actions->FindNearest(Copy);
        if (!TestTrue(TEXT("In reach"),Point && Point->Action==ETownAction::Pickup)) return true;
        Actions->AdvanceTo(Copy,Point);
        P[0].Session()->Close();
        return true;
    });
    Step(TEXT("Everybody at home"),[Party,&P]{ return P[2].AtHome() && !P[0].Session()->IsOpen(); });
    Step(TEXT("It came along"),[this,Party,Scene,&P,&S]
    {
        TestEqual(TEXT("All there"),Everywhere(P,S.Item),S.Total);
        TestEqual(TEXT("In the guest's bag"),Held(P[2],S.Item),S.Before[2]+1);
        return true;
    });
    CloseWindows(this,Party);
    return true;
}
#endif
