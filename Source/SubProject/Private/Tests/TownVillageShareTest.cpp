#include "TownVisitParty.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
#include "Components/StaticMeshComponent.h"
#include "Core/GAS/TownFieldAbility.h"
#include "Core/GAS/TownRestAbility.h"
#include "NPC/Dialogue/TownDialogue.h"
#include "NPC/Schedule/TownRoutineSubsystem.h"
#include "NPC/TownNeighborSubsystem.h"
#include "Object/Collectible/TownAppleTree.h"
#include "Object/Collectible/TownFishingLine.h"
#include "Object/Collectible/TownPickup.h"
#include "Town/Harvest/TownDigSubsystem.h"
#include "Town/Harvest/TownField.h"
#include "Town/Harvest/TownForageSubsystem.h"
#include "Town/Harvest/TownGardenSubsystem.h"
#include "Town/Harvest/TownNetSubsystem.h"

namespace TownVillageTest
{
using namespace TownVisitTest;

template<typename T> T* Named(const FWindow& In,const FString& Name)
{
    for (TActorIterator<T> It(In.World());It;++It) if (It->GetName()==Name) return *It;
    return nullptr;
}

// Puts somebody where they can use one thing of this kind.
UTownInteractionPoint* StandAt(const FWindow& In,ATownCharacterBase& User,ETownAction Action,TFunctionRef<bool(const AActor&)> Suits)
{
    auto* Actions=In.Get<UTownInteractionSubsystem>();
    const double Height=User.GetActorLocation().Z;
    for (TObjectIterator<UTownInteractionPoint> It;It;++It)
    {
        if (It->GetWorld()!=In.World() || It->Action!=Action || !It->GetOwner() || !Suits(*It->GetOwner())) continue;
        for (int32 Turn=0;Turn<16;++Turn)
        {
            FVector Place=It->GetComponentLocation()+FRotator(0,Turn*22.5,0).Vector()*(It->Radius+105.);
            Place.Z=Height;
            if (!User.TeleportTo(Place,FRotator::ZeroRotator,false,false)) continue;
            FHitResult Floor;
            if (In.World()->LineTraceSingleByChannel(Floor,Place,Place-FVector(0,0,130),ECC_Visibility) &&
                Actions->CheckInteraction(&User,*It)==ETownInteractionResult::Available && Actions->FindNearest(&User)==*It) return *It;
        }
    }
    return nullptr;
}

FString Posture(const ATownCharacterBase& Who)
{
    const auto* ASC=Who.GetAbilitySystemComponent();
    FString Result=FString::Printf(TEXT("tool %d"),TownFieldTools::Equipped(*ASC));
    for (const auto& Tag : TArray<FGameplayTag>{TownTags::Sitting,TownTags::Lying,TownTags::Asleep,TownTags::Talking,TownTags::Fishing,TownTags::UsingTool})
        if (ASC->HasMatchingGameplayTag(Tag)) Result+=TEXT(" ")+Tag.ToString();
    return Result;
}

TArray<FString> Ground(const FWindow& In)
{
    TArray<FString> Result;
    for (TActorIterator<ATownPickup> It(In.World());It;++It)
        Result.Add(FString::Printf(TEXT("%s %.0f %.0f %d"),*It->ItemId().ToString(),It->RestLocation().X,It->RestLocation().Y,It->Point->bEnabled));
    Result.Sort();
    return Result;
}

TArray<FString> Field(const FWindow& In)
{
    TArray<FString> Result;
    for (const auto& Plant : In.Get<UTownGardenSubsystem>()->Snapshot())
        Result.Add(FString::Printf(TEXT("plant %s %s %d"),*Plant.Kind.ToString(),*Plant.Cell.ToString(),UTownGardenSubsystem::Stage(Plant,TownField::Today(In.World()))));
    const auto* Dig=In.Get<UTownDigSubsystem>();
    const auto Taken=Dig->Snapshot().Taken;
    for (const auto& Pair : Dig->Sites()) Result.Add(FString::Printf(TEXT("dig %s %s %d"),*Pair.Key.ToString(),*Pair.Value.ToString(),Taken.Contains(Pair.Key)));
    for (const auto& Pair : In.Get<UTownNetSubsystem>()->Swarm())
        Result.Add(FString::Printf(TEXT("net %d %s %s %d"),Pair.Key,*Pair.Value.Cell.ToString(),*Pair.Value.Item.ToString(),Pair.Value.Model.IsValid()));
    Result.Sort();
    return Result;
}

// Everything on the island that a guest should find exactly as the host has it.
void Compare(FAutomationTestBase& Test,const FWindow& Host,const FWindow& Guest,const TCHAR* Who)
{
    const auto At=[Who](const FString& What){ return FString::Printf(TEXT("%s: %s"),Who,*What); };
    for (TActorIterator<ATownNPCCharacter> It(Host.World());It;++It)
    {
        const auto* Copy=Named<ATownNPCCharacter>(Guest,It->GetName());
        if (!Test.TestNotNull(At(It->GetName()),Copy)) continue;
        const bool bWalks=It->GetVelocity().Size2D()>1.;
        const double Off=FVector::Dist(It->GetActorLocation(),Copy->GetActorLocation());
        Test.TestTrue(At(It->GetName()+FString::Printf(TEXT(" in place, off by %.1f"),Off)),Off<(bWalks ? 70. : 5.));
        if (!bWalks) Test.TestTrue(At(It->GetName()+TEXT(" faces the same way")),
            FMath::Abs(FRotator::NormalizeAxis(It->GetActorRotation().Yaw-Copy->GetActorRotation().Yaw))<8.);
        Test.TestEqual(At(It->GetName()+TEXT(" posture")),Posture(*Copy),Posture(**It));
        Test.TestEqual(At(It->GetName()+TEXT(" says")),Copy->Routine->Bubble(Guest.World()->GetTimeSeconds()).ToString(),It->Routine->Bubble(Host.World()->GetTimeSeconds()).ToString());
        Test.TestTrue(At(It->GetName()+TEXT(" in sight and in the way")),It->IsHidden()==Copy->IsHidden() && It->GetActorEnableCollision()==Copy->GetActorEnableCollision());
    }
    int32 Bare=0;
    for (TActorIterator<ATownAppleTree> It(Host.World());It;++It)
    {
        const auto* Copy=Named<ATownAppleTree>(Guest,It->GetName());
        if (!Test.TestNotNull(At(It->GetName()),Copy)) continue;
        Bare+=!It->IsRipe();
        Test.TestTrue(At(It->TreeId.ToString()+TEXT(" fruit")),It->IsRipe()==Copy->IsRipe() && It->Fruit[0]->IsVisible()==Copy->Fruit[0]->IsVisible() &&
            FMath::Abs(It->Remaining()-Copy->Remaining())<1.f);
    }
    Test.TestTrue(At(TEXT("A tree without fruit")),Bare>0);
    const auto Mine=Ground(Host),Theirs=Ground(Guest);
    Test.TestTrue(At(FString::Printf(TEXT("%d things on the ground, %d seen"),Mine.Num(),Theirs.Num())),Mine.Num()>20 && Mine==Theirs);
    const auto Grown=Field(Host),Seen=Field(Guest);
    Test.TestTrue(At(FString::Printf(TEXT("%d plants, sites and finds, %d seen"),Grown.Num(),Seen.Num())),Grown.Num()>40 && Grown==Seen);
    for (TActorIterator<ATownPlayerCharacter> It(Host.World());It;++It)
    {
        const auto* State=It->GetPlayerState();
        for (TActorIterator<ATownPlayerCharacter> Copy(Guest.World());Copy;++Copy)
            if (Copy->GetPlayerState() && Copy->GetPlayerState()->GetPlayerId()==State->GetPlayerId())
            {
                Test.TestEqual(At(State->GetPlayerName()+TEXT(" holds and does")),Posture(**Copy),Posture(**It));
                Test.TestEqual(At(TEXT("The same name")),Copy->GetPlayerState()->GetPlayerName(),State->GetPlayerName());
            }
    }
}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTownVillageShareTest,"SubProject.Multiplayer.VillagePIE",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FTownVillageShareTest::RunTest(const FString& Parameters)
{
    using namespace TownVillageTest;
    const auto Party=OpenWindows(this,3);
    if (!Party) return false;
    auto& P=*Party;
    struct FScene
    {
        TWeakObjectPtr<ATownNPCCharacter> Walker;
        TWeakObjectPtr<UTownInteractionPoint> Spot;
        TArray<FVector> Seen;
        double Furthest=0;
        int32 Taken=0;
    };
    const auto Scene=MakeShared<FScene>();
    auto& S=*Scene;
    const auto Step=[this](const TCHAR* Name,TFunction<bool()> Do){ ADD_LATENT_AUTOMATION_COMMAND(FTownGuestStep(this,Name,0.,MoveTemp(Do))); };
    Step(TEXT("The first guest"),[this,Party,&P]
    {
        if (FPlatformTime::Seconds()-P.Since<1.) return false;
        return TestTrue(TEXT("On the way"),Visit(P,1));
    });
    Step(TEXT("Arriving"),[Party,&P]{ return P[1].Away() && See(P[0],P[1]) && See(P[1],P[0]); });
    Step(TEXT("A busy village"),[this,Party,Scene,&P,&S]
    {
        auto& Host=P[0];
        auto* Routines=Host.Get<UTownRoutineSubsystem>();
        // The afternoon of an autumn day, when everybody is out.
        Host.Get<UTownClockSubsystem>()->Restore(6000.,FDateTime(2026,10,5));
        Routines->Start();
        const auto People=Host.Get<UTownNeighborSubsystem>()->Residents();
        if (!TestTrue(TEXT("Residents"),People.Num()>=5)) return true;
        TestTrue(TEXT("Takes a seat"),Routines->Send(*People[0],ETownErrand::Seat,true));
        People[0]->Routine->Arrive(ETownStance::Resting,1e9,TownTopics::Daily);
        TestTrue(TEXT("Seated"),People[0]->GetAbilitySystemComponent()->HasMatchingGameplayTag(TownTags::Sitting) && People[0]->GetAttachParentActor());
        // Asleep on the grass.
        People[1]->GetAbilitySystemComponent()->TryActivateAbilityByClass(UTownSitAbility::StaticClass());
        People[1]->GetAbilitySystemComponent()->SetLooseGameplayTagCount(TownTags::Asleep,1);
        People[1]->Routine->Arrive(ETownStance::Resting,1e9,NAME_None);
        People[2]->Routine->Say(FText::FromString(TEXT("오늘은 바람이 좋아")),Host.World()->GetTimeSeconds()+60.);
        People[2]->Routine->Arrive(ETownStance::Idle,1e9,NAME_None);
        TestTrue(TEXT("Goes home"),Routines->Send(*People[3],ETownErrand::Home,true) && People[3]->IsHidden());
        People[3]->Routine->SetDeadline(1e9);
        S.Walker=People[4];
        // Somewhere far enough to be on the way for a while.
        bool bOut=false;
        for (int32 Turn=0;Turn<8 && !bOut;++Turn)
            bOut=Routines->SendTo(*People[4],ETownErrand::Stroll,People[4]->GetActorLocation()+FRotator(0,Turn*45,0).Vector()*700.) &&
                FVector::Dist2D(People[4]->Routine->Route().Last(),People[4]->GetActorLocation())>500.;
        TestTrue(TEXT("Sets out"),bOut);
        for (int32 I=5;I<People.Num();++I) People[I]->Routine->Arrive(ETownStance::Idle,1e9,NAME_None);

        Host.Get<UTownForageSubsystem>()->Start();
        auto* User=Host.Player();
        auto* Actions=Host.Get<UTownInteractionSubsystem>();
        auto* Tree=StandAt(Host,*User,ETownAction::Tree,[](const AActor& Owner){ const auto* T=Cast<ATownAppleTree>(&Owner); return T && T->IsRipe() && !T->TreeId.IsNone(); });
        if (!TestNotNull(TEXT("A tree in reach"),Tree)) return true;
        TestTrue(TEXT("Fruit comes down"),Actions->CompleteInteraction(Actions->StartInteraction(User,Tree)));

        const auto* Grid=Host.Get<UTownDecorationSubsystem>()->IslandGrid();
        const int32 Today=TownField::Today(Host.World());
        TArray<FTownPlant> Plants;
        for (int32 Cell=0;Cell<Grid->Editable.X*Grid->Editable.Y && Plants.Num()<3;Cell+=7)
        {
            const FIntPoint Place=Grid->EditableStart()+FIntPoint(Cell%Grid->Editable.X,Cell/Grid->Editable.X);
            if (Host.Get<UTownDecorationSubsystem>()->FreeSoil(Place))
                Plants.Add({Place,Plants.IsEmpty() ? FName(TEXT("Linden")) : FName(TEXT("Rose")),Today-Plants.Num()});
        }
        Host.Get<UTownGardenSubsystem>()->Restore(Plants);
        auto* Dig=Host.Get<UTownDigSubsystem>();
        FTownDigRecord Dug{Today};
        Dig->Restore(Dug);
        for (const auto& Pair : Dig->Sites()) { Dug.Taken.Add(Pair.Key); break; }
        Dig->Restore(Dug);
        Host.Get<UTownNetSubsystem>()->Restore({Today,{0,7,50}});
        TestTrue(TEXT("A spade in hand"),Actions->ToggleTool(User,1));
        TestTrue(TEXT("A net in the guest's hand"),P[1].Get<UTownInteractionSubsystem>()->ToggleTool(P[1].Player(),3));
        S.Seen={S.Walker->GetActorLocation(),Named<ATownNPCCharacter>(P[1],S.Walker->GetName())->GetActorLocation()};
        P.Since=FPlatformTime::Seconds();
        return true;
    });
    Step(TEXT("A resident walks by"),[this,Party,Scene,&P,&S]
    {
        const auto* Copy=Named<ATownNPCCharacter>(P[1],S.Walker->GetName());
        if (FPlatformTime::Seconds()-P.Since>.5 && S.Walker->Routine->Stance()==ETownStance::Walking)
            S.Furthest=FMath::Max(S.Furthest,FVector::Dist2D(S.Walker->GetActorLocation(),Copy->GetActorLocation()));
        if (FPlatformTime::Seconds()-P.Since<1.6) return false;
        const double Mine=FVector::Dist2D(S.Walker->GetActorLocation(),S.Seen[0]),Theirs=FVector::Dist2D(Copy->GetActorLocation(),S.Seen[1]);
        AddInfo(FString::Printf(TEXT("The resident walked %.0f, the guest saw %.0f, never more than %.0f apart"),Mine,Theirs,S.Furthest));
        TestTrue(TEXT("Walks in both windows"),Mine>70. && Theirs>70. && FMath::Abs(Mine-Theirs)<60. && S.Furthest<70.);
        TestTrue(TEXT("Seen in motion"),Copy->GetVelocity().Size2D()>20. || S.Walker->GetVelocity().Size2D()<20.);
        Compare(*this,P[0],P[1],TEXT("First guest"));
        // The names are made up by the host.
        TestEqual(TEXT("The host's name"),P[0].Player()->GetPlayerState()->GetPlayerName(),FString(TEXT("방장")));
        TestEqual(TEXT("The guest's name"),P[1].Player()->GetPlayerState()->GetPlayerName(),FString(TEXT("손님 1")));
        for (const auto& Window : P.Windows)
        {
            const auto* Local=Window.PC()->GetLocalPlayer();
            TestTrue(TEXT("Nothing about the account"),Local->GetNickname().IsEmpty() && !Local->GetPreferredUniqueNetId().IsValid() &&
                !Window.Player()->GetPlayerState()->GetUniqueId().IsValid() && !Window.Player()->GetPlayerState()->GetPlayerName().Contains(FPlatformProcess::UserName(false)));
        }
        // The host digs while the guest watches.
        auto& Host=P[0];
        auto* Dig=Host.Get<UTownDigSubsystem>();
        const auto Taken=Dig->Snapshot().Taken;
        S.Taken=Taken.Num();
        const auto* Grid=Host.Get<UTownDecorationSubsystem>()->IslandGrid();
        bool bThere=false;
        for (const auto& Pair : Dig->Sites())
            if (!bThere && !Taken.Contains(Pair.Key) && Host.Get<UTownDecorationSubsystem>()->FreeSoil(Pair.Key))
                bThere=Host.Player()->TeleportTo(FVector(Grid->CellCenter(Pair.Key)+FVector(70,0,0))*FVector(1,1,0)+FVector(0,0,Host.Player()->GetActorLocation().Z),FRotator::ZeroRotator,false,false);
        TestTrue(TEXT("Beside a site"),bThere && Host.Get<UTownInteractionSubsystem>()->ToggleTool(Host.Player(),2));
        P.Since=FPlatformTime::Seconds();
        return true;
    });
    Step(TEXT("The host digs"),[this,Party,&P]
    {
        // Settled on the ground first.
        if (FPlatformTime::Seconds()-P.Since<.4) return false;
        P.Since=FPlatformTime::Seconds();
        return TestTrue(TEXT("Digs"),P[0].Player()->GetAbilitySystemComponent()->TryActivateAbilityByClass(UTownFieldAbility::StaticClass()) &&
            P[0].Player()->GetAbilitySystemComponent()->HasMatchingGameplayTag(TownTags::UsingTool));
    });
    Step(TEXT("Seen at work"),[this,Party,&P]
    {
        return Posture(*See(P[1],P[0])).Contains(TEXT("tool 2")) && Posture(*See(P[1],P[0])).Contains(TEXT("UsingTool"));
    });
    Step(TEXT("Dug up"),[this,Party,Scene,&P,&S]
    {
        if (P[0].Get<UTownDigSubsystem>()->Snapshot().Taken.Num()==S.Taken || Posture(*See(P[1],P[0])).Contains(TEXT("UsingTool"))) return false;
        if (P[1].Get<UTownDigSubsystem>()->Snapshot().Taken.Num()==S.Taken) return false;
        // Then the host goes fishing.
        auto& Host=P[0];
        auto* Actions=Host.Get<UTownInteractionSubsystem>();
        Host.Player()->Inventory->TryAdd(TownItems::Rod);
        TestTrue(TEXT("A rod in hand"),Actions->ToggleTool(Host.Player(),0));
        S.Spot=StandAt(Host,*Host.Player(),ETownAction::Fish,[](const AActor&){ return true; });
        if (!TestTrue(TEXT("At the water"),S.Spot.IsValid())) return true;
        S.Spot->BiteDelay=60.f;
        Actions->Advance(Host.Player());
        Actions->Advance(Host.Player());
        TestTrue(TEXT("Line in the water"),Host.Player()->GetAbilitySystemComponent()->HasMatchingGameplayTag(TownTags::Fishing));
        TestTrue(TEXT("A second guest"),Visit(P,2));
        return true;
    });
    Step(TEXT("Arriving late"),[Party,&P]{ return P[2].Away() && See(P[2],P[0]) && See(P[2],P[1]) && See(P[0],P[2]); });
    Step(TEXT("What has just arrived"),[Party,&P]
    {
        P.Since=FPlatformTime::Seconds();
        return true;
    });
    Step(TEXT("The same village"),[this,Party,Scene,&P,&S]
    {
        if (FPlatformTime::Seconds()-P.Since<1.) return false;
        Compare(*this,P[0],P[1],TEXT("First guest"));
        Compare(*this,P[0],P[2],TEXT("Late guest"));
        TestEqual(TEXT("The late guest's name"),See(P[1],P[2])->GetPlayerState()->GetPlayerName(),FString(TEXT("손님 2")));
        for (int32 I=1;I<3;++I)
        {
            TActorIterator<ATownFishingLine> Line(P[I].World());
            TestTrue(TEXT("The line is out"),bool(Line) && !Line->IsHidden());
        }
        // A bite, the catch, and the line is gone.
        auto* Actions=P[0].Get<UTownInteractionSubsystem>();
        Actions->CancelFor(P[0].Player());
        S.Spot->BiteDelay=.1f;
        Actions->Advance(P[0].Player());
        Actions->Advance(P[0].Player());
        return true;
    });
    Step(TEXT("A bite"),[Party,&P]{ return P[0].Get<UTownInteractionSubsystem>()->HasBite(P[0].Player()); });
    Step(TEXT("Reeled in"),[this,Party,&P]
    {
        P[0].Get<UTownInteractionSubsystem>()->Advance(P[0].Player());
        P[0].Get<UTownInteractionSubsystem>()->Advance(P[0].Player());
        P.Since=FPlatformTime::Seconds();
        return true;
    });
    Step(TEXT("No line left"),[this,Party,&P]
    {
        if (FPlatformTime::Seconds()-P.Since<1.4) return false;
        for (const auto& Window : P.Windows) TestFalse(TEXT("The line is gone"),bool(TActorIterator<ATownFishingLine>(Window.World())));
        Compare(*this,P[0],P[2],TEXT("After fishing"));
        // A place that becomes free is given to the next guest.
        P[1].Session()->Leave();
        return true;
    });
    Step(TEXT("The first guest goes"),[Party,&P]{ return P[1].AtHome() && P[0].World()->GetGameState()->PlayerArray.Num()==2; });
    Step(TEXT("And comes back"),[this,Party,&P]
    {
        // The host's village never became the guest's own.
        TestTrue(TEXT("No plants at home"),P[1].Get<UTownGardenSubsystem>()->Snapshot().IsEmpty());
        return TestTrue(TEXT("Knocks"),Visit(P,1));
    });
    Step(TEXT("Back again"),[Party,&P]{ return P[1].Away() && See(P[1],P[0]) && See(P[0],P[1]) && See(P[1],P[0])->GetPlayerState(); });
    Step(TEXT("The name that was free"),[this,Party,&P]
    {
        TestEqual(TEXT("First again"),See(P[0],P[1])->GetPlayerState()->GetPlayerName(),FString(TEXT("손님 1")));
        return true;
    });
    CloseWindows(this,Party);
    return true;
}
#endif
