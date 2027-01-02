#include "Town/Save/TownOrchardSave.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
#include "Core/Inventory/TownInventoryComponent.h"
#include "Editor.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/AutomationTest.h"
#include "Player/Catalog/TownFurnitureBookComponent.h"
#include "Player/Character/TownPlayerCharacter.h"
#include "Tests/AutomationEditorCommon.h"
#include "Player/Customization/TownStyleSubsystem.h"
#include "Tests/TownStyleSample.h"
#include "Tests/TownTestGround.h"
#include "Town/Decoration/TownDecorationSubsystem.h"
#include "Town/Environment/TownIslandSubsystem.h"
#include "Town/Museum/TownMuseumSubsystem.h"

namespace TownSaveTest
{
bool Mentions(const TArray<uint8>& Bytes,const ANSICHAR* Word)
{
    const int32 Length=FCStringAnsi::Strlen(Word);
    for (int32 I=0;I+Length<=Bytes.Num();++I)
        if (!FMemory::Memcmp(&Bytes[I],Word,Length)) return true;
    return false;
}

UTownOrchardSave* Read(const TArray<uint8>& Bytes)
{
    return Cast<UTownOrchardSave>(UGameplayStatics::LoadGameFromMemory(Bytes));
}

// Something other than the default in every field.
UTownOrchardSave* Filled()
{
    auto* Save=NewObject<UTownOrchardSave>();
    auto& Island=Save->Island;
    Island.Drops.Add({TownItems::Apple,FVector(1,2,3),TEXT("Miso")});
    Island.FruitTimers.Add(TEXT("Square"),41.f);
    Island.Layout.Furniture.Add({TownItems::Chair,{57,50},1});
    Island.Layout.Paths.Add({58,50},ETownPath::Stone);
    Island.Layout.Rooms.Add(TEXT("Player"),{FIntPoint(6,6),{{TownItems::Table,{1,1},0}}});
    Island.Clock=54321.;
    Island.FirstDate=FDateTime(2027,3,4);
    Island.SavedUtc=FDateTime(2027,3,9,8,7,6);
    Island.IslandSeed=2027;
    Island.Shop.Seed=77;
    Island.Shop.Day=4;
    Island.Forage=15;
    Island.Cafe.Used=3;
    Island.CafeEmployee=TEXT("Bomi");
    Island.CafeTill=170;
    Island.Business.Trade=TEXT("Bakery");
    Island.Staff.AddDefaulted();
    Island.Ledger.Till=90;
    Island.Shelf.Used=2;
    Island.Loan=1234;
    Island.Museum={TownItems::Koi};
    Island.Plants.Add({{60,50},TEXT("Rose"),5});
    Island.Buried.Date=6;
    Island.Net.Date=7;
    auto& Person=Save->Personal;
    Person.Bag.Init({},UTownInventoryComponent::Capacity);
    Person.Bag[0]={TownItems::Rod,1};
    Person.bRodEquipped=true;
    Person.Storage.Add({TownItems::Bed,2});
    Person.Coins=717;
    Person.Recipes={TownItems::Table};
    auto& Friend=Person.Friends.AddDefaulted_GetRef();
    Friend.Resident=TEXT("Miso");
    Friend.Points=61;
    Person.Work.Neat=5;
    Person.StarterReceived={TownItems::Chair};
    Person.DiscoveredFurniture={TownItems::Chair,TownItems::Table};
    Person.DiscoveredFinds={TownItems::Koi};
    Person.Visitor=FGuid(1,2,3,4);
    Person.Name=TEXT("토리");
    Person.Style.Hair=TEXT("Hair.Test");
    Person.Clothes.Add({{TEXT("Hat.Test"),TEXT("HatColor.Test")},90});
    return Save;
}

template<typename Record>
int32 Differences(const Record& A,const Record& B)
{
    int32 Count=0;
    for (TFieldIterator<FProperty> It(Record::StaticStruct());It;++It)
        if (It->GetFName()!=TEXT("Version") && !It->Identical_InContainer(&A,&B)) ++Count;
    return Count;
}

template<typename Record>
int32 Fields()
{
    int32 Count=0;
    for (TFieldIterator<FProperty> It(Record::StaticStruct());It;++It) Count+=It->GetFName()!=TEXT("Version");
    return Count;
}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTownSaveFormatTest,"SubProject.Save.Format",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FTownSaveFormatTest::RunTest(const FString& Parameters)
{
    using namespace TownSaveTest;
    const auto* Full=Filled();
    TestEqual(TEXT("The sample fills every island field"),Differences(Full->Island,FTownIslandRecord()),Fields<FTownIslandRecord>());
    TestEqual(TEXT("The sample fills every personal field"),Differences(Full->Personal,FTownPersonalRecord()),Fields<FTownPersonalRecord>());
    for (int32 Number=1;Number<=UTownOrchardSave::CurrentVersion;++Number)
    {
        auto* Save=Filled();
        Save->SetVersion(Number);
        TArray<uint8> Bytes;
        UGameplayStatics::SaveGameToMemory(Save,Bytes);
        const auto* Back=Read(Bytes);
        if (!TestNotNull(TEXT("Opens"),Back)) return false;
        const FString Name=FString::Printf(TEXT("Version %d"),Number);
        TestEqual(Name+TEXT(" is laid out as it was"),Mentions(Bytes,"TownIslandRecord"),Number>=13);
        TestTrue(Name+TEXT(" keeps its number"),Back->Version==Number && Back->Island.Version==Number && Back->Personal.Version==Number);
        TestEqual(Name+TEXT(" island"),Differences(Back->Island,Full->Island),0);
        // Files from before visits have no number to be told apart by. One is made up later.
        auto Person=Full->Personal;
        if (Number<13) { Person.Visitor.Invalidate(); Person.Name.Reset(); Person.Style={}; Person.Clothes.Reset(); }
        TestEqual(Name+TEXT(" person"),Differences(Back->Personal,Person),0);
        TestEqual(Name+TEXT(" writing changes nothing"),Differences(Save->Island,Full->Island)+Differences(Save->Personal,Full->Personal),0);
    }
    // An old file leaves out what equals the default of its day.
    auto* Empty=NewObject<UTownOrchardSave>();
    Empty->SetVersion(1);
    TArray<uint8> Bytes;
    UGameplayStatics::SaveGameToMemory(Empty,Bytes);
    const auto* Back=Read(Bytes);
    TestTrue(TEXT("Defaults survive the move"),Back && !Differences(Back->Island,FTownIslandRecord()) && !Differences(Back->Personal,FTownPersonalRecord()));

    if (!FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()).Contains(TEXT("/Saved/DecorQA/")))
    {
        AddError(TEXT("Run through Tools/Dev/test.ps1. This test never touches the player's own folder."));
        return false;
    }
    const FString Name=TEXT("Test_")+FGuid::NewGuid().ToString();
    FTownSaveSlot File;
    File.Open(Name);
    TestTrue(TEXT("Nothing to copy"),!File.Exists() && !File.Preserve(7));
    UGameplayStatics::SaveDataToSlot(Bytes,Name,0);
    TArray<uint8> Copy;
    TestTrue(TEXT("Copied as it is"),File.Preserve(7) && UGameplayStatics::LoadDataFromSlot(Copy,Name+TEXT("_v7"),0) && Copy==Bytes);
    TestTrue(TEXT("Copied once"),File.Preserve(7) && !UGameplayStatics::DoesSaveGameExist(Name+TEXT("_v7_2"),0));
    TArray<uint8> Other=Bytes;
    Other.Add(0);
    UGameplayStatics::SaveDataToSlot(Other,Name,0);
    TestTrue(TEXT("A second original gets its own copy"),File.Preserve(7) && UGameplayStatics::LoadDataFromSlot(Copy,Name+TEXT("_v7_2"),0) && Copy==Other &&
        UGameplayStatics::LoadDataFromSlot(Copy,Name+TEXT("_v7"),0) && Copy==Bytes);
    return true;
}

namespace TownSaveTest
{
struct FDisk
{
    FString Slot=TEXT("Test_")+FGuid::NewGuid().ToString();
    TArray<uint8> Original;
    FTownStyle Given;
    double Deadline=0;

    TArray<uint8> Load(const FString& Name) const
    {
        TArray<uint8> Bytes;
        UGameplayStatics::LoadDataFromSlot(Bytes,Name,0);
        return Bytes;
    }
};

using FCheck=TFunction<bool(UWorld*,ATownPlayerCharacter*)>;
}

// Waits for the village, then runs one check in it.
DEFINE_LATENT_AUTOMATION_COMMAND_THREE_PARAMETER(FTownSaveVisit,FAutomationTestBase*,Test,double,Started,TownSaveTest::FCheck,Check);
bool FTownSaveVisit::Update()
{
    if (Started<=0) Started=FPlatformTime::Seconds();
    UWorld* World=GEditor->PlayWorld;
    auto* PC=World ? World->GetFirstPlayerController() : nullptr;
    auto* Player=PC ? PC->GetPawn<ATownPlayerCharacter>() : nullptr;
    if (!Player || !World->HasBegunPlay() || World->GetTimeSeconds()<.6)
    {
        if (FPlatformTime::Seconds()-Started<60) return false;
        Test->AddError(TEXT("The village did not open"));
        return true;
    }
    return Check(World,Player);
}

DEFINE_LATENT_AUTOMATION_COMMAND_ONE_PARAMETER(FTownSaveStep,TFunction<void()>,Step);
bool FTownSaveStep::Update()
{
    if (GEditor->PlayWorld) return false;
    Step();
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTownSaveSplitTest,"SubProject.Save.SplitPIE",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FTownSaveSplitTest::RunTest(const FString& Parameters)
{
    FAutomationEditorCommonUtils::LoadMap(FPaths::ProjectContentDir()/TEXT("SubProject/Town/Orchard/L_Orchard.umap"));
    ADD_LATENT_AUTOMATION_COMMAND(FStartPIECommand(false));
    ADD_LATENT_AUTOMATION_COMMAND(FTownSaveVisit(this,0.,[this](UWorld* World,ATownPlayerCharacter* Player)
    {
        ClearMaterials(World);
        auto* Saves=World->GetSubsystem<UTownOrchardSaveSubsystem>();
        auto* Layout=World->GetSubsystem<UTownDecorationSubsystem>();
        auto* Museum=World->GetSubsystem<UTownMuseumSubsystem>();
        auto* Clock=World->GetSubsystem<UTownClockSubsystem>();
        auto* Bag=Player->Inventory.Get();
        // Two whole lives: a chair outside and coins, then neither.
        const FTownFurnishing Seat{TownItems::Chair,{57,50},0};
        Bag->TryAdd(TownItems::Chair,2);
        TestTrue(TEXT("Chair"),Layout->Place(Player,Bag->FindSlot(TownItems::Chair),Seat)==ETownEditResult::Ok);
        Player->Wallet->Restore(717);
        Player->Loan->Restore(900);
        Museum->Restore({TownItems::Koi});
        auto* First=Saves->Capture(Player);
        TestTrue(TEXT("Take it back"),Layout->Take(Player,Seat.Cell)==ETownEditResult::Ok);
        Player->Wallet->Restore(3);
        Player->Loan->Restore(400);
        Museum->Restore({TownItems::Shell});
        Clock->SkipTo(ETownPhase::Night);
        auto* Second=Saves->Capture(Player);
        const double Now=Clock->Elapsed();

        TestTrue(TEXT("Only the person"),Saves->RestorePersonal(Player,First));
        TestTrue(TEXT("Person came back"),Player->Wallet->Balance()==717 && Bag->Count(TownItems::Chair)==1);
        TestTrue(TEXT("The island did not move"),Layout->At(Seat.Cell).Item.IsNone() && Player->Loan->Owed()==400 && Museum->Has(TownItems::Shell) &&
            !Museum->Has(TownItems::Koi) && FMath::IsNearlyEqual(Clock->Elapsed(),Now,.5));
        TestTrue(TEXT("Only the island"),Saves->Restore(Player,Second) && Saves->RestoreIsland(Player,First));
        TestTrue(TEXT("The island came back"),Layout->At(Seat.Cell)==Seat && Player->Loan->Owed()==900 && Museum->Has(TownItems::Koi) && Clock->Elapsed()<Now);
        TestTrue(TEXT("The person did not change"),Player->Wallet->Balance()==3 && Bag->Count(TownItems::Chair)==2);

        // A bad half never lets the good half through.
        TestTrue(TEXT("Back to the first"),Saves->Restore(Player,First));
        Second->Personal.Coins=-1;
        TestTrue(TEXT("Bad person"),!Saves->Restore(Player,Second) && !Saves->RestorePersonal(Player,Second) && Layout->At(Seat.Cell)==Seat);
        Second->Personal.Coins=3;
        Second->Island.CafeTill=-1;
        TestTrue(TEXT("Bad island"),!Saves->Restore(Player,Second) && !Saves->RestoreIsland(Player,Second) && Player->Wallet->Balance()==717);
        TestTrue(TEXT("The good half still opens alone"),Saves->RestorePersonal(Player,Second) && Player->Wallet->Balance()==3);
        Second->Island.CafeTill=0;
        for (const int32 Number : {0,-1,UTownOrchardSave::CurrentVersion+1})
        {
            Second->SetVersion(Number);
            TestFalse(TEXT("Unknown version"),Saves->Restore(Player,Second) || Saves->RestorePersonal(Player,Second) || Saves->RestoreIsland(Player,Second));
        }
        Second->SetVersion(UTownOrchardSave::CurrentVersion);
        Second->Island.Version=0;
        TestFalse(TEXT("An island without a number is damage, not a new player"),Saves->RestorePersonal(Player,Second));
        Second->Island={};
        TestTrue(TEXT("A person without an island"),!Saves->Restore(Player,Second) && Saves->RestorePersonal(Player,Second));
        // The island may be older than the person after a visit. Its own rules still apply.
        First->Island.Version=7;
        First->Island.Plants.Reset();
        TestTrue(TEXT("Old island, current person"),Saves->Restore(Player,First) && Layout->At(Seat.Cell)==Seat && Player->Wallet->Balance()==717);
        return true;
    }));
    ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTownSaveDiskTest,"SubProject.Save.DiskPIE",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FTownSaveDiskTest::RunTest(const FString& Parameters)
{
    using namespace TownSaveTest;
    if (!FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()).Contains(TEXT("/Saved/DecorQA/")))
    {
        AddError(TEXT("Run through Tools/Dev/test.ps1. This test never touches the player's own folder."));
        return false;
    }
    FAutomationEditorCommonUtils::LoadMap(FPaths::ProjectContentDir()/TEXT("SubProject/Town/Orchard/L_Orchard.umap"));
    const auto Disk=MakeShared<FDisk>();
    // An old file, written in its own layout.
    ADD_LATENT_AUTOMATION_COMMAND(FStartPIECommand(false));
    ADD_LATENT_AUTOMATION_COMMAND(FTownSaveVisit(this,0.,[this,Disk](UWorld* World,ATownPlayerCharacter* Player)
    {
        Player->Inventory->TryAdd(TownItems::Lamp,3);
        Player->Wallet->Restore(717);
        auto* Old=World->GetSubsystem<UTownOrchardSaveSubsystem>()->Capture(Player);
        Old->Island.IslandSeed=2027;
        Old->Island.Drops.Reset();
        Old->SetVersion(12);
        UGameplayStatics::SaveGameToMemory(Old,Disk->Original);
        UGameplayStatics::SaveDataToSlot(Disk->Original,Disk->Slot,0);
        UTownOrchardSaveSubsystem::TestSlot=Disk->Slot;
        return true;
    }));
    ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
    // Plenty of clothes to choose from.
    ADD_LATENT_AUTOMATION_COMMAND(FTownSaveStep([]{ TownStyles::TestOptions()=TownStyleTest::Crowd(); }));
    ADD_LATENT_AUTOMATION_COMMAND(FStartPIECommand(false));
    ADD_LATENT_AUTOMATION_COMMAND(FTownSaveVisit(this,0.,[this,Disk](UWorld* World,ATownPlayerCharacter* Player)
    {
        TestTrue(TEXT("The old file opened"),Player->Wallet->Balance()==717 && Player->Inventory->Count(TownItems::Lamp)==3 &&
            World->GetSubsystem<UTownIslandSubsystem>()->Seed()==2027);
        TestTrue(TEXT("The original was kept"),!Disk->Original.IsEmpty() && Disk->Load(Disk->Slot+TEXT("_v12"))==Disk->Original);
        const auto* Now=Read(Disk->Load(Disk->Slot));
        TestTrue(TEXT("Nobody is dressed anew on an island from before"),UTownStyleSubsystem::Chosen(Player).IsPlain() && Now && Now->Personal.Style.IsPlain());
        TestTrue(TEXT("Written in the new layout"),Now && Now->Version==UTownOrchardSave::CurrentVersion && Now->Personal.Coins==717 && Now->Island.IslandSeed==2027);
        Player->Wallet->Restore(800);
        return true;
    }));
    ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
    ADD_LATENT_AUTOMATION_COMMAND(FTownSaveStep([this,Disk]
    {
        const auto* Now=Read(Disk->Load(Disk->Slot));
        TestTrue(TEXT("Leaving writes the last change"),Now && Now->Personal.Coins==800);
        TestTrue(TEXT("No second copy"),!UGameplayStatics::DoesSaveGameExist(Disk->Slot+TEXT("_v12_2"),0) && !UGameplayStatics::DoesSaveGameExist(Disk->Slot+TEXT("_v13"),0));
        // Readable, but with a wallet nobody can have.
        auto* Bad=Read(Disk->Load(Disk->Slot));
        if (!Bad) return;
        Bad->Personal.Coins=-5;
        Disk->Original.Reset();
        UGameplayStatics::SaveGameToMemory(Bad,Disk->Original);
        UGameplayStatics::SaveDataToSlot(Disk->Original,Disk->Slot,0);
    }));
    ADD_LATENT_AUTOMATION_COMMAND(FStartPIECommand(false));
    ADD_LATENT_AUTOMATION_COMMAND(FTownSaveVisit(this,0.,[](UWorld*,ATownPlayerCharacter* Player)
    {
        Player->Wallet->Restore(99);
        return true;
    }));
    ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
    ADD_LATENT_AUTOMATION_COMMAND(FTownSaveStep([this,Disk]
    {
        TestTrue(TEXT("A refused file is never overwritten"),Disk->Load(Disk->Slot)==Disk->Original);
        // Somebody who has only visited others so far.
        auto* Visitor=NewObject<UTownOrchardSave>();
        Visitor->SetVersion(UTownOrchardSave::CurrentVersion);
        Visitor->Island={};
        Visitor->Personal.Bag.Init({},UTownInventoryComponent::Capacity);
        Visitor->Personal.Bag[0]={TownItems::Rod,1};
        Visitor->Personal.Coins=321;
        UGameplayStatics::SaveGameToSlot(Visitor,Disk->Slot,0);
    }));
    ADD_LATENT_AUTOMATION_COMMAND(FStartPIECommand(false));
    ADD_LATENT_AUTOMATION_COMMAND(FTownSaveVisit(this,0.,[this,Disk](UWorld* World,ATownPlayerCharacter* Player)
    {
        const auto* Now=Read(Disk->Load(Disk->Slot));
        TestTrue(TEXT("The first day at home finds a new island and keeps the person"),Player->Wallet->Balance()==321 && Now &&
            Now->Island.IsFounded() && Now->Personal.Coins==321 && Now->Island.IslandSeed==World->GetSubsystem<UTownIslandSubsystem>()->Seed());
        // In clothes by chance, before any question. Nothing else was decided for them.
        const auto Given=UTownStyleSubsystem::Chosen(Player);
        bool bPerson=false;
        for (int32 I=0;I<int32(ETownStyleKind::Count);++I) bPerson|=!TownStyles::IsClothes(ETownStyleKind(I)) && !Given.At(ETownStyleKind(I)).IsNone();
        TestTrue(TEXT("Dressed for the new island"),!Given.IsPlain() && !bPerson && Now && Now->Personal.Style==Given);
        Disk->Given=Given;
        return true;
    }));
    ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
    ADD_LATENT_AUTOMATION_COMMAND(FTownSaveStep([]{}));
    ADD_LATENT_AUTOMATION_COMMAND(FStartPIECommand(false));
    ADD_LATENT_AUTOMATION_COMMAND(FTownSaveVisit(this,0.,[this,Disk](UWorld*,ATownPlayerCharacter* Player)
    {
        const auto* Now=Read(Disk->Load(Disk->Slot));
        TestTrue(TEXT("The same clothes the next time"),UTownStyleSubsystem::Chosen(Player)==Disk->Given && Now && Now->Personal.Style==Disk->Given);
        return true;
    }));
    ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
    ADD_LATENT_AUTOMATION_COMMAND(FTownSaveStep([]{ UTownOrchardSaveSubsystem::TestSlot.Reset(); TownStyles::TestOptions().Empty(); }));
    return true;
}
#endif
