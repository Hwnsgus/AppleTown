#include "NPC/Schedule/TownRoutineSubsystem.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
#include "AbilitySystemComponent.h"
#include "Core/GAS/TownInteractAbility.h"
#include "Core/GAS/TownRestAbility.h"
#include "Core/Interaction/TownInteractionPoint.h"
#include "Core/Interaction/TownInteractionSubsystem.h"
#include "Core/Inventory/TownInventoryComponent.h"
#include "Core/Inventory/TownItems.h"
#include "Core/Time/TownClockSubsystem.h"
#include "Editor.h"
#include "Engine/DataTable.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/WorldSettings.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/AutomationTest.h"
#include "NPC/Character/TownNPCCharacter.h"
#include "NPC/Dialogue/TownDialogue.h"
#include "NPC/Personality/TownResidentData.h"
#include "NPC/TownNeighborSubsystem.h"
#include "Object/Building/TownDoor.h"
#include "Object/Collectible/TownAppleTree.h"
#include "Player/Character/TownPlayerCharacter.h"
#include "Player/Friendship/TownFriendshipComponent.h"
#include "Tests/AutomationEditorCommon.h"
#include "Town/Decoration/TownDecorationSubsystem.h"
#include "Town/Environment/TownDaylightSubsystem.h"
#include "Town/Environment/TownGrid.h"
#include "Town/Housing/TownRoomSubsystem.h"
#include "Town/Rest/TownRestSubsystem.h"
#include "Town/Save/TownOrchardSave.h"

// Every personality must be able to answer everywhere the game can start a conversation.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTownDialogueTest,"SubProject.Residents.Dialogue",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FTownDialogueTest::RunTest(const FString& Parameters)
{
    const auto* Table=LoadObject<UDataTable>(nullptr,TEXT("/Game/SubProject/NPC/Dialogue/DT_Dialogue.DT_Dialogue"));
    if (!TestNotNull(TEXT("Dialogue table"),Table)) return false;
    TSet<FName> Known{TownTopics::Daily,TownTopics::Asleep,TownTopics::AtHome,TownTopics::Invite,TownTopics::New,
        TownTopics::Path,TownTopics::Market,TownTopics::Cafe,TownTopics::CafeOrder,TownTopics::CafeServed,
        TownTopics::CafeWrong,TownTopics::Regular,TownTopics::Furniture,TownTopics::StaffTerms,TownTopics::StaffFriend,TownTopics::StaffYes,
        TownTopics::StaffLater,TownTopics::StaffBye,TownTopics::StaffWork,TownTopics::ShopOrder,TownTopics::ShopServed,
        TownTopics::ShopTrade,TownTopics::ShopName,TownTopics::ShopConfirm,TownTopics::ShopFounded,TownTopics::ShopChanged,
        TownTopics::Loan,TownTopics::LoanPaid,TownTopics::LoanDone,TownTopics::Museum,TownTopics::MuseumThanks,TownTopics::MuseumFull,
        TownTopics::BoutiqueBuy,TownTopics::BoutiqueBought,TownTopics::BoutiqueSell,TownTopics::BoutiqueSold};
    for (const auto& Item : TownItems::Catalog())
        if (Item.IsFurniture()) Known.Add(Item.Id);
    for (const auto& Row : Table->GetRowMap())
    {
        const auto& Line=*reinterpret_cast<const FTownLine*>(Row.Value);
        TestTrue(Row.Key.ToString()+TEXT(" has a known topic"),Known.Contains(Line.Topic));
        TestTrue(Row.Key.ToString()+TEXT(" fits the speech box"),!Line.Text.IsEmpty() && Line.Text.ToString().Len()<=48);
        TestTrue(Row.Key.ToString()+TEXT(" has a reachable friendship"),Line.MinTier>=0 && Line.MinTier<=3);
    }
    FRandomStream Random(7);
    for (int32 P=int32(ETownPersonality::Lazy);P<=int32(ETownPersonality::Shy);++P)
    {
        auto* Resident=NewObject<UTownResidentData>();
        Resident->Id=TEXT("NewFace");
        Resident->Personality=ETownPersonality(P);
        for (const FName Topic : {TownTopics::Daily,TownTopics::Asleep,TownTopics::AtHome,TownTopics::Invite,
            TownTopics::New,TownTopics::Path,TownTopics::Market,TownTopics::Cafe,TownTopics::CafeOrder,TownTopics::CafeServed,
            TownTopics::CafeWrong,TownTopics::Regular,TownTopics::Furniture,TownTopics::StaffTerms,TownTopics::StaffFriend,TownTopics::StaffYes,
        TownTopics::StaffLater,TownTopics::StaffBye,TownTopics::StaffWork,TownTopics::ShopOrder,TownTopics::ShopServed})
            for (int32 Phase=0;Phase<4;++Phase)
                TestFalse(TEXT("A new resident of any personality can talk"),
                    TownDialogue::Pick(Table,{Resident,Topic,ETownPhase(Phase),0,NAME_None},Random).IsNone());
        bool bIntimate=false;
        FName Last;
        for (int32 I=0;I<200;++I)
        {
            const FName Early=TownDialogue::Pick(Table,{Resident,TownTopics::Daily,ETownPhase::Evening,0,Last},Random);
            TestTrue(TEXT("No repeat, no secret for a stranger"),Early!=Last && Table->FindRow<FTownLine>(Early,TEXT(""))->MinTier==0);
            Last=Early;
            bIntimate|=Table->FindRow<FTownLine>(TownDialogue::Pick(Table,
                {Resident,TownTopics::Daily,ETownPhase::Evening,3,NAME_None},Random),TEXT(""))->MinTier==3;
        }
        TestTrue(TEXT("Best friends hear new lines"),bIntimate);
        for (int32 Phase=0;Phase<4;++Phase)
            TestTrue(TEXT("Every quarter has a plan"),!UTownRoutineSubsystem::Plan(ETownPersonality(P),ETownPhase(Phase)).IsEmpty());
    }
    return true;
}

namespace TownResidentTest
{
struct FDay
{
    double Deadline=FPlatformTime::Seconds()+150;
    double Next=.4;
    double Started=0;
    int32 Phase=0;
    float Dilation=1.f;
    TMap<FName,FVector> Seen;
};
}

DEFINE_LATENT_AUTOMATION_COMMAND_TWO_PARAMETER(FTownLiveADay,FAutomationTestBase*,Test,TSharedPtr<TownResidentTest::FDay>,Day);

bool FTownLiveADay::Update()
{
    using E=ETownEditResult;
    if (FPlatformTime::Seconds()>Day->Deadline)
    {
        Test->AddError(FString::Printf(TEXT("Residents timed out in phase %d"),Day->Phase));
        return true;
    }
    UWorld* World=GEditor->PlayWorld;
    if (!World || !World->HasBegunPlay() || World->GetTimeSeconds()<Day->Next) return false;
    auto* PC=World->GetFirstPlayerController();
    auto* Player=PC ? PC->GetPawn<ATownPlayerCharacter>() : nullptr;
    if (!Test->TestNotNull(TEXT("Player"),Player)) return true;
    auto* Neighbors=World->GetSubsystem<UTownNeighborSubsystem>();
    auto* Routines=World->GetSubsystem<UTownRoutineSubsystem>();
    auto* Clock=World->GetSubsystem<UTownClockSubsystem>();
    auto* Rooms=World->GetSubsystem<UTownRoomSubsystem>();
    auto* Actions=World->GetSubsystem<UTownInteractionSubsystem>();
    auto* Layout=World->GetSubsystem<UTownDecorationSubsystem>();
    auto* Rest=World->GetSubsystem<UTownRestSubsystem>();
    auto* Saves=World->GetSubsystem<UTownOrchardSaveSubsystem>();
    auto* Bond=Player->Friendship.Get();
    const auto Who=[&](FName Id){ return Neighbors->ResidentAt(Id); };
    const auto Has=[](const ATownNPCCharacter* Resident,FGameplayTag Tag)
    {
        return Resident->GetAbilitySystemComponent()->HasMatchingGameplayTag(Tag);
    };
    const auto Put=[&](FName Item,FIntPoint Cell,int32 Turns=0)
    {
        return Layout->Place(Player,Player->Inventory->FindSlot(Item),{Item,Cell,uint8(Turns)})==E::Ok;
    };
    const auto Stand=[&](FVector Place)
    {
        Place.Z=92;
        Player->SetActorLocation(Place,false,nullptr,ETeleportType::TeleportPhysics);
    };
    const auto Press=[&]{ return Player->GetAbilitySystemComponent()->TryActivateAbilityByClass(UTownInteractAbility::StaticClass()); };
    const auto Door=[&](FName Address)
    {
        for (TActorIterator<ATownDoor> It(World);It;++It)
        {
            if (It->bExit!=Address.IsNone() || (!It->bExit && It->Address!=Address)) continue;
            if (It->bExit) Player->SetActorLocation(It->Point->GetComponentLocation()+FVector(79,0,0));
            else Stand(It->Landing());
            return true;
        }
        return false;
    };
    const auto Wait=[&](float Seconds,float Dilation=1.f)
    {
        World->GetWorldSettings()->SetTimeDilation(Dilation);
        ++Day->Phase;
        Day->Started=World->GetTimeSeconds();
        Day->Next=World->GetTimeSeconds()+Seconds;
        return false;
    };
    const FIntPoint Bench(58,50),Bed(55,50),Lamp(62,50),Fresh(60,52);
    switch (Day->Phase)
    {
    case 0:
    {
        Test->TestTrue(TEXT("Open moving parcel"),Saves->OfferFurniture(Player));
        const auto Residents=Neighbors->Residents();
        Test->TestEqual(TEXT("Five neighbours"),Residents.Num(),5);
        TSet<ETownPersonality> Kinds;
        for (const auto* Resident : Residents) Kinds.Add(Resident->Resident->Personality);
        Test->TestEqual(TEXT("Five personalities"),Kinds.Num(),5);
        Test->TestTrue(TEXT("Midnight before the business reset"),
            UTownClockSubsystem::CalendarAt(3*UTownClockSubsystem::PhaseSeconds)==FDateTime(2027,1,2));
        Test->TestTrue(TEXT("Calendar handles month boundaries"),
            UTownClockSubsystem::CalendarAt(31*UTownClockSubsystem::DaySeconds)==FDateTime(2027,2,1,6));
        Test->TestTrue(TEXT("First day starts in the morning"),Clock->Day()==1 && Clock->Phase()==ETownPhase::Morning &&
            FMath::IsNearlyEqual(Clock->Hour(),8.f,.1f));
        Test->TestFalse(TEXT("Automation keeps residents still until asked"),Routines->IsRunning());
        for (const FName Id : {TEXT("Miso"),TEXT("Nari"),TEXT("Toto"),TEXT("Bomi"),TEXT("Lumi")})
            if (!Test->TestNotNull(TEXT("Resident owns an address"),Who(Id))) return true;
        Test->TestTrue(TEXT("Knock on a neighbour's door"),Door(TEXT("Miso")) && Press());
        return Wait(.6f);
    }
    case 1:
    {
        Test->TestTrue(TEXT("Locked before an invitation"),!Rooms->IsChangingRooms() && Rooms->CurrentAddress().IsNone());
        auto* Miso=Who(TEXT("Miso"));
        Bond->Restore({{TEXT("Miso"),45}});
        Stand(Miso->GetActorLocation()+FVector(-95,0,0));
        for (int32 I=0;I<4;++I)
        {
            Test->TestTrue(TEXT("Talk"),Actions->StartInteraction(Player,Miso->TalkPoint).IsValid());
            Test->TestFalse(TEXT("Speaks from the table"),Miso->TalkPoint->Dialogue.IsEmpty());
            Actions->CancelFor(Player);
        }
        Test->TestTrue(TEXT("Ten for a greeting, then one, one and nothing"),Bond->Points(TEXT("Miso"))==57 && !Bond->IsInvited(TEXT("Miso")));
        Test->TestTrue(TEXT("A new quarter counts again"),Bond->Talk(TEXT("Miso"),Clock->Quarter()+1,true)==13);
        Actions->StartInteraction(Player,Miso->TalkPoint);
        Actions->CancelFor(Player);
        Test->TestTrue(TEXT("A friend invites you"),Bond->Tier(TEXT("Miso"))==ETownFriendTier::Friend && Bond->IsInvited(TEXT("Miso")));

        if (!Test->TestTrue(TEXT("Furnish the square"),Put(TownItems::Bench,Bench) && Put(TownItems::Bed,Bed) && Put(TownItems::Lamp,Lamp))) return true;
        Routines->Start();
        for (const FName Id : {TEXT("Bomi"),TEXT("Nari")})
            Test->TestTrue(TEXT("Late risers are at home"),Who(Id)->IsHidden() && !Who(Id)->TalkPoint->bEnabled &&
                Who(Id)->Routine->Stance()==ETownStance::Indoors);
        Test->TestTrue(TEXT("Walk to a seat"),Routines->Send(*Who(TEXT("Toto")),ETownErrand::Seat));
        Test->TestTrue(TEXT("Reserved while walking"),Who(TEXT("Toto"))->Routine->Target().Item==TownItems::Bench);
        Stand(FVector(-950,50,0));
        return Wait(.2f,4.f);
    }
    case 2:
    {
        auto* Toto=Who(TEXT("Toto"));
        if (Toto->Routine->Stance()==ETownStance::Walking && World->GetTimeSeconds()-Day->Started<25.) return false;
        const FVector Place=Layout->PieceTransform(NAME_None,Layout->At(Bench)).GetLocation();
        if (!Test->TestTrue(TEXT("Sits on the player's bench"),Toto->Routine->Stance()==ETownStance::Resting && Has(Toto,TownTags::Sitting) &&
            FVector::Dist2D(Toto->GetActorLocation(),Place)<70. && Toto->GetAttachParentActor())) return true;
        const FVector Front=Layout->PieceTransform(NAME_None,Layout->At(Bench)).GetUnitAxis(EAxis::X);
        Test->TestTrue(TEXT("Faces the front"),(Toto->GetActorForwardVector()|Front)>.95);
        Stand(Toto->GetActorLocation()+Front*95.);
        const int32 Before=Bond->Points(TEXT("Toto"));
        Test->TestTrue(TEXT("Talk to somebody seated"),Actions->StartInteraction(Player,Toto->TalkPoint).IsValid());
        Test->TestEqual(TEXT("Happy about the bench"),Bond->Points(TEXT("Toto"))-Before,13);
        Test->TestTrue(TEXT("Stays seated while talking"),(Toto->GetActorForwardVector()|Front)>.95);
        Actions->CancelFor(Player);
        Stand(FVector(-950,50,0));
        Test->TestTrue(TEXT("Take the bench away"),Layout->Take(Player,Bench)==E::Ok);
        Test->TestTrue(TEXT("Back on their feet, surprised"),Toto->Routine->Stance()==ETownStance::Idle && !Has(Toto,TownTags::Resting) &&
            !Toto->GetAttachParentActor() && Toto->GetActorEnableCollision() && Toto->GetCharacterMovement()->MovementMode==MOVE_Walking &&
            Toto->GetActorLocation().Z<100. && !Toto->Routine->Bubble(World->GetTimeSeconds()).IsEmpty());
        if (!Test->TestTrue(TEXT("Something new"),Put(TownItems::Chair,Fresh))) return true;
        return Wait(.3f,3.f);
    }
    case 3:
    {
        const ATownNPCCharacter* Visitor=nullptr;
        bool bComing=false;
        for (const auto* Resident : Neighbors->Residents())
        {
            bComing|=Resident->Routine->IsCurious();
            if (Resident->Routine->Topic()==TownTopics::New) Visitor=Resident;
        }
        if (!Visitor && bComing && World->GetTimeSeconds()-Day->Started<25.) return false;
        Test->TestTrue(TEXT("Somebody comes to look at new furniture"),Visitor && FVector::Dist2D(Visitor->GetActorLocation(),
            Layout->IslandGrid()->CellCenter(Fresh))<240.);

        // A bed outdoors is a bed.
        auto* Bomi=Who(TEXT("Bomi"));
        for (int32 I=0;I<20 && !Has(Bomi,TownTags::Lying);++I) Routines->Send(*Bomi,ETownErrand::Nap,true);
        Test->TestTrue(TEXT("Naps in the outdoor bed"),!Bomi->IsHidden() && Has(Bomi,TownTags::Lying) && Has(Bomi,TownTags::Asleep));
        Test->TestTrue(TEXT("Take a bed from under a sleeper"),Layout->Take(Player,Bed)==E::Ok && !Has(Bomi,TownTags::Resting) && !Has(Bomi,TownTags::Asleep));
        Test->TestTrue(TEXT("Put it back"),Put(TownItems::Bed,Bed));

        // Fence somebody in. They stay put instead of walking through.
        auto* Lumi=Who(TEXT("Lumi"));
        const FIntPoint Pen(62,54);
        const auto* Grid=Layout->IslandGrid();
        Lumi->SetActorLocation(Grid->CellCenter(Pen)+FVector(0,0,91),false,nullptr,ETeleportType::TeleportPhysics);
        // Nobody else may happen to stroll through the building site.
        for (auto* Resident : Neighbors->Residents())
            if (Resident!=Lumi && FVector::Dist2D(Resident->GetActorLocation(),Grid->CellCenter(Pen))<500.)
                Routines->Send(*Resident,ETownErrand::Home,true);
        for (int32 Y=-1;Y<=1;++Y)
            for (int32 X=-1;X<=1;++X)
                if (X || Y) Test->TestTrue(TEXT("Fence"),Put(TownItems::Fence,Pen+FIntPoint(X,Y)));
        Test->TestFalse(TEXT("No way home through a fence"),Routines->Send(*Lumi,ETownErrand::Home));
        for (int32 Y=-1;Y<=1;++Y)
            for (int32 X=-1;X<=1;++X)
                if (X || Y) Layout->Take(Player,Pen+FIntPoint(X,Y));
        Test->TestTrue(TEXT("Free again"),Routines->Send(*Lumi,ETownErrand::Home));

        // The player's own sleep.
        for (TActorIterator<ATownAppleTree> Tree(World);Tree;++Tree) Tree->SetRemaining(400.f);
        Stand(Layout->PieceTransform(NAME_None,Layout->At(Bed)).GetLocation()+FVector(0,-110,0));
        auto* Point=Actions->FindNearest(Player);
        if (!Test->TestTrue(TEXT("Bed offers sleep"),Point && Point->Action==ETownAction::Sleep)) return true;
        Press();
        Test->TestTrue(TEXT("Choosing a time"),Rest->IsChoosing(Player));
        Press();
        const double Elapsed=Clock->Elapsed();
        Test->TestTrue(TEXT("Changing your mind costs no time"),!Rest->IsChoosing(Player) &&
            !Rest->SleepUntil(Player,ETownPhase::Evening) && FMath::IsNearlyEqual(Elapsed,Clock->Elapsed(),.01));
        Press();
        Test->TestTrue(TEXT("Sleep until evening"),Rest->SleepUntil(Player,ETownPhase::Evening) && Rest->IsAsleep());
        Test->TestFalse(TEXT("Only once"),Rest->SleepUntil(Player,ETownPhase::Night));
        return Wait(1.6f);
    }
    case 4:
    {
        Test->TestTrue(TEXT("Evening of the same day"),!Rest->IsAsleep() && Clock->Phase()==ETownPhase::Evening && Clock->Day()==1);
        for (TActorIterator<ATownAppleTree> Tree(World);Tree;++Tree) Test->TestTrue(TEXT("Apples grew overnight"),Tree->IsRipe());
        Test->TestTrue(TEXT("Lamps are lit"),World->GetSubsystem<UTownDaylightSubsystem>()->AreLampsLit());
        Test->TestTrue(TEXT("The grumpy one is out"),Who(TEXT("Nari"))->Routine->Stance()!=ETownStance::Indoors);
        for (const auto* Resident : Neighbors->Residents()) Day->Seen.Add(Resident->Resident->Id,Resident->GetActorLocation());
        return Wait(75.f,6.f);
    }
    case 5:
    {
        int32 Moved=0;
        const auto* Grid=Layout->IslandGrid();
        for (const auto* Resident : Neighbors->Residents())
        {
            Moved+=FVector::Dist2D(Day->Seen.FindRef(Resident->Resident->Id),Resident->GetActorLocation())>80.;
            FIntPoint Cell;
            Test->TestTrue(TEXT("Residents stay on the island"),Grid->WorldToCell(Resident->GetActorLocation(),Cell) &&
                Resident->GetActorLocation().Z>40. && Resident->GetActorLocation().Z<190.);
        }
        // Somebody on a bench may stay for almost three minutes.
        if (Moved<3 && World->GetTimeSeconds()-Day->Started<200.) return false;
        Test->TestTrue(TEXT("The village moves by itself"),Moved>=3);
        Clock->SkipTo(ETownPhase::Night);
        for (const FName Id : {TEXT("Miso"),TEXT("Toto"),TEXT("Bomi"),TEXT("Lumi")})
            Test->TestTrue(TEXT("At home by night"),Who(Id)->Routine->Stance()==ETownStance::Indoors && Who(Id)->IsHidden());
        Test->TestTrue(TEXT("Night owl"),!Who(TEXT("Nari"))->IsHidden());
        Test->TestTrue(TEXT("Not even an invited guest wakes a sleeper"),Door(TEXT("Miso")) && Press() && !Rooms->IsChangingRooms());
        Clock->SkipTo(ETownPhase::Morning);
        Test->TestTrue(TEXT("Home and awake"),Routines->Send(*Who(TEXT("Miso")),ETownErrand::Home,true));
        Test->TestTrue(TEXT("Guests may enter"),Door(TEXT("Miso")) && Press());
        return Wait(1.f);
    }
    case 6:
    {
        if (Rooms->IsChangingRooms()) return false;
        auto* Miso=Who(TEXT("Miso"));
        if (!Test->TestEqual(TEXT("Inside"),Rooms->CurrentAddress(),FName(TEXT("Miso")))) return true;
        Test->TestTrue(TEXT("The host is in the room"),!Miso->IsHidden() && Miso->Routine->HasGuest() && Miso->TalkPoint->bEnabled &&
            FVector::Dist2D(Miso->GetActorLocation(),Rooms->CurrentGrid()->GetActorLocation())<400.);
        Test->TestTrue(TEXT("A new day"),Clock->Day()==2 && Miso->Routine->HasGuest() && !Miso->IsHidden());
        Test->TestTrue(TEXT("Leave"),Door(NAME_None) && Press());
        return Wait(1.f);
    }
    case 7:
    {
        if (Rooms->IsChangingRooms()) return false;
        auto* Miso=Who(TEXT("Miso"));
        Test->TestTrue(TEXT("The host stays behind the door"),Rooms->CurrentAddress().IsNone() && Miso->IsHidden() && !Miso->Routine->HasGuest());
        Routines->Stop();
        auto* State=Saves->Capture(Player);
        Test->TestTrue(TEXT("Time and friends are captured"),State->Version==UTownOrchardSave::CurrentVersion && State->Personal.Friends.Num()>=2 &&
            FMath::IsNearlyEqual(State->Island.Clock,Clock->Elapsed(),.1));
        TArray<uint8> Bytes;
        UGameplayStatics::SaveGameToMemory(State,Bytes);
        auto* Read=Cast<UTownOrchardSave>(UGameplayStatics::LoadGameFromMemory(Bytes));
        Clock->SkipTo(ETownPhase::Night);
        Bond->Restore({});
        Test->TestTrue(TEXT("Round trip"),Read && Saves->Restore(Player,Read) && Clock->Day()==2 && Clock->Phase()==ETownPhase::Morning &&
            Bond->IsInvited(TEXT("Miso")) && Bond->Points(TEXT("Miso"))>=60);
        if (!Read) return true;
        Read->Personal.Friends.Add(FTownFriendship(Read->Personal.Friends[0]));
        Test->TestFalse(TEXT("Duplicate friend refused"),Saves->Restore(Player,Read));
        Read->Personal.Friends.Pop();
        Read->Island.Clock=-1;
        Test->TestFalse(TEXT("Negative time refused"),Saves->Restore(Player,Read));

        // An older profile that already furnished Nari's house keeps access to it.
        auto* Old=Saves->Capture(Player);
        Old->SetVersion(3);
        Old->Personal.Friends.Reset();
        Old->Island.Clock=UTownClockSubsystem::FirstMorning;
        auto& Room=Old->Island.Layout.Rooms.Add(TEXT("Nari"));
        Room.Dimensions={8,8};
        Room.Furniture.Add({TownItems::Chair,{0,0},0});
        Test->TestTrue(TEXT("Version 3 upgrade"),Saves->Restore(Player,Old) && Clock->Day()==1 && Bond->IsInvited(TEXT("Nari")) && !Bond->IsInvited(TEXT("Toto")));
        World->GetWorldSettings()->SetTimeDilation(1.f);
        return true;
    }
    default: return true;
    }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTownResidentDayTest,"SubProject.Residents.DayPIE",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FTownResidentDayTest::RunTest(const FString& Parameters)
{
    FAutomationEditorCommonUtils::LoadMap(FPaths::ProjectContentDir()/TEXT("SubProject/Town/Orchard/L_Orchard.umap"));
    ADD_LATENT_AUTOMATION_COMMAND(FStartPIECommand(false));
    ADD_LATENT_AUTOMATION_COMMAND(FTownLiveADay(this,MakeShared<TownResidentTest::FDay>()));
    ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
    return true;
}

namespace TownConversationTest
{
struct FDay
{
    double Deadline=FPlatformTime::Seconds()+60;
    double Next=.4;
    double Started=0;
    int32 Phase=0;
};
}

DEFINE_LATENT_AUTOMATION_COMMAND_TWO_PARAMETER(FTownLiveAConversation,FAutomationTestBase*,Test,TSharedPtr<TownConversationTest::FDay>,Day);

bool FTownLiveAConversation::Update()
{
    if (FPlatformTime::Seconds()>Day->Deadline)
    {
        Test->AddError(FString::Printf(TEXT("Conversation test timed out in phase %d"),Day->Phase));
        return true;
    }
    UWorld* World=GEditor->PlayWorld;
    if (!World || !World->HasBegunPlay() || World->GetTimeSeconds()<Day->Next) return false;
    auto* PC=World->GetFirstPlayerController();
    auto* Player=PC ? PC->GetPawn<ATownPlayerCharacter>() : nullptr;
    if (!Test->TestNotNull(TEXT("Player"),Player)) return true;
    auto* Neighbors=World->GetSubsystem<UTownNeighborSubsystem>();
    auto* Routines=World->GetSubsystem<UTownRoutineSubsystem>();
    auto* Actions=World->GetSubsystem<UTownInteractionSubsystem>();
    auto* Saves=World->GetSubsystem<UTownOrchardSaveSubsystem>();
    auto* Bond=Player->Friendship.Get();
    const auto Who=[&](FName Id){ return Neighbors->ResidentAt(Id); };
    const auto Wait=[&](float Seconds,float Dilation=1.f)
    {
        World->GetWorldSettings()->SetTimeDilation(Dilation);
        ++Day->Phase;
        Day->Started=World->GetTimeSeconds();
        Day->Next=World->GetTimeSeconds()+Seconds;
        return false;
    };
    switch (Day->Phase)
    {
    case 0:
    {
        Test->TestTrue(TEXT("Open moving parcel"),Saves->OfferFurniture(Player));
        Routines->Start();
        // Bomi and Nari are late risers and start the morning indoors; Toto and Miso are both out and about.
        auto* Toto=Who(TEXT("Toto"));
        auto* Miso=Who(TEXT("Miso"));
        if (!Test->TestTrue(TEXT("Two residents to talk"),Toto!=nullptr && Miso!=nullptr)) return true;
        Toto->SetActorLocation(Miso->GetActorLocation()+FVector(90,0,0),false,nullptr,ETeleportType::TeleportPhysics);
        Neighbors->StartConversation(*Toto,*Miso);
        Test->TestTrue(TEXT("Both sides are marked as talking"),
            Toto->GetAbilitySystemComponent()->HasMatchingGameplayTag(TownTags::Talking) &&
            Miso->GetAbilitySystemComponent()->HasMatchingGameplayTag(TownTags::Talking));
        Test->TestFalse(TEXT("A conversing resident is no longer free to invite or hire"),Neighbors->IsFree(*Miso));
        Test->TestEqual(TEXT("The opening line reaches both sides"),Toto->TalkPoint->Dialogue.ToString(),Miso->TalkPoint->Dialogue.ToString());
        Player->SetActorLocation(Miso->GetActorLocation()+FVector(0,-95,0),false,nullptr,ETeleportType::TeleportPhysics);
        const int32 Before=Bond->Points(TEXT("Miso"));
        Test->TestTrue(TEXT("Join from the listener's side"),Actions->StartInteraction(Player,Miso->TalkPoint).IsValid());
        Test->TestEqual(TEXT("Hears the line already under way, not a line picked for this visit"),
            Miso->TalkPoint->Dialogue.ToString(),FString(TEXT("있잖아, 있잖아!")));
        Test->TestTrue(TEXT("Joining still grows friendship"),Bond->Points(TEXT("Miso"))>Before);
        Actions->CancelFor(Player);
        // A second F right behind the first only catches the same exchange again; nothing breaks or doubles up.
        Test->TestTrue(TEXT("A duplicate join is still clean"),Actions->StartInteraction(Player,Miso->TalkPoint).IsValid());
        Actions->CancelFor(Player);
        return Wait(5.5f,2.f);
    }
    case 1:
    {
        auto* Toto=Who(TEXT("Toto"));
        auto* Miso=Who(TEXT("Miso"));
        Test->TestTrue(TEXT("The exchange moved on to a later line"),!Toto->TalkPoint->Dialogue.IsEmpty() &&
            Toto->TalkPoint->Dialogue.ToString()==Miso->TalkPoint->Dialogue.ToString() &&
            Toto->TalkPoint->Dialogue.ToString()!=TEXT("있잖아, 있잖아!"));
        Test->TestTrue(TEXT("Still talking mid-exchange"),Neighbors->IsConversing(*Toto) && Neighbors->IsConversing(*Miso));
        // The listener vanishes outright; the speaker must not end up stuck talking to nobody.
        Miso->Destroy();
        return Wait(.3f);
    }
    case 2:
    {
        auto* Toto=Who(TEXT("Toto"));
        if (!Test->TestNotNull(TEXT("The speaker survives a vanished partner"),Toto)) return true;
        Test->TestFalse(TEXT("Cleared once the other side is gone"),
            Toto->GetAbilitySystemComponent()->HasMatchingGameplayTag(TownTags::Talking) || Neighbors->IsConversing(*Toto));
        Routines->Stop();
        World->GetWorldSettings()->SetTimeDilation(1.f);
        return true;
    }
    default: return true;
    }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTownConversationJoinTest,"SubProject.Residents.ConversationPIE",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FTownConversationJoinTest::RunTest(const FString& Parameters)
{
    FAutomationEditorCommonUtils::LoadMap(FPaths::ProjectContentDir()/TEXT("SubProject/Town/Orchard/L_Orchard.umap"));
    ADD_LATENT_AUTOMATION_COMMAND(FStartPIECommand(false));
    ADD_LATENT_AUTOMATION_COMMAND(FTownLiveAConversation(this,MakeShared<TownConversationTest::FDay>()));
    ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
    return true;
}

namespace TownVisitTest
{
struct FDay
{
    double Deadline=FPlatformTime::Seconds()+60;
    double Next=.4;
    int32 Phase=0;
};
}

DEFINE_LATENT_AUTOMATION_COMMAND_TWO_PARAMETER(FTownVisitNeighbors,FAutomationTestBase*,Test,TSharedPtr<TownVisitTest::FDay>,Day);

bool FTownVisitNeighbors::Update()
{
    if (FPlatformTime::Seconds()>Day->Deadline)
    {
        Test->AddError(FString::Printf(TEXT("Visits timed out in phase %d"),Day->Phase));
        return true;
    }
    UWorld* World=GEditor->PlayWorld;
    if (!World || !World->HasBegunPlay() || World->GetTimeSeconds()<Day->Next) return false;
    auto* PC=World->GetFirstPlayerController();
    auto* Player=PC ? PC->GetPawn<ATownPlayerCharacter>() : nullptr;
    if (!Test->TestNotNull(TEXT("Player"),Player)) return true;
    auto* Neighbors=World->GetSubsystem<UTownNeighborSubsystem>();
    auto* Routines=World->GetSubsystem<UTownRoutineSubsystem>();
    auto* Clock=World->GetSubsystem<UTownClockSubsystem>();
    auto* Rooms=World->GetSubsystem<UTownRoomSubsystem>();
    auto* Actions=World->GetSubsystem<UTownInteractionSubsystem>();
    auto* Bond=Player->Friendship.Get();
    if (Rooms->IsChangingRooms()) return false;
    const auto Who=[&](FName Id){ return Neighbors->ResidentAt(Id); };
    const auto Asleep=[&](FName Id){ return Who(Id)->GetAbilitySystemComponent()->HasMatchingGameplayTag(TownTags::Asleep); };
    // None is the way out. Returns whether the door opened.
    const auto Use=[&](FName Address)
    {
        for (TActorIterator<ATownDoor> It(World);It;++It)
        {
            if (It->bExit!=Address.IsNone() || (!It->bExit && It->Address!=Address)) continue;
            FVector Place=It->bExit ? It->Point->GetComponentLocation()+FVector(79,0,0) : It->Landing();
            if (!It->bExit) Place.Z=92;
            Player->SetActorLocation(Place,false,nullptr,ETeleportType::TeleportPhysics);
            Player->GetAbilitySystemComponent()->TryActivateAbilityByClass(UTownInteractAbility::StaticClass());
            return Rooms->IsChangingRooms();
        }
        return false;
    };
    const auto Wait=[&](float Seconds)
    {
        ++Day->Phase;
        Day->Next=World->GetTimeSeconds()+Seconds;
        return false;
    };
    switch (Day->Phase)
    {
    case 0:
        Routines->Start();
        Test->TestTrue(TEXT("A late riser at home but awake"),Routines->IsHome(*Who(TEXT("Nari"))) && !Routines->IsAsleepAtHome(*Who(TEXT("Nari"))));
        Test->TestTrue(TEXT("The sleepyhead is in bed"),Routines->IsAsleepAtHome(*Who(TEXT("Bomi"))));
        Bond->Invite(TEXT("Bomi"));
        Test->TestFalse(TEXT("No visit to a sleeper, invited or not"),Use(TEXT("Bomi")));
        Routines->Send(*Who(TEXT("Toto")),ETownErrand::Stroll,true);
        Test->TestFalse(TEXT("An empty house needs an invitation"),Use(TEXT("Toto")));
        Bond->Invite(TEXT("Toto"));
        Test->TestTrue(TEXT("With one it opens"),Use(TEXT("Toto")));
        return Wait(.6f);
    case 1:
        Test->TestTrue(TEXT("Nobody is copied into an empty house"),Rooms->CurrentAddress()==TEXT("Toto") &&
            !Who(TEXT("Toto"))->Routine->HasGuest() && !Routines->IsHome(*Who(TEXT("Toto"))));
        Test->TestTrue(TEXT("Back out"),Use(NAME_None));
        return Wait(.6f);
    case 2:
        Test->TestFalse(TEXT("Still a stranger to Miso"),Bond->IsInvited(TEXT("Miso")));
        Test->TestTrue(TEXT("Miso stays in"),Routines->Send(*Who(TEXT("Miso")),ETownErrand::Home,true));
        Test->TestTrue(TEXT("Anybody may drop in on somebody awake"),Use(TEXT("Miso")));
        return Wait(.6f);
    case 3:
    {
        auto* Miso=Who(TEXT("Miso"));
        Test->TestTrue(TEXT("Miso is here and awake"),Rooms->CurrentAddress()==TEXT("Miso") && !Miso->IsHidden() && Miso->Routine->HasGuest() && !Asleep(TEXT("Miso")));
        Player->SetActorLocation(Miso->GetActorLocation()+FVector(95,0,0),false,nullptr,ETeleportType::TeleportPhysics);
        Test->TestTrue(TEXT("And talks"),Actions->StartInteraction(Player,Miso->TalkPoint).IsValid() && !Miso->TalkPoint->Dialogue.IsEmpty());
        Clock->SkipTo(ETownPhase::Night);
        return Wait(.3f);
    }
    case 4:
        Test->TestFalse(TEXT("Nobody falls asleep in the middle of a talk"),Asleep(TEXT("Miso")));
        Actions->CancelFor(Player);
        return Wait(4.5f);
    case 5:
        Test->TestTrue(TEXT("Asleep with the guest still inside"),Asleep(TEXT("Miso")) && Rooms->CurrentAddress()==TEXT("Miso") &&
            Who(TEXT("Miso"))->Routine->HasGuest() && !Who(TEXT("Miso"))->IsHidden());
        Test->TestTrue(TEXT("The way out is never locked"),Use(NAME_None));
        return Wait(.6f);
    case 6:
    {
        auto* Miso=Who(TEXT("Miso"));
        Test->TestTrue(TEXT("Outside again"),Rooms->CurrentAddress().IsNone() && Miso->IsHidden() && !Miso->Routine->HasGuest());
        Bond->Invite(TEXT("Miso"));
        Test->TestFalse(TEXT("The door stays shut until morning"),Use(TEXT("Miso")));
        Clock->SkipTo(ETownPhase::Morning);
        Routines->Send(*Miso,ETownErrand::Home,true);
        Test->TestTrue(TEXT("Morning"),Use(TEXT("Miso")));
        return Wait(.6f);
    }
    case 7:
        Test->TestTrue(TEXT("Awake and sitting again"),!Asleep(TEXT("Miso")) &&
            Who(TEXT("Miso"))->GetAbilitySystemComponent()->HasMatchingGameplayTag(TownTags::Resting) &&
            !Who(TEXT("Miso"))->GetAbilitySystemComponent()->HasMatchingGameplayTag(TownTags::Lying));
        Routines->Stop();
        return true;
    default: return true;
    }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTownVisitTest,"SubProject.Residents.VisitPIE",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FTownVisitTest::RunTest(const FString& Parameters)
{
    FAutomationEditorCommonUtils::LoadMap(FPaths::ProjectContentDir()/TEXT("SubProject/Town/Orchard/L_Orchard.umap"));
    ADD_LATENT_AUTOMATION_COMMAND(FStartPIECommand(false));
    ADD_LATENT_AUTOMATION_COMMAND(FTownVisitNeighbors(this,MakeShared<TownVisitTest::FDay>()));
    ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
    return true;
}

namespace TownHostTest
{
struct FDay
{
    double Deadline=FPlatformTime::Seconds()+75;
    double Next=.4;
    double Until=0;
    int32 Phase=0;
    FVector Last=FVector::ZeroVector;
    FIntPoint Chair=FIntPoint(0,0);
    int32 Walks=0;
    bool bWalking=false;
    bool bSat=false;
    bool bStood=false;
};
}

DEFINE_LATENT_AUTOMATION_COMMAND_TWO_PARAMETER(FTownStayWithAHost,FAutomationTestBase*,Test,TSharedPtr<TownHostTest::FDay>,Day);

bool FTownStayWithAHost::Update()
{
    if (FPlatformTime::Seconds()>Day->Deadline)
    {
        Test->AddError(FString::Printf(TEXT("The host timed out in phase %d after %d walks, sat %d, stood %d"),Day->Phase,Day->Walks,Day->bSat,Day->bStood));
        return true;
    }
    UWorld* World=GEditor->PlayWorld;
    if (!World || !World->HasBegunPlay() || World->GetTimeSeconds()<Day->Next) return false;
    auto* PC=World->GetFirstPlayerController();
    auto* Player=PC ? PC->GetPawn<ATownPlayerCharacter>() : nullptr;
    if (!Test->TestNotNull(TEXT("Player"),Player)) return true;
    auto* Routines=World->GetSubsystem<UTownRoutineSubsystem>();
    auto* Rooms=World->GetSubsystem<UTownRoomSubsystem>();
    auto* Layout=World->GetSubsystem<UTownDecorationSubsystem>();
    if (Rooms->IsChangingRooms()) return false;
    auto* Miso=World->GetSubsystem<UTownNeighborSubsystem>()->ResidentAt(TEXT("Miso"));
    auto& Routine=*Miso->Routine;
    auto* ASC=Miso->GetAbilitySystemComponent();
    const auto Use=[&](FName Address)
    {
        for (TActorIterator<ATownDoor> It(World);It;++It)
        {
            if (It->bExit!=Address.IsNone() || (!It->bExit && It->Address!=Address)) continue;
            FVector Place=It->bExit ? It->Point->GetComponentLocation()+FVector(79,0,0) : It->Landing();
            if (!It->bExit) Place.Z=92;
            Player->SetActorLocation(Place,false,nullptr,ETeleportType::TeleportPhysics);
            Player->GetAbilitySystemComponent()->TryActivateAbilityByClass(UTownInteractAbility::StaticClass());
            return Rooms->IsChangingRooms();
        }
        return false;
    };
    const auto Wait=[&](float Seconds)
    {
        ++Day->Phase;
        Day->Next=World->GetTimeSeconds()+Seconds;
        return false;
    };
    const auto Put=[&](FName Item,FIntPoint Cell)
    {
        Player->Inventory->TryAdd(Item,1);
        return Layout->Place(Player,Player->Inventory->FindSlot(Item),{Item,Cell,0})==ETownEditResult::Ok;
    };
    // Watches one visit. Nothing may stand still for good, leave the room or turn invisible.
    const auto Observe=[&]
    {
        FIntPoint Cell;
        if (!Rooms->CurrentGrid()->WorldToCell(Miso->GetActorLocation(),Cell) || Miso->IsHidden() || !Routine.HasGuest() || Routine.Stance()!=ETownStance::Indoors)
            Test->AddError(FString::Printf(TEXT("The host left the room at %s"),*Miso->GetActorLocation().ToString()));
        const bool bMoving=!Routine.Route().IsEmpty();
        if (bMoving && Miso->GetVelocity().Size2D()>20. && !Day->bWalking)
        {
            Day->bWalking=true;
            ++Day->Walks;
        }
        if (!bMoving)
        {
            Day->bWalking=false;
            (ASC->HasMatchingGameplayTag(TownTags::Resting) ? Day->bSat : Day->bStood)=true;
            // No need to wait for the next idea.
            Routine.SetDeadline(FMath::Min(Routine.Deadline(),World->GetTimeSeconds()+.6));
        }
    };
    switch (Day->Phase)
    {
    case 0:
    {
        // Keep this visit's original single-seat scenario in a pre-furnished legacy room.
        auto Island=Layout->Snapshot();
        Island.Rooms.Add(TEXT("Miso"),{{8,8},{{TownItems::Planter,{0,0}}}});
        Test->TestTrue(TEXT("Legacy home without seats"),Layout->Restore(Island));
        Routines->Start();
        Routines->Send(*Miso,ETownErrand::Home,true);
        Test->TestTrue(TEXT("Visit Miso"),Use(TEXT("Miso")));
        return Wait(.6f);
    }
    case 1:
        Test->TestTrue(TEXT("A greeting at the door"),Rooms->CurrentAddress()==TEXT("Miso") && Routine.HasGuest() && !Routine.Bubble(World->GetTimeSeconds()).IsEmpty());
        // The guest steps out of the way.
        Player->SetActorLocation(Rooms->CurrentGrid()->CellCenter({1,5})+FVector(0,0,92),false,nullptr,ETeleportType::TeleportPhysics);
        World->GetWorldSettings()->SetTimeDilation(3.f);
        return Wait(.1f);
    case 2:
        Observe();
        if (Day->Walks<3) return false;
        Test->TestTrue(TEXT("Moves about without a chair"),Day->bStood && !Day->bSat);
        return Wait(0.f);
    case 3:
    {
        // Chairs along the wall, away from wherever the host is now.
        FIntPoint Cell;
        Rooms->CurrentGrid()->WorldToCell(Miso->GetActorLocation(),Cell);
        Day->Chair=Cell.X<4 ? FIntPoint(6,1) : FIntPoint(1,1);
        Test->TestTrue(TEXT("Furnish"),Put(TownItems::Chair,Day->Chair) && Put(TownItems::Lamp,Day->Chair+FIntPoint(0,2)));
        Day->bSat=Day->bStood=false;
        Day->Walks=0;
        return Wait(0.f);
    }
    case 4:
        Observe();
        if (!ASC->HasMatchingGameplayTag(TownTags::Resting)) return false;
        Test->TestTrue(TEXT("Sits on the new chair"),Routine.Target().Item==TownItems::Chair && Routine.Target().Cell==Day->Chair);
        // Talking keeps the host in the seat.
        ASC->AddLooseGameplayTag(TownTags::Talking);
        Day->Last=Miso->GetActorLocation();
        Routine.SetDeadline(0);
        return Wait(1.5f);
    case 5:
        Test->TestTrue(TEXT("Nobody walks off in the middle of a talk"),Miso->GetActorLocation().Equals(Day->Last,1.));
        ASC->RemoveLooseGameplayTag(TownTags::Talking);
        Day->bStood=false;
        return Wait(0.f);
    case 6:
        Observe();
        if (!Day->bStood) return false;
        Test->TestFalse(TEXT("Gets up again"),ASC->HasMatchingGameplayTag(TownTags::Resting));
        Day->bSat=false;
        return Wait(0.f);
    case 7:
        Observe();
        if (!Day->bSat) return false;
        Test->TestTrue(TEXT("The chair is taken away"),Layout->Take(Player,Day->Chair)==ETownEditResult::Ok);
        Test->TestTrue(TEXT("Up in surprise, still at home"),!ASC->HasMatchingGameplayTag(TownTags::Resting) && Routine.HasGuest() && Routine.Target().Item.IsNone());
        return Wait(.2f);
    case 8:
        // Leave while the host is on the way somewhere.
        Observe();
        if (!Day->bWalking) return false;
        World->GetWorldSettings()->SetTimeDilation(1.f);
        Test->TestTrue(TEXT("Out while the host is walking"),Use(NAME_None));
        return Wait(.6f);
    case 9:
        Test->TestTrue(TEXT("Back to normal behind the closed door"),Rooms->CurrentAddress().IsNone() && Miso->IsHidden() && !Routine.HasGuest() &&
            Routine.Stance()==ETownStance::Indoors && Routine.Route().IsEmpty() && !ASC->HasMatchingGameplayTag(TownTags::Talking) && !ASC->HasMatchingGameplayTag(TownTags::Resting));
        Test->TestTrue(TEXT("And out for a walk"),Routines->Send(*Miso,ETownErrand::Stroll) && !Miso->IsHidden());
        Routines->Stop();
        return true;
    default: return true;
    }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTownHostTest,"SubProject.Residents.HostPIE",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FTownHostTest::RunTest(const FString& Parameters)
{
    FAutomationEditorCommonUtils::LoadMap(FPaths::ProjectContentDir()/TEXT("SubProject/Town/Orchard/L_Orchard.umap"));
    ADD_LATENT_AUTOMATION_COMMAND(FStartPIECommand(false));
    ADD_LATENT_AUTOMATION_COMMAND(FTownStayWithAHost(this,MakeShared<TownHostTest::FDay>()));
    ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
    return true;
}
#endif
