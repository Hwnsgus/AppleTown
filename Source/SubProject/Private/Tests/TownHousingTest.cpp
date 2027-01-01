#include "Town/Housing/TownRoomSubsystem.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
#include "AbilitySystemComponent.h"
#include "Camera/CameraActor.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/GAS/TownInteractAbility.h"
#include "Core/Interaction/TownInteractionPoint.h"
#include "Core/Interaction/TownInteractionSubsystem.h"
#include "Core/Inventory/TownInventoryComponent.h"
#include "Editor.h"
#include "Engine/LevelStreaming.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/AutomationTest.h"
#include "NPC/Character/TownNPCCharacter.h"
#include "Object/Building/TownDoor.h"
#include "Object/Furniture/TownFurniture.h"
#include "Player/Decoration/TownDecorator.h"
#include "Object/Collectible/TownPickup.h"
#include "Player/Character/TownPlayerCharacter.h"
#include "Player/Input/TownController.h"
#include "Tests/AutomationEditorCommon.h"
#include "Town/Environment/TownGrid.h"
#include "Town/Decoration/TownDecorationSubsystem.h"
#include "Town/Harvest/TownHarvestSubsystem.h"
#include "NPC/TownNeighborSubsystem.h"
#include "Town/Save/TownOrchardSave.h"

namespace TownHousingTest
{
void OpenIsland()
{
    FAutomationEditorCommonUtils::LoadMap(FPaths::ProjectContentDir()/TEXT("SubProject/Town/Orchard/L_Orchard.umap"));
}

struct FVisit
{
    const TArray<FName> Addresses{TEXT("Player"),TEXT("Miso"),TEXT("Nari"),TEXT("Toto"),TEXT("Bomi"),
        TEXT("Lumi"),TEXT("Business"),TEXT("Miso"),TEXT("Nari"),TEXT("Player")};
    double Deadline=FPlatformTime::Seconds()+90;
    double Next=.32;
    int32 Index=0;
    int32 Phase=0;
    TWeakObjectPtr<ATownGrid> Island;
    TWeakObjectPtr<ATownPlayerCharacter> Visitor;
    FVector Landing;
    TArray<uint8> Save;
};

ATownDoor* GetDoor(UWorld* World,FName Address,bool bExit)
{
    for (TActorIterator<ATownDoor> It(World); It; ++It)
        if (It->bExit==bExit && It->Address==Address) return *It;
    return nullptr;
}

void CheckFurniture(FAutomationTestBase& Test,FVisit& Route,ATownController& PC,ATownPlayerCharacter& Player)
{
    using E=ETownEditResult;
    auto* World=Player.GetWorld();
    auto* Housing=World->GetSubsystem<UTownRoomSubsystem>();
    auto* Layout=World->GetSubsystem<UTownDecorationSubsystem>();
    auto* Saves=World->GetSubsystem<UTownOrchardSaveSubsystem>();
    auto* Bag=Player.Inventory.Get();
    auto* Grid=Housing->CurrentGrid();
    const auto Address=Housing->CurrentAddress();
    const auto Size=Grid->Dimensions;
    const FIntPoint Corner(0,0);
    Test.TestTrue(TEXT("Stable address registered"),Housing->HasAddress(Address));
    Test.TestTrue(TEXT("Local floor is active"),Layout->IsIndoors() && Layout->ActiveGrid()==Grid &&
        Layout->IslandGrid()!=Grid && Layout->FurnitureFinish());

    const FName Items[]={TownItems::Bed,TownItems::Lamp,TownItems::Desk,TownItems::Fence,
        TownItems::Sign,TownItems::Chair,TownItems::Sofa};
    const int32 Id=Route.Addresses.IndexOfByKey(Address);
    const FTownFurnishing Expected{Items[Id],Corner,1};
    const auto Place=[&](FName Item,FIntPoint Cell)
    {
        return Layout->Place(&Player,Bag->FindSlot(Item),{Item,Cell,0});
    };
    if (Route.Index>=UE_ARRAY_COUNT(Items))
    {
        Test.TestTrue(TEXT("Re-entered address owns the original corner"),Layout->At(Corner)==Expected);
        Test.TestTrue(TEXT("Retrieve after re-entering the house"),
            Layout->Take(&Player,Corner)==E::Ok && Layout->Take(&Player,Corner)==E::Empty &&
            !Layout->Snapshot().Rooms.Contains(Address));
        return;
    }

    Test.TestTrue(TEXT("Fresh home is empty at the same coordinate"),Layout->At(Corner).Item.IsNone());
    const FIntPoint Door(Size.X/2-1,Size.Y-1);
    Test.TestTrue(TEXT("Step, landing and overhang protected"),
        Place(TownItems::Lamp,Door)==E::Reserved &&
        Place(TownItems::Bench,Door-FIntPoint(1,1))==E::Reserved &&
        Place(TownItems::Bed,{0,Size.Y-1})==E::Outside);
    if (Route.Index==0)
    {
        const auto Before=Bag->Snapshot();
        PC.ToggleBag();
        PC.ClickBag(FName(TEXT("Slot"),Bag->FindSlot(TownItems::Sofa)+1));
        PC.ClickBag(TEXT("Action"));
        Test.TestTrue(TEXT("Open indoor preview from inventory"),PC.IsDecorating() &&
            PC.Decorator()->Item()==TownItems::Sofa && !PC.bBagOpen);
        PC.ClickBag(FName(TEXT("BuildPath"),int32(ETownPath::Stone)+1));
        Test.TestTrue(TEXT("No paving buttons can leak through"),PC.Decorator()->Brush()==ETownBrush::Furnish);
        PC.Decorator()->Turn();
        PC.Decorator()->Finish();
        Test.TestTrue(TEXT("Cancel before placement costs nothing"),Before==Bag->Snapshot() &&
            Layout->Snapshot().Rooms.IsEmpty() && !Player.GetAbilitySystemComponent()->HasMatchingGameplayTag(TownTags::Decorating));
        for (const auto& Item : TownItems::Catalog())
        {
            if (!Item.IsFurniture()) continue;
            if (Bag->Count(Item.Id)<2) Test.TestTrue(TEXT("Borrow furniture"),Bag->TryAdd(Item.Id,2));
            const auto WithSpare=Bag->Snapshot();
            Test.TestTrue(Item.Id.ToString()+TEXT(" indoors in all four directions"),
                Place(Item.Id,Corner)==E::Ok && Layout->Rotate(Corner)==E::Ok &&
                Layout->Rotate(Corner)==E::Ok && Layout->Rotate(Corner)==E::Ok &&
                Layout->Take(&Player,Corner+Layout->At(Corner).Size()-FIntPoint(1,1))==E::Ok &&
                Bag->Snapshot()==WithSpare);
            Test.TestTrue(TEXT("Return borrowed furniture"),Bag->Restore(Before));
        }
        const FIntPoint Side(Size.X-1,0);
        FTownFurnishing Hover;
        Test.TestTrue(TEXT("Turn against wall rejects without moving item"),
            Place(TownItems::Bed,Side)==E::Ok && Layout->PreviewRotation(Side,Hover)==E::Outside &&
            Hover.Size()==FIntPoint(2,1) && Layout->Rotate(Side)==E::Outside &&
            Layout->At(Side).Turns==0 && Layout->Take(&Player,Side)==E::Ok);
        const FVector End=Grid->CellCenter(Side)+FVector(0,0,16);
        auto* Falling=World->GetSubsystem<UTownHarvestSubsystem>()->SpawnItem(TownItems::Apple,End+FVector(0,0,240),End);
        if (Test.TestNotNull(TEXT("Indoor drop in flight"),Falling))
        {
            Test.TestTrue(TEXT("Do not cover a landing apple indoors"),Place(TownItems::Bed,Side)==E::Pickup);
            Falling->Destroy();
        }
    }
    const int32 Count=Bag->Count(Expected.Item);
    Test.TestTrue(TEXT("One item per address, overlap rejected"),
        Place(Expected.Item,Corner)==E::Ok && Place(Expected.Item,Corner)==E::Occupied &&
        Layout->Rotate(Corner)==E::Ok && Layout->At(Corner)==Expected && Bag->Count(Expected.Item)==Count-1);
    auto* State=Saves->Capture(&Player);
    Test.TestTrue(TEXT("Snapshot includes the currently occupied home and unloaded homes"),
        State->Version==UTownOrchardSave::CurrentVersion && State->Island.Layout.Rooms.Num()==Route.Index+1 && State->Island.Layout.Furniture.Num()==1 &&
        State->Island.Layout.Rooms.FindRef(Address).Dimensions==Size &&
        State->Island.Layout.Paths.FindRef({57,50})==ETownPath::Stone);

    if (Route.Index==1)
    {
        for (TActorIterator<ATownFurniture> It(World);It;++It)
        {
            if (Layout->FromActor(*It)!=Expected) continue;
            It->Destroy();
            break;
        }
        int32 Visible=0;
        for (TActorIterator<ATownFurniture> It(World);It;++It)
            Visible+=Layout->FromActor(*It)==Expected;
        Test.TestTrue(TEXT("Resident model recreated once after external removal"),
            Visible==1 && Layout->At(Corner)==Expected && Bag->Count(Expected.Item)==Count-1);
    }
    if (Route.Index!=6) return;

    // Round trip an occupied hall, with six other rooms closed and a path outside.
    TArray<uint8> Bytes;
    Test.TestTrue(TEXT("Write all seven addresses"),UGameplayStatics::SaveGameToMemory(State,Bytes));
    auto* Read=Cast<UTownOrchardSave>(UGameplayStatics::LoadGameFromMemory(Bytes));
    if (!Test.TestTrue(TEXT("Restore twice while indoors"),Read && Layout->Take(&Player,Corner)==E::Ok &&
        Saves->Restore(&Player,Read) && Saves->Restore(&Player,Read) &&
        Layout->At(Corner)==Expected && Bag->Snapshot()==State->Personal.Bag)) return;
    const auto Invalid=[&](FName Name,FTownFurnishing Extra)
    {
        Read->Island.Layout=State->Island.Layout;
        auto& InvalidRoom=Read->Island.Layout.Rooms.FindOrAdd(Name);
        if (InvalidRoom.Dimensions==FIntPoint::ZeroValue) InvalidRoom.Dimensions=Size;
        InvalidRoom.Furniture.Add(Extra);
        Read->Personal.Bag[Bag->FindSlot(TownItems::Bed)].Quantity=1;
        return !Saves->Restore(&Player,Read) && Layout->At(Corner)==Expected &&
            Layout->Snapshot().Rooms.Num()==7 && Bag->Snapshot()==State->Personal.Bag;
    };
    Test.TestTrue(TEXT("Atomic refusal of missing addresses, overlaps and invalid furniture"),
        Invalid(TEXT("Missing"),{TownItems::Bed,{0,0},0}) &&
        Invalid(TEXT("Player"),{TownItems::Chair,{1,0},0}) &&
        Invalid(TEXT("Player"),{TownItems::Bed,{0,5},0}) &&
        Invalid(TEXT("Miso"),{TownItems::Lamp,{3,7},0}) &&
        Invalid(TEXT("Nari"),{TownItems::Chair,{1,1},4}) &&
        Invalid(TEXT("Toto"),{TownItems::Apple,{1,1},0}));
    Read->Island.Layout=State->Island.Layout;
    Read->Island.Layout.Rooms.FindChecked(TEXT("Player")).Dimensions=FIntPoint(MAX_int32,MAX_int32);
    Test.TestTrue(TEXT("Overflow in a closed floor cannot change the bag"),
        !Saves->Restore(&Player,Read) && Bag->Snapshot()==State->Personal.Bag);
}

bool HasEdges(UWorld* World, ATownGrid* Grid)
{
    const FIntPoint Size=Grid->WalkableSize();
    auto Report=[Grid](const FVector& Expected,const FHitResult& Actual)
    {
        UE_LOG(LogTemp,Display,TEXT("Grid trace at %s hit %s %s at %s"),*Expected.ToString(),
            *GetNameSafe(Actual.GetActor()),*GetNameSafe(Actual.GetComponent()),*Actual.ImpactPoint.ToString());
        TInlineComponentArray<UBoxComponent*> Parts(Grid);
        for (auto* Box : Parts)
            UE_LOG(LogTemp,Display,TEXT("Grid box %s center %s half %s"),*Box->GetName(),
                *Box->GetComponentLocation().ToString(),*Box->GetScaledBoxExtent().ToString());
        return false;
    };
    for (const FVector& Normal : { FVector::ForwardVector,-FVector::ForwardVector,
                                  FVector::RightVector,-FVector::RightVector })
    {
        const double R=(Normal.X ? Size.Y : Size.X)*Grid->TileCm*.5;
        const FVector Surface=Grid->GetActorLocation()+Normal*R;
        const FVector P=Surface+FVector(0,0,145);
        FHitResult Hit;
        if (!World->LineTraceSingleByChannel(Hit,P-Normal*45,P+Normal*30,ECC_Pawn) ||
            Hit.GetActor()!=Grid || !Hit.ImpactPoint.Equals(P,.2)) return Report(P,Hit);
        const FVector Inside=Surface-Normal*12;
        if (!World->LineTraceSingleByChannel(Hit,Inside+FVector(0,0,44),Inside-FVector(0,0,44),ECC_Visibility) ||
            Hit.GetActor()!=Grid || !Hit.ImpactPoint.Equals(Inside,.2)) return Report(Inside,Hit);
    }
    return true;
}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTownIslandGridTest,"SubProject.Housing.IslandGrid",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FTownIslandGridTest::RunTest(const FString& Parameters)
{
    TownHousingTest::OpenIsland();
    UWorld* World=GEditor->GetEditorWorldContext().World();
    TActorIterator<ATownGrid> Grids(World);
    if (!TestTrue(TEXT("Island grid exists"),bool(Grids))) return false;
    auto* Grid=*Grids;
    ++Grids;
    TestFalse(TEXT("Exactly one island grid"),bool(Grids));
    TestTrue(TEXT("Island dimensions"),Grid->Dimensions==FIntPoint(120,96) && Grid->TileCm==100);
    TestTrue(TEXT("Beach is walkable, ocean is not"),Grid->WalkableSize()==FIntPoint(88,72));
    TestTrue(TEXT("North west edit edge"),Grid->EditableStart()==FIntPoint(20,16));
    TestTrue(TEXT("Whole editable plot"),Grid->IsInEditableBounds({20,16},{80,64}));
    TestFalse(TEXT("Overhang to beach"),Grid->IsInEditableBounds({99,78},{2,2}));
    TestFalse(TEXT("Empty footprint"),Grid->IsInEditableBounds({25,16},{0,1}));
    TestTrue(TEXT("North-west center"),Grid->CellCenter({0,0}).Equals(FVector(4750,-5950,0)));
    int32 Editable=0;
    for (int32 Y=0;Y<96;++Y)
    {
        for (int32 X=0;X<120;++X)
        {
            FIntPoint Cell;
            if (!Grid->WorldToCell(Grid->CellCenter({X,Y}),Cell) || Cell!=FIntPoint(X,Y))
            {
                AddError(TEXT("Cell to world round trip failed"));
                return false;
            }
            Editable+=Grid->IsInEditableBounds(Cell,{1,1}) ? 1 : 0;
        }
    }
    FIntPoint Cell;
    TestEqual(TEXT("Exact editable area"),Editable,5120);
    TestTrue(TEXT("West boundary included"),Grid->WorldToCell(FVector(4800,-6000,22),Cell) && Cell==FIntPoint(0,0));
    TestFalse(TEXT("East boundary excluded"),Grid->WorldToCell(FVector(0,6000,22),Cell));
    TestFalse(TEXT("No negative wrap"),Grid->WorldToCell(FVector(0,-6000.01,0),Cell));
    TSet<FName> Houses;
    const TSet<FName> Removed{TEXT("SM_Lanes"),TEXT("SM_Sign"),TEXT("SM_Fence"),TEXT("SM_Bench"),
        TEXT("SM_Lamp"),TEXT("SM_Post"),TEXT("SM_Hedge"),TEXT("SM_Cafe"),TEXT("SM_Petals")};
    for (TActorIterator<AActor> It(World); It; ++It)
    {
        if (auto* Door=Cast<ATownDoor>(*It))
        {
            TestTrue(TEXT("Unique address and room map"),!Door->Address.IsNone() &&
                !Houses.Contains(Door->Address) && !Door->Interior.IsNull());
            Houses.Add(Door->Address);
        }
        TInlineComponentArray<UStaticMeshComponent*> Meshes(*It);
        for (auto* Mesh : Meshes)
            if (Mesh->GetStaticMesh() && Removed.Contains(Mesh->GetStaticMesh()->GetFName()))
                AddError(TEXT("Fixed decoration is still placed on ")+It->GetActorLabel());
    }
    TestEqual(TEXT("One starter, five homes, one shop, three public buildings"),Houses.Num(),10);
    return true;
}

DEFINE_LATENT_AUTOMATION_COMMAND_TWO_PARAMETER(FTownVisitRooms,FAutomationTestBase*,Test,
    TSharedPtr<TownHousingTest::FVisit>,Route);

bool FTownVisitRooms::Update()
{
    using namespace TownHousingTest;
    if (FPlatformTime::Seconds()>Route->Deadline)
    {
        Test->AddError(FString::Printf(TEXT("Room %d timed out in phase %d"),Route->Index,Route->Phase));
        return true;
    }
    UWorld* World=GEditor->PlayWorld;
    if (!World || !World->HasBegunPlay() || World->GetTimeSeconds()<Route->Next) return false;
    auto* PC=Cast<ATownController>(World->GetFirstPlayerController());
    auto* Player=PC ? PC->GetPawn<ATownPlayerCharacter>() : nullptr;
    if (!Test->TestNotNull(TEXT("Player"),Player)) return true;
    auto* Rooms=World->GetSubsystem<UTownRoomSubsystem>();
    auto* Actions=World->GetSubsystem<UTownInteractionSubsystem>();
    auto* Saves=World->GetSubsystem<UTownOrchardSaveSubsystem>();
    auto* Grid=Rooms->CurrentGrid();
    if (!Test->TestNotNull(TEXT("Grid for current space"),Grid)) return true;
    const FName Address=Route->Addresses[Route->Index];
    const auto Key=[&](EInputEvent Event)
    {
        PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),EKeys::F,Event,FPlatformTime::Cycles64()));
    };
    const auto Wait=[&](int32 Phase,float Delay)
    {
        Route->Phase=Phase;
        Route->Next=World->GetTimeSeconds()+Delay;
        return false;
    };
    switch (Route->Phase)
    {
    case 0:
    {
        if (Route->Index==0)
        {
            Test->TestTrue(TEXT("Open moving parcel"),Saves->OfferFurniture(Player));
            Route->Island=Grid;
            Route->Visitor=Player;
            for (const FName Home : Route->Addresses) World->GetSubsystem<UTownNeighborSubsystem>()->OpenHome(Player,Home);
            auto* Layout=World->GetSubsystem<UTownDecorationSubsystem>();
            Test->TestTrue(TEXT("Outdoor sofa stays on an independent path"),
                Layout->Paint({57,50},ETownPath::Stone)==ETownEditResult::Ok &&
                Layout->Place(Player,Player->Inventory->FindSlot(TownItems::Sofa),{TownItems::Sofa,{57,50},0})==ETownEditResult::Ok);
            Test->TestTrue(TEXT("Ocean starts at all four beach edges"),HasEdges(World,Grid));
            Player->Inventory->TryAdd(TownItems::Apple,2);
            Actions->ToggleRod(Player);
        }
        auto* Door=GetDoor(World,Address,false);
        if (!Test->TestNotNull(TEXT("Door for planned visit"),Door)) return true;
        Route->Landing=Door->Landing();
        Player->SetActorLocation(Route->Landing,false,nullptr,ETeleportType::TeleportPhysics);
        if (!Test->TestTrue(TEXT("Door in range"),Actions->FindNearest(Player)==Door->Point)) return true;
        if (Route->Index==0)
        {
            const FGuid Id=Actions->StartInteraction(Player,Door->Point);
            Test->TestTrue(TEXT("Cancelled entry leaves player outside"),
                Actions->CancelInteraction(Id) && !Rooms->IsChangingRooms());
            TActorIterator<ATownNPCCharacter> NPC(World);
            if (NPC) Test->TestTrue(TEXT("Resident cannot teleport the player"),
                Actions->CheckInteraction(*NPC,Door->Point)==ETownInteractionResult::Disabled);
        }
        Key(IE_Pressed);
        return Wait(1,.075f);
    }
    case 1:
        Key(IE_Released);
        if (Rooms->IsChangingRooms())
            Player->GetAbilitySystemComponent()->TryActivateAbilityByClass(UTownInteractAbility::StaticClass());
        return Wait(2,.35f);
    case 2:
    {
        if (Rooms->IsChangingRooms()) return false;
        if (!Test->TestEqual(TEXT("Arrived at requested address"),Rooms->CurrentAddress(),Address)) return true;
        auto* RoomView=PC->GetViewTarget();
        PC->ClickBag(TEXT("Decorate"));
        Test->TestTrue(TEXT("Decorator opens within the room"),PC->IsDecorating() && PC->GetViewTarget()!=RoomView);
        PC->ClickBag(TEXT("Decorate"));
        Test->TestTrue(TEXT("Closing restores the room camera"),!PC->IsDecorating() && PC->GetViewTarget()==RoomView);
        Test->TestTrue(TEXT("Indoor coordinates cannot edit the island"),
            World->GetSubsystem<UTownDecorationSubsystem>()->Paint({58,48},ETownPath::Earth)==ETownEditResult::Unavailable);
        const FIntPoint Expected=Address==TEXT("Player") ? FIntPoint(6,6) :
            Address==TEXT("Business") ? FIntPoint(10,6) : FIntPoint(8,8);
        Test->TestTrue(TEXT("One streamed, editable room"),Grid->Dimensions==Expected &&
            Grid->Editable==Expected && Grid->Beach==0 && Grid!=Route->Island.Get());
        Test->TestTrue(TEXT("Real walls and floor match cell edges"),HasEdges(World,Grid));
        Test->TestTrue(TEXT("Indoor camera active"),PC->GetViewTarget() && PC->GetViewTarget()->IsA<ACameraActor>());
        Test->TestTrue(TEXT("Same pawn, equipment, no active session"),PC->HasRod() &&
            Player==Route->Visitor.Get() && !Actions->ActivePoint(Player));
        CheckFurniture(*Test,*Route,*PC,*Player);
        const auto* Nearest=Actions->FindNearest(Player);
        Test->TestTrue(TEXT("Second F cannot exit immediately"),!Nearest || Nearest->Action!=ETownAction::Door);
        Player->SetActorLocation(Grid->GetActorLocation()+FVector(0,0,91));
        Player->SetActorRotation(FRotator(0,180,0));
        if (Route->Index==1)
        {
            Test->TestTrue(TEXT("Leave one apple at Miso's"),World->GetSubsystem<UTownHarvestSubsystem>()->PutDown(Player,1));
            auto* Snapshot=Saves->Capture(Player);
            Test->TestTrue(TEXT("Indoor item uses address and local coordinates"), Snapshot->Island.Drops.Num()==1 &&
                Snapshot->Island.Drops[0].Address==Address && Snapshot->Island.Drops[0].Position.Size()<200);
            Test->TestTrue(TEXT("Encode room save"),UGameplayStatics::SaveGameToMemory(Snapshot,Route->Save));
        }
        if (Route->Index>=2 && Route->Index<7)
            Test->TestNull(TEXT("Each home has a separate floor"),Actions->FindNearest(Player));
        if (Route->Index==7)
        {
            auto* Point=Actions->FindNearest(Player);
            Test->TestTrue(TEXT("Apple still at Miso's"),Point && Point->Action==ETownAction::Pickup);
            Actions->Advance(Player);
            Test->TestEqual(TEXT("Apple recovered exactly once"),Player->Inventory->Count(TownItems::Apple),2);
        }
        return Wait(3,.22f);
    }
    case 3:
    {
        auto* Door=GetDoor(World,NAME_None,true);
        if (!Test->TestNotNull(TEXT("Inside exit"),Door)) return true;
        Player->SetActorLocation(Door->Point->GetComponentLocation()+FVector(79,0,0));
        if (Actions->FindNearest(Player)!=Door->Point)
        {
            Test->AddError(FString::Printf(TEXT("Exit %s unavailable (%d), user %s door %s"),
                *Address.ToString(),int32(Actions->CheckInteraction(Player,Door->Point)),
                *Player->GetActorLocation().ToString(),*Door->Point->GetComponentLocation().ToString()));
            return true;
        }
        Key(IE_Pressed);
        return Wait(4,.06f);
    }
    case 4:
        Key(IE_Released);
        return Wait(5,.42f);
    case 5:
    {
        if (Rooms->IsChangingRooms()) return false;
        if (!Test->TestTrue(TEXT("Back at the original exterior door"),Rooms->CurrentAddress().IsNone() &&
            Route->Island==Grid && FVector::Dist2D(Player->GetActorLocation(),Route->Landing)<3.)) return true;
        Test->TestTrue(TEXT("Restored fixed outdoor camera"),PC->GetViewTarget()==Player);
        Test->TestTrue(TEXT("No orphaned room after exit"),World->GetStreamingLevels().IsEmpty());
        auto* Layout=World->GetSubsystem<UTownDecorationSubsystem>();
        int32 Models=0;
        for (TActorIterator<ATownFurniture> It(World);It;++It) ++Models;
        Test->TestTrue(TEXT("Only the island sofa remains streamed"),
            !Layout->IsIndoors() && Layout->At({57,50}).Item==TownItems::Sofa &&
            Layout->PathAt({57,50})==ETownPath::Stone && Models==1);
        if (Route->Index==1)
        {
            auto* Snapshot=Cast<UTownOrchardSave>(UGameplayStatics::LoadGameFromMemory(Route->Save));
            Test->TestTrue(TEXT("Restore while room is unloaded"),Saves->Restore(Player,Snapshot));
            if (Snapshot && Snapshot->Island.Drops.Num()==1)
            {
                Snapshot->Island.Drops[0].Address=TEXT("MissingHome");
                Test->TestFalse(TEXT("Do not merge a lost address into the island"),Saves->Restore(Player,Snapshot));
            }
        }
        if (++Route->Index==Route->Addresses.Num()) return true;
        return Wait(0,.06f);
    }
    default: return true;
    }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTownRoomTest,"SubProject.Housing.DoorsPIE",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FTownRoomTest::RunTest(const FString& Parameters)
{
    TownHousingTest::OpenIsland();
    ADD_LATENT_AUTOMATION_COMMAND(FStartPIECommand(false));
    ADD_LATENT_AUTOMATION_COMMAND(FTownVisitRooms(this,MakeShared<TownHousingTest::FVisit>()));
    ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
    return true;
}

// Designers should be able to press Play in a room without first loading the island.
DEFINE_LATENT_AUTOMATION_COMMAND_THREE_PARAMETER(FTownPreviewRoom,FAutomationTestBase*,Test,
    FIntPoint,Expected,double,Deadline);

bool FTownPreviewRoom::Update()
{
    UWorld* World=GEditor->PlayWorld;
    if (FPlatformTime::Seconds()>Deadline)
    {
        Test->AddError(TEXT("Direct room preview timed out"));
        return true;
    }
    if (!World || !World->HasBegunPlay() || World->GetTimeSeconds()<.35) return false;
    auto* Rooms=World->GetSubsystem<UTownRoomSubsystem>();
    auto* Grid=Rooms->CurrentGrid();
    auto* PC=World->GetFirstPlayerController();
    auto* Player=PC ? PC->GetPawn<ATownPlayerCharacter>() : nullptr;
    if (!Test->TestNotNull(TEXT("Room preview player"),Player) ||
        !Test->TestNotNull(TEXT("Room preview grid"),Grid)) return true;
    Test->TestTrue(TEXT("Standalone preview uses the intended grid"),
        Rooms->CurrentAddress()==TEXT("Preview") && Grid->Dimensions==Expected);
    Test->TestTrue(TEXT("Standalone preview camera"),PC->GetViewTarget() && PC->GetViewTarget()->IsA<ACameraActor>());
    // Public rooms come with fixtures and a keeper. The empty shell is what is measured here.
    TArray<AActor*> Fitted;
    UGameplayStatics::GetAllActorsWithTag(World,TEXT("TownService"),Fitted);
    for (auto* Actor : Fitted) Actor->SetActorEnableCollision(false);
    Test->TestTrue(TEXT("Floor and perimeter are playable in a standalone preview"),TownHousingTest::HasEdges(World,Grid));
    for (auto* Actor : Fitted) Actor->SetActorEnableCollision(true);
    const FIntPoint Spot=Fitted.IsEmpty() ? FIntPoint(0,0) : FIntPoint(2,4);
    auto* Layout=World->GetSubsystem<UTownDecorationSubsystem>();
    Test->TestTrue(TEXT("Preview inventory and temporary placement"),
        Layout->IsIndoors() && Layout->IsAvailable() && Player->Inventory->Count(TownItems::Bed)==8 &&
        Layout->Place(Player,Player->Inventory->FindSlot(TownItems::Bed),{TownItems::Bed,Spot,0})==ETownEditResult::Ok);
    auto* Exit=TownHousingTest::GetDoor(World,NAME_None,true);
    if (!Test->TestNotNull(TEXT("Standalone exit"),Exit)) return true;
    Player->SetActorLocation(Exit->Point->GetComponentLocation()+FVector(80,0,0));
    Test->TestTrue(TEXT("Preview exit interaction"),World->GetSubsystem<UTownInteractionSubsystem>()->FindNearest(Player)==Exit->Point);
    return true;
}

IMPLEMENT_COMPLEX_AUTOMATION_TEST(FTownPreviewTest,"SubProject.Housing.Preview",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

void FTownPreviewTest::GetTests(TArray<FString>& Names,TArray<FString>& Commands) const
{
    for (const TCHAR* Name : {TEXT("Home"),TEXT("Resident"),TEXT("Hall"),TEXT("Museum"),TEXT("Boutique"),TEXT("Office")})
    {
        Names.Add(Name);
        Commands.Add(Name);
    }
}

bool FTownPreviewTest::RunTest(const FString& Parameters)
{
    const FString Relative=TEXT("SubProject/Object/Building/Interiors/L_")+Parameters+TEXT(".umap");
    const FIntPoint Size=Parameters==TEXT("Home") ? FIntPoint(6,6) :
        Parameters==TEXT("Resident") ? FIntPoint(8,8) : FIntPoint(10,6);
    FAutomationEditorCommonUtils::LoadMap(FPaths::ProjectContentDir()/Relative);
    ADD_LATENT_AUTOMATION_COMMAND(FStartPIECommand(false));
    ADD_LATENT_AUTOMATION_COMMAND(FTownPreviewRoom(this,Size,FPlatformTime::Seconds()+30.));
    ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
    return true;
}
#endif
