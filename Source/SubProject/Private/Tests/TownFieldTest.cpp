#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "AbilitySystemComponent.h"
#include "Core/GAS/TownFieldAbility.h"
#include "Core/GAS/TownInteractAbility.h"
#include "Core/Interaction/TownInteractionSubsystem.h"
#include "Core/Inventory/TownInventoryComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/SpringArmComponent.h"
#include "HAL/FileManager.h"
#include "Misc/Paths.h"
#include "Player/Character/TownPlayerCharacter.h"
#include "Player/Input/TownController.h"
#include "Player/UI/TownHUD.h"
#include "TimerManager.h"
#include "Town/Decoration/TownDecorationSubsystem.h"
#include "Town/Environment/TownGrid.h"
#include "Town/Harvest/TownField.h"
#include "Town/Harvest/TownDigSubsystem.h"
#include "Town/Harvest/TownNetSubsystem.h"
#include "Town/Save/TownOrchardSave.h"
#include "Kismet/GameplayStatics.h"
#include "Object/Collectible/TownAppleTree.h"
#include "Object/Building/TownDoor.h"
#include "Town/Housing/TownRoomSubsystem.h"
#include "Town/Housing/TownStorageSubsystem.h"
#include "Town/Museum/TownMuseumSubsystem.h"
#include "Player/Catalog/TownFurnitureBookComponent.h"
#include "Player/Catalog/TownCatalogView.h"
#include "Town/Harvest/TownGardenSubsystem.h"
#include "UnrealClient.h"
#if WITH_EDITOR
#include "Editor.h"
#include "Misc/AutomationTest.h"
#include "Tests/AutomationEditorCommon.h"
#endif

namespace TownFieldTest
{
ATownController* Local(UWorld* World)
{
    for (TActorIterator<ATownController> It(World);It;++It)
        if (It->IsLocalController()) return *It;
    return nullptr;
}

bool Clearing(UWorld* World,FIntPoint& Cell)
{
    auto* Layout=World->GetSubsystem<UTownDecorationSubsystem>();
    auto* Grid=Layout->IslandGrid();
    if (!Grid) return false;
    for (int32 Y=49;Y<70;++Y)
        for (int32 X=52;X<76;++X)
        {
            bool bClear=true;
            for (int32 I=-2;I<=2 && bClear;++I)
                for (int32 J=-2;J<=3 && bClear;++J)
                    bClear=Layout->FreeSoil({X+I,Y+J});
            if (bClear) { Cell={X,Y}; return true; }
        }
    return false;
}

void Stand(ATownPlayerCharacter* Player,FIntPoint Cell,float Yaw=90.f)
{
    const auto* Grid=Player->GetWorld()->GetSubsystem<UTownDecorationSubsystem>()->IslandGrid();
    const FVector Where=Grid->CellCenter(Cell)+FVector(0,0,Player->GetSimpleCollisionHalfHeight()+2);
    Player->SetActorLocationAndRotation(Where,FRotator(0,Yaw,0),false,nullptr,ETeleportType::TeleportPhysics);
}

bool FindSite(UWorld* World,ATownPlayerCharacter* Player,FIntPoint& Where)
{
    auto* Layout=World->GetSubsystem<UTownDecorationSubsystem>();
    const auto& Sites=World->GetSubsystem<UTownDigSubsystem>()->Sites();
    for (const auto& Pair : Sites)
    {
        Where=Pair.Key;
        if (!Layout->FreeSoil(Where) || !Layout->FreeSoil(Where-FIntPoint(1,0)) ||
            !Layout->FreeSoil(Where+FIntPoint(0,1)) || !Layout->FreeSoil(Where+FIntPoint(0,2))) continue;
        bool bAlone=true;
        for (const auto& Other : Sites)
            if (Other.Key!=Where && (Other.Key-Where).Size()<3.) bAlone=false;
        if (!bAlone) continue;
        Stand(Player,Where-FIntPoint(1,0));
        return true;
    }
    return false;
}

bool NearFlight(UWorld* World,ATownPlayerCharacter* User,FName Item,bool bGallery=false)
{
    auto* Layout=World->GetSubsystem<UTownDecorationSubsystem>();
    auto* Net=World->GetSubsystem<UTownNetSubsystem>();
    for (const auto& Pair : Net->Swarm())
    {
        const auto At=Pair.Value.Cell;
        if (Pair.Value.Item!=Item || !Layout->FreeSoil(At) || !Layout->FreeSoil(At-FIntPoint(1,0)) ||
            !Layout->FreeSoil(At+FIntPoint(0,1)) || !Layout->FreeSoil(At+FIntPoint(0,2))) continue;
        if (bGallery)
        {
            const double Seconds=World->GetSubsystem<UTownClockSubsystem>()->Elapsed();
            const double T=FMath::Fmod(Seconds+Pair.Key*2.73+.7,5.);
            if (Item==TownItems::Ember)
            {
                const double Burst=FMath::Fmod(Seconds+(Pair.Key-40)*2.31+1.5,4.);
                if (Burst<1.1 || Burst>1.79) continue;
            }
            else if (Item!=TownItems::JewelBeetle && Item!=TownItems::FlowerBeetle && (T<1.2 || T>3.5)) continue;
            bool bClear=true;
            for (int32 Y=1;Y<=4 && bClear;++Y)
                for (int32 X=-2;X<=0 && bClear;++X)
                    bClear=Layout->FreeSoil(At+FIntPoint(X,Y));
            if (!bClear) continue;
        }
        bool bAlone=true;
        for (const auto& Other : Net->Swarm())
            if (Other.Key!=Pair.Key && (Other.Value.Cell-At).Size()<3.) bAlone=false;
        if (!bAlone) continue;
        Stand(User,At-FIntPoint(1,0));
        return true;
    }
    return false;
}

void Stage(UWorld* World,int32 Step,FIntPoint Cell)
{
    auto* PC=Local(World);
    auto* Player=PC ? PC->GetPawn<ATownPlayerCharacter>() : nullptr;
    auto* HUD=PC ? Cast<ATownHUD>(PC->GetHUD()) : nullptr;
    auto Later=[&](float Delay,int32 Next)
    {
        FTimerHandle Timer;
        World->GetTimerManager().SetTimer(Timer,FTimerDelegate::CreateWeakLambda(World,[World,Next,Cell]
            { Stage(World,Next,Cell); }),Delay,false);
    };
    if (!Player || !HUD || HUD->IsLoadingVillage()) { Later(.3f,Step); return; }
    auto Snap=[&](const TCHAR* Name,float Pause=.6f)
    {
        const auto Folder=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("FieldGallery"));
        IFileManager::Get().MakeDirectory(*Folder,true);
        FScreenshotRequest::RequestScreenshot(Folder/(FString(Name)+TEXT(".png")),true,false);
        Later(Pause,Step+1);
    };
    auto* Actions=World->GetSubsystem<UTownInteractionSubsystem>();
    auto* Garden=World->GetSubsystem<UTownGardenSubsystem>();
    auto* Clock=World->GetSubsystem<UTownClockSubsystem>();
    auto Frame=[&](FName Id)
    {
        if (!NearFlight(World,Player,Id,true) && !NearFlight(World,Player,Id))
            UE_LOG(LogTemp,Error,TEXT("No accessible %s"),*Id.ToString());
    };
    auto Use=[&]{ Player->GetAbilitySystemComponent()->TryActivateAbilityByClass(UTownFieldAbility::StaticClass()); };
    switch (Step)
    {
    case 0:
        if (!Clearing(World,Cell))
        {
            UE_LOG(LogTemp,Error,TEXT("FieldGallery needs a clearing"));
            FPlatformMisc::RequestExit(false);
            return;
        }
        Player->Boom->TargetArmLength=537;
        Player->Boom->TargetOffset.Z=0;
        Stand(Player,Cell);
        Actions->ToggleTool(Player,1);
        Later(.6f,1); break;
    case 1: Use(); Later(.9f,2); break;
    case 2: Stand(Player,Cell,-90); Garden->Cycle(); Use(); Later(1.f,3); break;
    case 3: Snap(TEXT("Planted")); break;
    case 4:
        for (int32 I=0;I<4;++I) Clock->SkipTo(ETownPhase::Morning);
        Later(1.f,5); break;
    case 5: Snap(TEXT("Grown")); break;
    case 6:
        if (!FindSite(World,Player,Cell))
        {
            UE_LOG(LogTemp,Error,TEXT("No accessible seam"));
            FPlatformMisc::RequestExit(false);
            return;
        }
        Actions->ToggleTool(Player,2);
        Later(.7f,7); break;
    case 7: Snap(TEXT("Seam")); break;
    case 8: Use(); Later(.48f,9); break;
    case 9: Snap(TEXT("Dig")); break;
    case 10: Later(.6f,11); break;
    case 11: Snap(TEXT("Fossil"),2.4f); break;
    case 12:
        Actions->ToggleTool(Player,3);
        Clock->StartAt(FDateTime(2032,1,6,11));
        World->GetSubsystem<UTownNetSubsystem>()->Restore({});
        Frame(TownItems::Snowflake);
        Later(.7f,13); break;
    case 13: Snap(TEXT("Snow")); break;
    case 14: Use(); Later(.31f,15); break;
    case 15: Snap(TEXT("Swing")); break;
    case 16: Snap(TEXT("Caught")); break;
    case 17: Frame(TownItems::JewelBeetle); Later(2.4f,18); break;
    case 18: Snap(TEXT("Beetle")); break;
    case 19: Use(); Later(.85f,20); break;
    case 20: Snap(TEXT("Jewel"),2.6f); break;
    case 21:
        Clock->StartAt(FDateTime(2032,4,1,11));
        World->GetSubsystem<UTownNetSubsystem>()->Restore({});
        Frame(TownItems::Petal);
        Later(.7f,22); break;
    case 22: Snap(TEXT("Petal")); break;
    case 23:
        Clock->StartAt(FDateTime(2032,7,1,20));
        World->GetSubsystem<UTownNetSubsystem>()->Restore({});
        Frame(TownItems::Ember);
        Player->Boom->TargetArmLength=820;
        Player->Boom->TargetOffset.Z=115;
        Later(9.5f,24); break;
    case 24: Snap(TEXT("Summer")); break;
    case 25:
        Clock->StartAt(FDateTime(2032,10,1,11));
        World->GetSubsystem<UTownNetSubsystem>()->Restore({});
        Frame(TownItems::MapleLeaf);
        Player->Boom->TargetArmLength=525;
        Player->Boom->TargetOffset.Z=0;
        Later(.7f,26); break;
    case 26: Snap(TEXT("Maple")); break;
    case 27: Frame(TownItems::GinkgoLeaf); Later(.7f,28); break;
    case 28: Snap(TEXT("Ginkgo")); break;
    case 29: Frame(TownItems::FlowerBeetle); Later(.8f,30); break;
    case 30: Snap(TEXT("FlowerBeetle")); break;
    case 31: Use(); Later(2.9f,32); break;
    case 32:
        PC->CatalogView()->Open(PC);
        PC->CatalogView()->Click(FName(TEXT("CatalogChapter"),7));
        Later(.45f,33); break;
    case 33: Snap(TEXT("Insects")); break;
    case 34:
        PC->CatalogView()->Click(FName(TEXT("CatalogChapter"),6));
        Later(.45f,35); break;
    case 35: Snap(TEXT("Seasons")); break;
    default:
        UE_LOG(LogTemp,Display,TEXT("FieldGallery finished"));
        FPlatformMisc::RequestExit(false);
    }
}

FAutoConsoleCommandWithWorld Gallery(TEXT("Town.FieldGallery"),TEXT("Field tools in -game -TownNoSave"),
    FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* World)
    {
        if (!GIsEditor && World && World->WorldType==EWorldType::Game &&
            World->GetMapName().EndsWith(TEXT("L_Orchard")) && FParse::Param(FCommandLine::Get(),TEXT("TownNoSave")))
            Stage(World,0,FIntPoint::ZeroValue);
    }));
}

#if WITH_EDITOR
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTownGrowingTest,"SubProject.Field.Growth",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FTownGrowingTest::RunTest(const FString& Parameters)
{
    const auto Start=FDateTime(2032,2,28);
    TestTrue(TEXT("Civil midnight"),TownField::Date(UTownClockSubsystem::CalendarAt(10799,Start))==TownField::Date(Start) &&
        UTownClockSubsystem::CalendarAt(10800,Start)==FDateTime(2032,2,29) &&
        UTownClockSubsystem::CalendarAt(14400,Start)==FDateTime(2032,2,29,6));
    using Clock=UTownClockSubsystem;
    const FDateTime Stamp(2032,2,28,16);
    const auto Next=Stamp+FTimespan::FromDays(1);
    const double Resume=Clock::ResumeAt(1200,Start,Stamp,Next);
    TestEqual(TEXT("One day offline"),Resume,1200.+Clock::DaySeconds,.000001);
    TestEqual(TEXT("No replay"),Clock::ResumeAt(Resume,Start,Next,Next),Resume);
    TestTrue(TEXT("Rollback or pre-v12"),Clock::ResumeAt(1200,Start,Next,Stamp)==1200 &&
        Clock::ResumeAt(1200,Start,FDateTime(),Next)==1200);
    TestTrue(TEXT("Three months"),Clock::CalendarAt(Clock::ResumeAt(1200,Start,Stamp,FDateTime(2032,5,28,16)),Start)==FDateTime(2032,5,28,8));
    const double Far=Clock::ResumeAt(1200,Start,Stamp,FDateTime::MaxValue());
    TestTrue(TEXT("Far future stays loadable"),Clock::ValidTime(Far,Start) && Clock::CalendarAt(Far,Start).GetYear()==9999);
    using namespace TownItems;
    for (int32 Month=1;Month<=12;++Month)
    {
        const auto Items=UTownNetSubsystem::Season(FDateTime(2032,Month,1,18));
        TestTrue(TEXT("Calendar seasons"),Month<3 || Month==12 ? Items.Contains(Snowflake) :
            Month<6 ? Items.Contains(Petal) : Month<9 ? Items.Contains(Ember) &&
            UTownNetSubsystem::Season(FDateTime(2032,Month,1,17,59)).IsEmpty() :
            Items.Contains(MapleLeaf) && Items.Contains(GinkgoLeaf));
    }
    FTownPlant Tree{{5,5},TEXT("Linden"),2},Rose{{6,5},TEXT("Rose"),2};
    TestTrue(TEXT("Different maturity"),UTownGardenSubsystem::Stage(Tree,2)==0 && UTownGardenSubsystem::Stage(Tree,4)==1 &&
        UTownGardenSubsystem::Stage(Rose,4)==2 && UTownGardenSubsystem::Stage(Tree,6)==2);
    return true;
}

struct FTownFieldRun
{
    int32 Step=0;
    FString Prompt;
    double Ready=0.;
    double Deadline=FPlatformTime::Seconds()+60.;
    FIntPoint Cell;
    FName Item;
    TArray<FTownStack> Before;
};

DEFINE_LATENT_AUTOMATION_COMMAND_TWO_PARAMETER(FTownToolRoute,FAutomationTestBase*,Test,TSharedRef<FTownFieldRun>,Run);

bool FTownToolRoute::Update()
{
    if (FPlatformTime::Seconds()>Run->Deadline) { Test->AddError(TEXT("Field timeout")); return true; }
    UWorld* World=GEditor->PlayWorld;
    if (!World || !World->HasBegunPlay() || World->GetTimeSeconds()<FMath::Max(.5,Run->Ready)) return false;
    auto* PC=TownFieldTest::Local(World);
    auto* Player=PC ? PC->GetPawn<ATownPlayerCharacter>() : nullptr;
    if (!Test->TestNotNull(TEXT("Player"),Player)) return true;
    auto* Actions=World->GetSubsystem<UTownInteractionSubsystem>();
    auto* Layout=World->GetSubsystem<UTownDecorationSubsystem>();
    auto* Garden=World->GetSubsystem<UTownGardenSubsystem>();
    auto* Dig=World->GetSubsystem<UTownDigSubsystem>();
    auto* Net=World->GetSubsystem<UTownNetSubsystem>();
    auto* Museum=World->GetSubsystem<UTownMuseumSubsystem>();
    auto* Bag=Player->Inventory.Get();
    auto* ASC=Player->GetAbilitySystemComponent();
    auto Busy=[&]{ return ASC->HasMatchingGameplayTag(TownTags::UsingTool); };
    auto Use=[&]{ return ASC->TryActivateAbilityByClass(UTownFieldAbility::StaticClass()); };
    auto RotateKey=[&](EInputEvent Event)
    {
        PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),EKeys::R,Event,FPlatformTime::Cycles64()));
    };
    auto PressR=[&]
    {
        Run->Prompt=Garden->Prompt();
        RotateKey(IE_Pressed);
        // Enhanced Input dispatches the binding on the following frame.
        Run->Ready=World->GetTimeSeconds()+.12;
    };
    auto& Cell=Run->Cell;
    if (Busy()) return false;
    switch (Run->Step++)
    {
    case 0:
        {
            auto* Clock=World->GetSubsystem<UTownClockSubsystem>();
            Clock->StartAt(FDateTime(2032,1,1,3,30));
            Test->TestTrue(TEXT("Pre-dawn"),Clock->Epoch()==FDateTime(2031,12,31) && Clock->Phase()==ETownPhase::Night &&
                FMath::IsNearlyEqual(Clock->Hour(),3.5f) && Clock->Calendar()==FDateTime(2032,1,1,3,30));
            Clock->SkipTo(ETownPhase::Morning);
            Test->TestTrue(TEXT("Civil date stays"),Clock->Calendar().GetDate()==FDateTime(2032,1,1) && Clock->Day()==2);
            Clock->StartAt(FDateTime(2027,1,1,8));
            // The artificial rewind must also discard the 2032 swarm.
            Net->Restore({});
        }
        if (!Test->TestTrue(TEXT("Clearing"),TownFieldTest::Clearing(World,Cell))) return true;
        TownFieldTest::Stand(Player,Cell);
        Actions->ToggleTool(Player,1);
        for (const auto Tag : TArray<FGameplayTag>{TownTags::Talking,TownTags::Decorating})
        {
            ASC->AddLooseGameplayTag(Tag);
            Test->TestFalse(TEXT("Busy"),Use());
            ASC->RemoveLooseGameplayTag(Tag);
        }
        Test->TestTrue(TEXT("Spade starts"),Use() && Busy());
        Actions->ToggleTool(Player,1);
        Test->TestFalse(TEXT("Unequip cancels"),Busy());
        Actions->ToggleTool(Player,1);
        Use();
        TownFieldTest::Stand(Player,Cell+FIntPoint(0,1));
        return false;
    case 1:
        Test->TestTrue(TEXT("Movement aborts"),Garden->Snapshot().IsEmpty());
        TownFieldTest::Stand(Player,Cell);
        {
            const auto* Grid=Layout->IslandGrid();
            const auto Next=Cell+FIntPoint(1,0);
            auto* Other=World->SpawnActor<ACharacter>(Grid->CellCenter(Next)+FVector(0,0,100),FRotator::ZeroRotator);
            if (!Test->TestNotNull(TEXT("Other character"),Other)) return true;
            Test->TestFalse(TEXT("Other pawn still blocks planting"),Layout->FreeSoil(Next,false,Player));
            Other->Destroy();
            Player->AddActorWorldOffset(Player->GetActorForwardVector()*(Grid->TileCm*.5-3));
            Test->TestTrue(TEXT("Own capsule overlaps next cell"),!Layout->FreeSoil(Next) && Layout->FreeSoil(Next,false,Player));
        }
        Test->TestTrue(TEXT("Only one action"),Use() && Busy() && !Use());
        return false;
    case 2:
        Test->TestTrue(TEXT("One tree"),Garden->Snapshot().Num()==1 && Garden->Contains(Cell+FIntPoint(1,0)));
        Test->TestTrue(TEXT("No paving"),Layout->CanPaint(Cell+FIntPoint(1,0),ETownPath::Earth)==ETownEditResult::Planted);
        Test->TestTrue(TEXT("Plant blocks chair"),Layout->CanPlace({TownItems::Chair,Cell+FIntPoint(1,0),0})==ETownEditResult::Planted);
        Use();
        Test->TestFalse(TEXT("Occupied"),Busy());
        PressR();
        return false;
    case 3:
        RotateKey(IE_Released);
        Test->TestTrue(TEXT("Outdoor R"),Garden->Prompt()!=Run->Prompt);
        TownFieldTest::Stand(Player,Cell,-45);
        Player->AddActorWorldOffset(-Player->GetActorForwardVector()*(Layout->IslandGrid()->TileCm*.55));
        Use();
        return false;
    case 4:
        Test->TestTrue(TEXT("Diagonal rose"),Garden->Contains(Cell-FIntPoint(1,1)) && !Garden->Contains(Cell) &&
            Garden->Snapshot().ContainsByPredicate([](const FTownPlant& Plant){ return Plant.Kind==TEXT("Rose"); }));
        {
            auto Saved=Garden->Snapshot();
            const int32 Now=TownField::Today(World);
            Test->TestTrue(TEXT("Plant snapshot"),Garden->Valid(Saved,Now,Layout->Snapshot()));
            Garden->Restore({});
            Garden->Restore(Saved);
            if (Saved.Num()!=2) { Test->AddError(TEXT("Expected two plants")); return true; }
            Saved[0].Cell=Saved[1].Cell;
            Test->TestFalse(TEXT("Duplicate tile"),Garden->Valid(Saved,Now,Layout->Snapshot()));
        }
        Garden->Cycle();
        Use();
        return false;
    case 5:
        Test->TestTrue(TEXT("Lift"),Garden->Snapshot().Num()==1 && Layout->FreeSoil(Cell-FIntPoint(1,1)));
        Dig->Restore({});
        if (!Test->TestTrue(TEXT("Daily site"),TownFieldTest::FindSite(World,Player,Cell))) return true;
        Run->Item=Dig->Sites().FindRef(Cell);
        Run->Before=Bag->Snapshot();
        Actions->ToggleTool(Player,2);
        Test->TestTrue(TEXT("Identify fossil"),TownItems::IsFossil(Run->Item) && Use() && Busy());
        Actions->ToggleTool(Player,2);
        Test->TestTrue(TEXT("Cancel keeps seam"),!Busy() && Dig->Snapshot().Taken.IsEmpty());
        Actions->ToggleTool(Player,2);
        Test->TestTrue(TEXT("Resume"),Use() && Busy());
        while (Bag->TryAdd(TownItems::Apple,10)) {}
        return false;
    case 6:
        Test->TestTrue(TEXT("Full at finish"),Dig->Snapshot().Taken.IsEmpty() && Bag->Count(Run->Item)==0);
        Use();
        Test->TestFalse(TEXT("Full at start"),Busy());
        Bag->Restore(Run->Before);
        Use();
        return false;
    case 7:
    {
        const auto Saved=Dig->Snapshot();
        Test->TestTrue(TEXT("Claim once"),Bag->Count(Run->Item)==1 && Saved.Taken.Contains(Cell));
        auto* Saves=World->GetSubsystem<UTownOrchardSaveSubsystem>();
        auto* File=Saves->Capture(Player);
        Test->TestTrue(TEXT("Restore same-day claims"),Saves->Restore(Player,File) && Dig->Snapshot().Taken==Saved.Taken);
        Actions->ToggleTool(Player,2);
        Test->TestTrue(TEXT("Deterministic site"),Dig->Sites().FindRef(Cell)==Run->Item);
        Use();
        Test->TestTrue(TEXT("Dug site stays empty"),!Busy() && Bag->Count(Run->Item)==1);
        World->GetSubsystem<UTownClockSubsystem>()->SkipTo(ETownPhase::Night);
        Test->TestTrue(TEXT("Midnight replaces claims"),Dig->Snapshot().Date==Saved.Date+1 && Dig->Snapshot().Taken.IsEmpty());
        Actions->ToggleTool(Player,3);
        if (!Test->TestTrue(TEXT("Beetle"),TownFieldTest::NearFlight(World,Player,TownItems::RhinoBeetle))) return true;
        Test->TestTrue(TEXT("Swing starts"),Use() && Busy() && !Use());
        Actions->ToggleTool(Player,3);
        Test->TestTrue(TEXT("Cancel swing"),Net->Snapshot().Caught.IsEmpty());
        Actions->ToggleTool(Player,3);
        Run->Before=Bag->Snapshot();
        while (Bag->TryAdd(TownItems::Apple,10)) {}
        Use();
        Test->TestTrue(TEXT("Net respects full bag"),!Busy() && Net->Snapshot().Caught.IsEmpty());
        Bag->Restore(Run->Before);
        Use();
        return false;
    }
    case 8:
    {
        const auto Record=Net->Snapshot();
        const auto Bug=TownItems::RhinoBeetle;
        Test->TestTrue(TEXT("Beetle recorded"),Record.Caught.Num()==1 && Bag->Count(Bug)==1 && Player->FurnitureBook->Knows(Bug));
        Net->Restore(Record);
        Test->TestTrue(TEXT("Donate once"),Museum->Donate(Player,Bug)==ETownDonation::Ok &&
            Museum->Donate(Player,Bug)==ETownDonation::Already && Player->FurnitureBook->Knows(Bug) && !Bag->Count(Bug));
        if (!Test->TestTrue(TEXT("Snow"),TownFieldTest::NearFlight(World,Player,TownItems::Snowflake))) return true;
        return false;
    }
    case 9:
    {
        Use();
        if (!Busy()) --Run->Step;
        return false;
    }
    case 10:
        Test->TestTrue(TEXT("Snowflake in book and museum"),Player->FurnitureBook->Knows(TownItems::Snowflake) &&
            Museum->Donate(Player,TownItems::Snowflake)==ETownDonation::Ok && Museum->Has(TownItems::Snowflake));
        {
            auto* Saves=World->GetSubsystem<UTownOrchardSaveSubsystem>();
            auto* Clock=World->GetSubsystem<UTownClockSubsystem>();
            auto* Data=Saves->Capture(Player);
            const auto Before=Clock->Calendar();
            if (!Test->TestTrue(TEXT("Field record"),Data && Data->Version==UTownOrchardSave::CurrentVersion && Data->Island.Plants.Num()==1 && Data->Island.Net.Caught.Num()==2)) return true;
            TActorIterator<ATownAppleTree> Tree(World);
            if (!Tree) { Test->AddError(TEXT("Missing orchard tree")); return true; }
            Data->Island.FruitTimers.Add(Tree->TreeId,60.f);
            Data->Island.SavedUtc-=FTimespan::FromDays(1);
            TArray<uint8> Bytes;
            UGameplayStatics::SaveGameToMemory(Data,Bytes);
            auto* Read=Cast<UTownOrchardSave>(UGameplayStatics::LoadGameFromMemory(Bytes));
            if (!Test->TestTrue(TEXT("Offline restore"),Read && Saves->Restore(Player,Read))) return true;
            const auto After=Clock->Calendar();
            Test->TestTrue(TEXT("One calendar day, no backlog"),FMath::IsNearlyEqual((After-Before).GetTotalSeconds(),86400.,.001) &&
                Tree->IsRipe() && Garden->Snapshot().Num()==1 && Dig->Snapshot().Taken.IsEmpty() &&
                Net->Snapshot().Caught.IsEmpty() && Museum->Has(TownItems::Snowflake));
            auto* Fresh=Saves->Capture(Player);
            Test->TestTrue(TEXT("UTC advances once"),Fresh->Island.SavedUtc==UTownClockSubsystem::UtcStamp() &&
                Saves->Restore(Player,Fresh) && Saves->Restore(Player,Fresh) && Clock->Calendar()==After);
            Fresh->Island.SavedUtc+=FTimespan::FromDays(3);
            Test->TestTrue(TEXT("Clock rollback"),Saves->Restore(Player,Fresh) && Clock->Calendar()==After);
            Fresh->Island.SavedUtc=UTownClockSubsystem::UtcStamp()-FTimespan::FromDays(90);
            Test->TestTrue(TEXT("Season change"),Saves->Restore(Player,Fresh) &&
                UTownNetSubsystem::Season(Clock->Calendar()).Contains(TownItems::Petal) &&
                UTownGardenSubsystem::Stage(Fresh->Island.Plants[0],TownField::Today(World))==2);
            Fresh->Island.Net.Caught={1,1};
            Test->TestFalse(TEXT("Reject duplicate claim"),Saves->Restore(Player,Fresh));
            Fresh->Island.Net.Caught.Reset();
            Fresh->Island.Buried.Taken={{-1,-1}};
            Test->TestFalse(TEXT("Reject invalid excavation"),Saves->Restore(Player,Fresh));
            Fresh->Island.Buried.Taken.Reset();
            Fresh->Island.Plants[0].Kind=TEXT("Unknown");
            Test->TestFalse(TEXT("Reject unknown plant"),Saves->Restore(Player,Fresh));
            Fresh->SetVersion(11);
            Fresh->Island.CafeEmployee=TEXT("Miso");
            Fresh->Island.CafeTill=348;
            Fresh->Island.IslandSeed=727;
            Fresh->Island.FirstDate=FDateTime(2050,1,1);
            Bytes.Reset();
            UGameplayStatics::SaveGameToMemory(Fresh,Bytes);
            auto* Old=Cast<UTownOrchardSave>(UGameplayStatics::LoadGameFromMemory(Bytes));
            Test->TestTrue(TEXT("V11 keeps clock and no offline credit"),Old && Saves->Restore(Player,Old) &&
                FMath::IsNearlyEqual(Clock->Elapsed(),Fresh->Island.Clock,.0001) && Clock->Epoch()==UTownClockSubsystem::LegacyDate() &&
                Garden->Snapshot().IsEmpty() && Museum->Has(TownItems::Snowflake));
            const auto* Upgraded=Saves->Capture(Player);
            Test->TestTrue(TEXT("Cafe and seed preserved"),Upgraded->Island.CafeEmployee==Fresh->Island.CafeEmployee &&
                Upgraded->Island.CafeTill==348 && Upgraded->Island.IslandSeed==727);
            Garden->Cycle();
            Actions->ToggleTool(Player,1);
            if (!Test->TestTrue(TEXT("Removal clearing"),TownFieldTest::Clearing(World,Cell))) return true;
            TownFieldTest::Stand(Player,Cell);
            Test->TestTrue(TEXT("Start before unpossess"),Use() && Busy());
            PC->UnPossess();
            Test->TestTrue(TEXT("Possession lost"),!Busy() && Garden->Snapshot().IsEmpty());
            PC->Possess(Player);
            for (TActorIterator<ATownDoor> It(World);It;++It)
                if (It->Address==UTownStorageSubsystem::Home && !It->bExit)
                    Player->SetActorLocation(It->Landing(),false,nullptr,ETeleportType::TeleportPhysics);
            if (!Test->TestTrue(TEXT("Enter home"),ASC->TryActivateAbilityByClass(UTownInteractAbility::StaticClass()))) return true;
        }
        return false;
    case 11:
    {
        if (!Layout->IsAvailable() || !Layout->IsIndoors()) { --Run->Step; return false; }
        if (TownFieldTools::Equipped(*ASC)!=1) Actions->ToggleTool(Player,1);
        PressR();
        return false;
    }
    case 12:
    {
        RotateKey(IE_Released);
        Use();
        Test->TestTrue(TEXT("No indoor use or rotation"),!Busy() && Garden->Prompt()==Run->Prompt);
        return true;
    }
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTownFieldPIETest,"SubProject.Field.ToolsPIE",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FTownFieldPIETest::RunTest(const FString& Parameters)
{
    FAutomationEditorCommonUtils::LoadMap(FPaths::ProjectContentDir()/TEXT("SubProject/Town/Orchard/L_Orchard.umap"));
    ADD_LATENT_AUTOMATION_COMMAND(FStartPIECommand(false));
    ADD_LATENT_AUTOMATION_COMMAND(FTownToolRoute(this,MakeShared<FTownFieldRun>()));
    ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
    return true;
}
#endif
#endif
