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
    auto Snap=[&](const TCHAR* Name)
    {
        const auto Folder=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("FieldGallery"));
        IFileManager::Get().MakeDirectory(*Folder,true);
        FScreenshotRequest::RequestScreenshot(Folder/(FString(Name)+TEXT(".png")),true,false);
        Later(.6f,Step+1);
    };
    auto* Actions=World->GetSubsystem<UTownInteractionSubsystem>();
    auto* Garden=World->GetSubsystem<UTownGardenSubsystem>();
    auto* Clock=World->GetSubsystem<UTownClockSubsystem>();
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
    case 11: Snap(TEXT("Fossil")); break;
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
    FTownPlant Tree{{5,5},TEXT("Linden"),2},Rose{{6,5},TEXT("Rose"),2};
    TestTrue(TEXT("Different maturity"),UTownGardenSubsystem::Stage(Tree,2)==0 && UTownGardenSubsystem::Stage(Tree,4)==1 &&
        UTownGardenSubsystem::Stage(Rose,4)==2 && UTownGardenSubsystem::Stage(Tree,6)==2);
    return true;
}

struct FTownFieldRun
{
    int32 Step=0;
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
    if (!World || !World->HasBegunPlay() || World->GetTimeSeconds()<.5f) return false;
    auto* PC=TownFieldTest::Local(World);
    auto* Player=PC ? PC->GetPawn<ATownPlayerCharacter>() : nullptr;
    if (!Test->TestNotNull(TEXT("Player"),Player)) return true;
    auto* Actions=World->GetSubsystem<UTownInteractionSubsystem>();
    auto* Layout=World->GetSubsystem<UTownDecorationSubsystem>();
    auto* Garden=World->GetSubsystem<UTownGardenSubsystem>();
    auto* Dig=World->GetSubsystem<UTownDigSubsystem>();
    auto* Bag=Player->Inventory.Get();
    auto* ASC=Player->GetAbilitySystemComponent();
    auto Busy=[&]{ return ASC->HasMatchingGameplayTag(TownTags::UsingTool); };
    auto Use=[&]{ return ASC->TryActivateAbilityByClass(UTownFieldAbility::StaticClass()); };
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
        Test->TestTrue(TEXT("Only one action"),Use() && Busy() && !Use());
        return false;
    case 2:
        Test->TestTrue(TEXT("One tree"),Garden->Snapshot().Num()==1 && Garden->Contains(Cell+FIntPoint(1,0)));
        Test->TestTrue(TEXT("No paving"),Layout->CanPaint(Cell+FIntPoint(1,0),ETownPath::Earth)==ETownEditResult::Reserved);
        Use();
        Test->TestFalse(TEXT("Occupied"),Busy());
        Garden->Cycle();
        TownFieldTest::Stand(Player,Cell,-90);
        Use();
        return false;
    case 3:
        Test->TestTrue(TEXT("Rose"),Garden->Contains(Cell-FIntPoint(1,0)));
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
    case 4:
        Test->TestTrue(TEXT("Lift"),Garden->Snapshot().Num()==1 && Layout->FreeSoil(Cell-FIntPoint(1,0)));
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
    case 5:
        Test->TestTrue(TEXT("Full at finish"),Dig->Snapshot().Taken.IsEmpty() && Bag->Count(Run->Item)==0);
        Use();
        Test->TestFalse(TEXT("Full at start"),Busy());
        Bag->Restore(Run->Before);
        Use();
        return false;
    case 6:
    {
        const auto Saved=Dig->Snapshot();
        Test->TestTrue(TEXT("Claim once"),Bag->Count(Run->Item)==1 && Saved.Taken.Contains(Cell));
        Dig->Restore(Saved);
        Test->TestTrue(TEXT("Deterministic site"),Dig->Sites().FindRef(Cell)==Run->Item);
        Use();
        Test->TestTrue(TEXT("Dug site stays empty"),!Busy() && Bag->Count(Run->Item)==1);
        World->GetSubsystem<UTownClockSubsystem>()->SkipTo(ETownPhase::Night);
        Test->TestTrue(TEXT("Midnight replaces claims"),Dig->Snapshot().Date==Saved.Date+1 && Dig->Snapshot().Taken.IsEmpty());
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
