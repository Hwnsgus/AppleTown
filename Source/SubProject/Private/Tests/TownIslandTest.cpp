#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
#include "Core/Interaction/TownInteractionPoint.h"
#include "Core/Interaction/TownInteractionSubsystem.h"
#include "Editor.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerStart.h"
#include "Misc/AutomationTest.h"
#include "NPC/Service/TownServiceNPC.h"
#include "Object/Building/TownCafe.h"
#include "Object/Building/TownDoor.h"
#include "Object/Building/TownStall.h"
#include "Object/Collectible/TownAppleTree.h"
#include "Object/Collectible/TownPond.h"
#include "Object/Landscape/TownRiver.h"
#include "Player/Character/TownPlayerCharacter.h"
#include "Player/Input/TownController.h"
#include "Tests/AutomationEditorCommon.h"
#include "Town/Decoration/TownDecorationSubsystem.h"
#include "Town/Environment/TownGrid.h"
#include "Town/Environment/TownIslandSubsystem.h"
#include "Town/Environment/TownWalkMap.h"
#include "Town/Save/TownOrchardSave.h"

namespace TownIslandTest
{
const FTownIslandPlan::FLand Land{{120,96},{80,64},4};

// The same mixture as the level, without opening it.
TArray<FTownSite> Village()
{
    using E=ETownSite;
    TArray<FTownSite> All={{"Player",E::Public,{5,4}},{"Business",E::Public,{6,4}},{"Museum",E::Public,{6,4}},
        {"Boutique",E::Public,{6,4}},{"Office",E::Public,{6,4}},{"Stall",E::Public,{3,2}},{"Cafe",E::Public,{5,3}},
        {"Miso",E::Home,{4,4}},{"Nari",E::Home,{5,4}},{"Toto",E::Home,{5,4}},{"Bomi",E::Home,{4,4}},{"Lumi",E::Home,{4,4}},
        {"Pond",E::Pond,{5,5}}};
    for (int32 I=0;I<15;++I) All.Add({FName(*FString::Printf(TEXT("Fruit%02d"),I)),E::Fruit,{1,1}});
    for (int32 I=0;I<61;++I) All.Add({FName(*FString::Printf(TEXT("Wild%02d"),I)),E::Tree,{1,1}});
    return All;
}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTownIslandPlanTest,"SubProject.Island.Plan",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FTownIslandPlanTest::RunTest(const FString& Parameters)
{
    const auto All=TownIslandTest::Village();
    int32 Failed=0,Overlaps=0,Wet=0,East=0;
    TSet<uint32> Different;
    constexpr int32 Count=1500;
    for (int32 I=1;I<=Count;++I)
    {
        // Small numbers and numbers from the whole range.
        const int32 Seed=I%2 ? I : int32((uint32(I)*2654435761u)&MAX_int32);
        FTownIslandPlan Plan;
        if (!Plan.Make(Seed,TownIslandTest::Land,All)) { ++Failed; continue; }
        Different.Add(Plan.Fingerprint());
        East+=Plan.River.bEastward;
        TSet<FIntPoint> Used;
        for (const auto& Site : All)
            for (int32 X=0;X<Site.Size.X;++X)
                for (int32 Y=0;Y<Site.Size.Y;++Y)
                {
                    bool bTaken=false;
                    const auto Cell=Plan.Sites[Site.Id]+FIntPoint(X,Y);
                    Used.Add(Cell,&bTaken);
                    Overlaps+=bTaken;
                    Wet+=Plan.River.IsWet(Cell) || Plan.River.IsBridge(Cell) || Plan.River.IsBridgeEnd(Cell);
                }
    }
    TestEqual(TEXT("Every seed gives an island"),Failed,0);
    TestEqual(TEXT("Nothing stands in something else"),Overlaps,0);
    TestEqual(TEXT("Nothing stands in the river or before a bridge"),Wet,0);
    TestTrue(TEXT("Islands differ"),Different.Num()>Count-3);
    TestTrue(TEXT("Rivers run both ways"),East>Count/3 && East<Count*2/3);

    FTownIslandPlan A,B;
    auto Shuffled=All;
    Algo::Reverse(Shuffled);
    TestTrue(TEXT("The order of the level does not matter"),A.Make(77,TownIslandTest::Land,All) &&
        B.Make(77,TownIslandTest::Land,Shuffled) && A.Fingerprint()==B.Fingerprint());
    // People already live on these islands. A different number here means their houses would move under their furniture.
    const TPair<int32,uint32> Known[]={{1,195492851u},{2027,78477567u},{123456789,2526417594u}};
    for (const auto& Pair : Known)
    {
        FTownIslandPlan Plan;
        Plan.Make(Pair.Key,TownIslandTest::Land,All);
        TestEqual(FString::Printf(TEXT("Island %d is still the same, print %u"),Pair.Key,Plan.Fingerprint()),Plan.Fingerprint(),Pair.Value);
    }
    FTownIslandPlan Full;
    TestFalse(TEXT("An island too small for the village is refused"),Full.Make(5,{{40,40},{24,24},4},All));
    TestTrue(TEXT("And leaves nothing behind"),Full.Sites.IsEmpty() && Full.River.IsEmpty());
    return true;
}

namespace TownIslandTest
{
struct FTrip
{
    double Deadline=FPlatformTime::Seconds()+150.;
    double Next=.4;
    int32 Phase=0;
    int32 Index=0;
    TMap<TWeakObjectPtr<AActor>,FTransform> Map;
    TStrongObjectPtr<UTownOrchardSave> Old,New;
    FTownFurnishing Chair;
    FVector Near,Far;
};
constexpr int32 Seeds[]={1,7,2027,99991,123456789};
}

DEFINE_LATENT_AUTOMATION_COMMAND_TWO_PARAMETER(FTownIslandTrip,FAutomationTestBase*,Test,TSharedPtr<TownIslandTest::FTrip>,Trip);

bool FTownIslandTrip::Update()
{
    if (FPlatformTime::Seconds()>Trip->Deadline) { Test->AddError(FString::Printf(TEXT("Island timed out in phase %d"),Trip->Phase)); return true; }
    UWorld* World=GEditor->PlayWorld;
    if (!World || !World->HasBegunPlay() || World->GetTimeSeconds()<Trip->Next) return false;
    auto* PC=Cast<ATownController>(World->GetFirstPlayerController());
    auto* User=PC ? PC->GetPawn<ATownPlayerCharacter>() : nullptr;
    if (!Test->TestNotNull(TEXT("Player"),User)) return true;
    auto* Island=World->GetSubsystem<UTownIslandSubsystem>();
    auto* Layout=World->GetSubsystem<UTownDecorationSubsystem>();
    auto* Saves=World->GetSubsystem<UTownOrchardSaveSubsystem>();
    auto* Manager=World->GetSubsystem<UTownInteractionSubsystem>();
    const auto* Grid=Layout->IslandGrid();
    const auto Stand=[&](FVector At){ At.Z=92; User->SetActorLocation(At,false,nullptr,ETeleportType::TeleportPhysics); };
    const auto Wait=[&](float Seconds){ Trip->Next=World->GetTimeSeconds()+Seconds; ++Trip->Phase; return false; };
    const auto Rivers=[&]{ int32 N=0; for (TActorIterator<ATownRiver> It(World);It;++It) ++N; return N; };
    const auto AsPlaced=[&]
    {
        for (const auto& Pair : Trip->Map)
            if (!Pair.Key.IsValid() || !Pair.Key->GetActorTransform().Equals(Pair.Value,.05)) return false;
        return true;
    };
    switch (Trip->Phase)
    {
    case 0:
    {
        for (TActorIterator<AActor> It(World);It;++It)
            if (It->IsA<ATownScenery>() || It->IsA<ATownProp>() || It->IsA<APlayerStart>()) Trip->Map.Add(*It,It->GetActorTransform());
        const auto Wanted=Island->Wanted();
        const auto Has=[&](FName Id,FIntPoint Size){ return Wanted.ContainsByPredicate([&](const FTownSite& S){ return S.Id==Id && S.Size==Size; }); };
        Test->TestTrue(TEXT("Five homes, the player's home and every facility"),Has("Miso",{4,4}) && Has("Nari",{5,4}) && Has("Toto",{5,4}) &&
            Has("Bomi",{4,4}) && Has("Lumi",{4,4}) && Has("Player",{5,4}) && Has("Business",{6,4}) && Has("Museum",{6,4}) &&
            Has("Boutique",{6,4}) && Has("Office",{6,4}) && Has("Stall",{3,2}) && Has("Cafe",{5,3}) && Has("Pond",{5,5}));
        TSet<FName> Names;
        for (const auto& Site : Wanted) Names.Add(Site.Id);
        Test->TestEqual(TEXT("Every name is used once"),Names.Num(),Wanted.Num());
        Test->TestTrue(TEXT("The hand-made island has no seed and no river"),Island->Seed()==0 && Rivers()==0);
        Trip->Old=TStrongObjectPtr<UTownOrchardSave>(Saves->Capture(User));
        Test->TestFalse(TEXT("Negative seed"),Island->Restore(-4));
        return Wait(.1f);
    }
    case 1:
    {
        const int32 Seed=TownIslandTest::Seeds[Trip->Index];
        if (!Test->TestTrue(TEXT("New island"),Island->Restore(Seed) && Island->Seed()==Seed && Rivers()==1)) return true;
        return Wait(.15f);
    }
    case 2:
    {
        const FString Name=FString::Printf(TEXT("Seed %d: "),TownIslandTest::Seeds[Trip->Index]);
        FTownWalkMap Map;
        Map.Build(*World,*Grid,*Layout);
        TActorIterator<APlayerStart> Start(World);
        const FVector Home=Start->GetActorLocation();
        Test->TestTrue(Name+TEXT("the player arrives in the square"),FVector::Dist2D(User->GetActorLocation(),Home)<60 && Map.IsOpen(Map.CellAt(Home)));
        TArray<FVector> Route;
        const auto Reaches=[&](const FVector& Spot){ return Map.Find(Home,Map.CellAt(Spot),Route); };
        int32 Doors=0;
        for (TActorIterator<ATownDoor> It(World);It;++It)
        {
            if (It->bExit) continue;
            ++Doors;
            Test->TestTrue(Name+It->Address.ToString()+TEXT(" can be reached"),Reaches(It->Landing()));
            Stand(It->Landing());
            const auto* Point=Manager->FindNearest(User);
            Test->TestTrue(Name+It->Address.ToString()+TEXT(" can be entered"),Point==It->Point);
        }
        Test->TestEqual(Name+TEXT("doors"),Doors,10);
        for (TActorIterator<ATownCafe> It(World);It;++It)
            for (int32 I=0;I<ATownCafe::Seats;++I) Test->TestTrue(Name+TEXT("cafe"),Reaches(It->CustomerSpot(I)));
        for (TActorIterator<ATownStall> It(World);It;++It) Test->TestTrue(Name+TEXT("stall"),Reaches(It->Landing()));
        for (TActorIterator<ATownServiceNPC> It(World);It;++It)
            if (It->GetLevel()==World->PersistentLevel) Test->TestTrue(Name+TEXT("manager"),Reaches(It->GetActorLocation()+It->GetActorForwardVector()*100));
        for (TActorIterator<ATownAppleTree> It(World);It;++It) Test->TestTrue(Name+TEXT("fruit tree"),Reaches(It->GetActorLocation()-FVector(100,0,0)));
        for (TActorIterator<ATownPond> It(World);It;++It) Test->TestTrue(Name+TEXT("pond"),Reaches(It->GetActorLocation()-FVector(300,0,0)));

        // Both banks, fishing from them, and nothing to build on the water.
        const auto& River=Island->Plan().River;
        int32 Missing=0,Shut=0,Built=0,Leaks=0;
        for (int32 Along=0;Along<(River.Line.Num()-1)*FTownRiverCourse::Reach;++Along)
        {
            double Slope;
            const int32 Middle=FMath::RoundToInt32(River.Middle(Along+.5,Slope));
            const auto Cell=[&](int32 Across){ return River.bEastward ? FIntPoint(River.Start+Along,Across) : FIntPoint(Across,River.Start+Along); };
            const bool bBridge=River.IsBridge(Cell(Middle));
            Leaks+=Map.IsOpen(Cell(Middle))!=bBridge;
            if (Grid->IsInEditableBounds(Cell(Middle),{1,1}))
                Built+=Layout->CanPlace({TownItems::Chair,Cell(Middle),0})==ETownEditResult::Ok || Layout->CanPaint(Cell(Middle),ETownPath::Stone)==ETownEditResult::Ok;
            for (const int32 Side : {-1,1})
            {
                int32 Bank=Middle;
                while (River.IsWet(Cell(Bank))) Bank+=Side;
                Shut+=!Reaches(Grid->CellCenter(Cell(Bank)));
                Stand(Grid->CellCenter(Cell(Bank)));
                const auto* Point=Manager->FindNearest(User);
                // Something closer, like a fruit tree, may answer first.
                Missing+=!bBridge && !Point && !Manager->NeedsRodHint(User);
            }
        }
        Test->TestEqual(Name+TEXT("only bridges cross the water"),Leaks,0);
        Test->TestEqual(Name+TEXT("both banks can be reached"),Shut,0);
        Test->TestEqual(Name+TEXT("the river can be fished everywhere"),Missing,0);
        Test->TestEqual(Name+TEXT("nobody builds on water"),Built,0);
        if (++Trip->Index<UE_ARRAY_COUNT(TownIslandTest::Seeds)) { --Trip->Phase; return false; }
        return Wait(.1f);
    }
    case 3:
    {
        // A chair beside the square, saved with this island.
        const auto Square=Island->Plan().Square;
        Trip->Chair={TownItems::Chair,Square+FIntPoint(3,2),0};
        Trip->New=TStrongObjectPtr<UTownOrchardSave>(Saves->Capture(User));
        Trip->New->Island.Layout.Furniture.Add(Trip->Chair);
        const uint32 Print=Island->Plan().Fingerprint();
        Test->TestTrue(TEXT("An older island opens where it was"),Saves->Restore(User,Trip->Old.Get()) && Island->Seed()==0 && Rivers()==0 && AsPlaced());
        auto* Before=DuplicateObject<UTownOrchardSave>(Trip->Old.Get(),GetTransientPackage());
        Before->SetVersion(10);
        Test->TestTrue(TEXT("Version 10 has no seed"),Saves->Restore(User,Before) && Island->Seed()==0 && AsPlaced());
        Test->TestTrue(TEXT("The seeded island comes back"),Saves->Restore(User,Trip->New.Get()) && Island->Seed()==TownIslandTest::Seeds[4] &&
            Island->Plan().Fingerprint()==Print && Layout->IslandPiece(Trip->Chair.Cell).Item==TownItems::Chair);
        // A broken save must leave the island it found.
        auto* Broken=DuplicateObject<UTownOrchardSave>(Trip->Old.Get(),GetTransientPackage());
        Broken->Island.CafeTill=-5;
        Test->TestTrue(TEXT("A refused save moves nothing"),!Saves->Restore(User,Broken) && Island->Seed()==TownIslandTest::Seeds[4] &&
            Island->Plan().Fingerprint()==Print && Rivers()==1 && Layout->IslandPiece(Trip->Chair.Cell).Item==TownItems::Chair);
        Broken=DuplicateObject<UTownOrchardSave>(Trip->New.Get(),GetTransientPackage());
        Broken->Island.IslandSeed=-1;
        Test->TestFalse(TEXT("Broken seed"),Saves->Restore(User,Broken));
        return Wait(.1f);
    }
    case 4:
    {
        const auto& River=Island->Plan().River;
        const int32 Along=River.Bridges[0]*FTownRiverCourse::Reach+4,Across=River.Line[River.Bridges[0]];
        const auto Cell=[&](int32 Away){ return River.bEastward ? FIntPoint(River.Start+Along,Across+Away) : FIntPoint(Across+Away,River.Start+Along); };
        Trip->Near=Grid->CellCenter(Cell(-5));
        Trip->Far=Grid->CellCenter(Cell(4));
        Stand(Trip->Near);
        return Wait(.2f);
    }
    case 5:
        // On foot, step up and over the deck.
        if (FVector::Dist2D(User->GetActorLocation(),Trip->Far)>40)
        {
            User->AddMovementInput((Trip->Far-User->GetActorLocation()).GetSafeNormal2D());
            return false;
        }
        Test->TestTrue(TEXT("Walked over the bridge and back on the ground"),User->GetActorLocation().Z<105);
        return true;
    default: return true;
    }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTownIslandSeedTest,"SubProject.Island.SeedPIE",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FTownIslandSeedTest::RunTest(const FString& Parameters)
{
    FAutomationEditorCommonUtils::LoadMap(FPaths::ProjectContentDir()/TEXT("SubProject/Town/Orchard/L_Orchard.umap"));
    ADD_LATENT_AUTOMATION_COMMAND(FStartPIECommand(false));
    ADD_LATENT_AUTOMATION_COMMAND(FTownIslandTrip(this,MakeShared<TownIslandTest::FTrip>()));
    ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
    return true;
}
#endif
