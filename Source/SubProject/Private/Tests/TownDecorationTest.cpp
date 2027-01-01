#include "Town/Decoration/TownDecorationSubsystem.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
#include "AbilitySystemComponent.h"
#include "Core/GAS/TownInteractAbility.h"
#include "Core/Interaction/TownInteractionSubsystem.h"
#include "Core/Inventory/TownInventoryComponent.h"
#include "Editor.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/AutomationTest.h"
#include "NPC/Character/TownNPCCharacter.h"
#include "Object/Building/TownDoor.h"
#include "Object/Collectible/TownAppleTree.h"
#include "Object/Collectible/TownPickup.h"
#include "Object/Collectible/TownPond.h"
#include "Object/Furniture/TownFurniture.h"
#include "Player/Character/TownPlayerCharacter.h"
#include "Player/Decoration/TownDecorator.h"
#include "Player/Input/TownController.h"
#include "Tests/AutomationEditorCommon.h"
#include "Town/Decoration/TownPathLayer.h"
#include "Town/Environment/TownGrid.h"
#include "Town/Harvest/TownHarvestSubsystem.h"
#include "Town/Save/TownOrchardSave.h"

namespace DecorationTest
{
using E=ETownEditResult;

struct FSession
{
    int32 Step=0;
    double Deadline=FPlatformTime::Seconds()+45.;
    float ResumeAt=.35f;
    TArray<FTownStack> Initial;
    FVector Start;
};

void Transfer(FAutomationTestBase& Test,ATownPlayerCharacter& Player,UTownDecorationSubsystem& Layout)
{
    auto* World=Player.GetWorld();
    auto* Grid=Layout.IslandGrid();
    auto* Bag=Player.Inventory.Get();
    auto* Saves=World->GetSubsystem<UTownOrchardSaveSubsystem>();
    auto* Drops=World->GetSubsystem<UTownHarvestSubsystem>();
    const FTownFurnishing Bench{TownItems::Bench,{57,50},0};
    const FIntPoint Right(58,50),Below(57,51);
    const auto Chair=TownItems::Chair;
    const auto Earth=ETownPath::Earth,Deck=ETownPath::Deck,Stone=ETownPath::Stone;
    auto Place=[&](const FTownFurnishing& Piece)
    {
        return Layout.Place(&Player,Bag->FindSlot(Piece.Item),Piece);
    };
    auto Blocked=[&](FVector At)
    {
        FIntPoint Cell;
        return Grid->WorldToCell(At,Cell) && Layout.CanPlace({Chair,Cell,0})!=E::Ok &&
            Layout.CanPaint(Cell,Stone)!=E::Ok;
    };
    Test.TestTrue(TEXT("Starter only once"),Saves->OfferFurniture(&Player) && Bag->Count(TownItems::Fence)==30);
    // Borrow one kind at a time. A second copy reserves the stack during a placement.
    for (const auto& Item : TownItems::Catalog())
    {
        if (!Item.IsFurniture()) continue;
        const auto OriginalBag=Bag->Snapshot();
        if (Bag->Count(Item.Id)<2) Test.TestTrue(TEXT("Borrow furniture"),Bag->TryAdd(Item.Id,2));
        const auto WithSpare=Bag->Snapshot();
        Test.TestTrue(Item.Id.ToString()+TEXT(" outdoors in all four directions"),
            Place({Item.Id,Bench.Cell,0})==E::Ok && Layout.Rotate(Bench.Cell)==E::Ok &&
            Layout.Rotate(Bench.Cell)==E::Ok && Layout.Rotate(Bench.Cell)==E::Ok &&
            Layout.Take(&Player,Bench.Cell)==E::Ok && Bag->Snapshot()==WithSpare);
        Test.TestTrue(TEXT("Return borrowed furniture"),Bag->Restore(OriginalBag));
    }
    Test.TestFalse(TEXT("Furniture cannot become a collectible"),Drops->PutDown(&Player,Bag->FindSlot(Chair)));
    Test.TestTrue(TEXT("Reject collectible as furniture"),Layout.CanPlace({TownItems::Apple,Right,0})==E::Unavailable);
    Test.TestTrue(TEXT("No stale selection transfer"),Layout.Place(&Player,Bag->FindSlot(Chair),Bench)==E::Missing);
    Test.TestTrue(TEXT("Beach excluded"),Place({Chair,{19,43},0})==E::Outside && Layout.Paint({19,43},Earth)==E::Outside);
    Test.TestTrue(TEXT("Both cells must fit"),Place({Bench.Item,{99,67},0})==E::Outside);
    Test.TestTrue(TEXT("Spawn kept clear"),Layout.CanPlace({Chair,{60,48},0})==E::Reserved);
    Test.TestTrue(TEXT("Player can stand on a path"),Layout.Paint({60,48},Stone)==E::Ok);
    for (TActorIterator<ATownPond> It(World);It;++It)
        Test.TestTrue(TEXT("Pond protected at its current location"),Blocked(It->GetActorLocation()));
    for (TActorIterator<ATownAppleTree> It(World);It;++It)
        Test.TestTrue(TEXT("Fruit tree protected"),Blocked(It->GetActorLocation()));
    for (TActorIterator<ATownDoor> It(World);It;++It)
    {
        Test.TestTrue(TEXT("No building overlap"),Blocked(It->GetActorLocation()));
        FIntPoint Cell;
        Grid->WorldToCell(It->Landing(),Cell);
        Test.TestTrue(TEXT("Door protected but path allowed"),Layout.CanPlace({Chair,Cell,0})==E::Reserved &&
            Layout.CanPaint(Cell,Earth)==E::Ok);
    }
    for (TActorIterator<ATownNPCCharacter> It(World);It;++It)
    {
        FIntPoint Cell;
        Grid->WorldToCell(It->GetActorLocation(),Cell);
        Test.TestTrue(TEXT("Resident protected"),Layout.CanPlace({Chair,Cell,0})!=E::Ok);
        Test.TestTrue(TEXT("No access to another bag"),Layout.Place(*It,0,Bench)==E::Unavailable);
    }
    const FVector End=Grid->CellCenter(Bench.Cell)+FVector(0,0,15);
    auto* Apple=Drops->SpawnItem(TownItems::Apple,End+FVector(0,0,250),End);
    if (Test.TestNotNull(TEXT("Flying apple"),Apple))
    {
        Test.TestTrue(TEXT("Do not cover a landing"),Place(Bench)==E::Pickup);
        Apple->Destroy();
    }
    Apple=Drops->SpawnItem(TownItems::Apple,End,End,0,true);
    if (Test.TestNotNull(TEXT("Ground item"),Apple))
    {
        Test.TestTrue(TEXT("Protect dropped item"),Place(Bench)==E::Pickup);
        Apple->Destroy();
    }
    Test.TestEqual(TEXT("No debit on any failed edit"),Bag->Count(Bench.Item),4);
    int32 Changed=0;
    const auto Handle=Layout.OnChanged.AddLambda([&]{++Changed;});
    Test.TestTrue(TEXT("Lay, repeat and replace"),Layout.Paint(Right,Earth)==E::Ok &&
        Layout.Paint(Right,Earth)==E::Ok && Layout.Paint(Right,Deck)==E::Ok);
    Test.TestEqual(TEXT("A repeated tile is a no-op"),Changed,2);
    Layout.OnChanged.Remove(Handle);
    if (!Test.TestTrue(TEXT("Two-cell bench over a deck"),Place(Bench)==E::Ok)) return;
    Test.TestTrue(TEXT("Second cell shares record"),Layout.At(Right)==Bench);
    Test.TestTrue(TEXT("No overlapping purchase"),Place({Chair,Right,0})==E::Occupied);
    Test.TestTrue(TEXT("One item consumed"),Bag->Count(Bench.Item)==3);
    Test.TestTrue(TEXT("Path can change underneath"),Layout.Paint(Right,Stone)==E::Ok && Layout.At(Right)==Bench);
    Test.TestTrue(TEXT("Place rotation blocker"),Place({Chair,Below,0})==E::Ok);
    Test.TestTrue(TEXT("Blocked turn is atomic"),Layout.Rotate(Right)==E::Occupied &&
        Layout.At(Right)==Bench && Layout.At(Below).Item==Chair);
    Test.TestTrue(TEXT("Collect once"),Layout.Take(&Player,Below)==E::Ok &&
        Layout.Take(&Player,Below)==E::Empty && Bag->Count(Chair)==6);
    Test.TestTrue(TEXT("Rotate from second cell"),Layout.Rotate(Right)==E::Ok &&
        Layout.At(Right).Item.IsNone() && Layout.At(Below).Turns==1 &&
        Layout.At(Below).Size()==FIntPoint(1,2) && Layout.PathAt(Right)==Stone);

    auto* Before=Saves->Capture(&Player);
    TArray<uint8> Bytes;
    Test.TestTrue(TEXT("Write layout"),UGameplayStatics::SaveGameToMemory(Before,Bytes));
    Test.TestTrue(TEXT("Collect via far end"),Layout.Take(&Player,Below)==E::Ok && Bag->Count(Bench.Item)==4);
    Test.TestTrue(TEXT("Erase path"),Layout.Paint(Right,ETownPath::Grass)==E::Ok && Layout.PathAt(Right)==ETownPath::Grass);
    auto* Read=Cast<UTownOrchardSave>(UGameplayStatics::LoadGameFromMemory(Bytes));
    if (!Test.TestTrue(TEXT("Load twice"),Saves->Restore(&Player,Read) && Saves->Restore(&Player,Read))) return;
    Test.TestTrue(TEXT("Position, turns and path persist"),Layout.At(Below).Turns==1 &&
        Layout.At(Below).Cell==Bench.Cell && Layout.PathAt(Right)==Stone && Layout.Snapshot().Furniture.Num()==1);
    Test.TestTrue(TEXT("Never refund on loading"),Saves->OfferFurniture(&Player) && Bag->Snapshot()==Before->Personal.Bag);
    Read->Island.Layout.Furniture.Add(Bench);
    Read->Personal.Bag[Bag->FindSlot(Chair)].Quantity=1;
    Test.TestTrue(TEXT("Reject overlapping save without inventory mutation"),
        !Saves->Restore(&Player,Read) && Layout.At(Below).Turns==1 && Bag->Snapshot()==Before->Personal.Bag);
    Read->Island.Layout.Furniture.Pop();
    Read->Island.Layout.Paths.Add({-1,5},Earth);
    Test.TestTrue(TEXT("Corrupt terrain rejected"),!Saves->Restore(&Player,Read) && Layout.PathAt(Right)==Stone);

    TActorIterator<ATownFurniture> First(World);
    if (Test.TestTrue(TEXT("Placed representation"),bool(First)))
    {
        auto* Old=*First;
        Test.TestTrue(TEXT("Bench can be identified from its model after rotation"),Layout.FromActor(Old)==Layout.At(Below));
        FHitResult Hit;
        const auto Center=Grid->CellCenter(Below);
        Test.TestTrue(TEXT("Placed furniture has a physical footprint"),World->LineTraceSingleByChannel(Hit,
            Center+FVector(0,0,250),Center,ECC_Pawn) && Hit.GetActor()==Old);
        Old->Destroy();
        TActorIterator<ATownFurniture> Replacement(World);
        Test.TestTrue(TEXT("External destruction recreates only the representation"),
            bool(Replacement) && *Replacement!=Old && Layout.At(Below).Turns==1 && Bag->Count(Bench.Item)==3);
    }
    // Fill the bag without any bench stack, then let the owner make space.
    Test.TestTrue(TEXT("Move remaining benches to another store"),Bag->RemoveAt(Bag->FindSlot(Bench.Item),3));
    const int32 Available=Bag->Capacity-Bag->OccupiedSlots();
    Test.TestTrue(TEXT("Fill every slot"),Bag->TryAdd(TownItems::Apple,Available*10));
    Test.TestTrue(TEXT("Full bag never loses a placed object"),Layout.Take(&Player,Below)==E::NoSpace &&
        Layout.At(Below).Item==Bench.Item && Bag->Count(Bench.Item)==0);
    Bag->RemoveAt(Bag->FindSlot(TownItems::Apple),10);
    Test.TestTrue(TEXT("Retry succeeds"),Layout.Take(&Player,Below)==E::Ok && Bag->Count(Bench.Item)==1);
    const auto Cleared=Grid->CellCenter(Below);
    Test.TestFalse(TEXT("Collection leaves no hidden obstacle"),World->LineTraceTestByChannel(
        Cleared+FVector(0,0,190),Cleared+FVector(0,0,10),ECC_Pawn));

    // An original profile with no space receives only the stacks it can fit.
    auto* OldProfile=NewObject<UTownOrchardSave>();
    OldProfile->SetVersion(1);
    OldProfile->Personal.Bag.Init(FTownStack{TownItems::Apple,10},Bag->Capacity);
    OldProfile->Personal.Bag[0]={TownItems::Rod,1};
    Test.TestTrue(TEXT("Accept v1, do not overwrite fruit"),Saves->Restore(&Player,OldProfile) &&
        !Saves->OfferFurniture(&Player) && Bag->Count(TownItems::Apple)==190 && Layout.Snapshot().Paths.IsEmpty());
    Bag->RemoveAt(1,10);
    Test.TestTrue(TEXT("Deferred grant"),!Saves->OfferFurniture(&Player) && Bag->Count(TownItems::Fence)==30);
    auto* Partial=Saves->Capture(&Player);
    if (Test.TestTrue(TEXT("Reload with unclaimed items"),Saves->Restore(&Player,Partial)))
    {
        for (int32 I=2;I<10;++I) Bag->RemoveAt(I,10);
        Test.TestTrue(TEXT("Gifts delivered once per ID"),Saves->OfferFurniture(&Player) &&
            Bag->Count(TownItems::Fence)==30 && Bag->Count(Chair)==6 && Bag->Count(TownItems::Apple)==100 &&
            Bag->Count(TownItems::Bed)==8 && Bag->Count(TownItems::Desk)==8 && Bag->Count(TownItems::Sofa)==8 && Bag->Count(TownItems::Workbench)==1);
    }
}

void Tiles(FAutomationTestBase& Test,UTownDecorationSubsystem& Layout)
{
    TActorIterator<ATownPathLayer> Surface(Layout.GetWorld());
    if (!Test.TestTrue(TEXT("Tile renderer exists"),bool(Surface))) return;
    const FIntPoint C(57,51);
    const auto Dirt=ETownPath::Earth;
    FTransform T;
    auto* Solo=Layout.PathMesh(C,Dirt,T);
    Layout.Paint(C,Dirt);
    Layout.Paint(C+FIntPoint(0,-1),Dirt);
    auto* Cap=Layout.PathMesh(C,Dirt,T);
    Test.TestTrue(TEXT("Earth cap faces north"),Solo && Cap && Cap!=Solo && T.Rotator().IsNearlyZero());
    Layout.Paint(C+FIntPoint(1,0),Dirt);
    auto* Bend=Layout.PathMesh(C,Dirt,T);
    Test.TestTrue(TEXT("Earth bend"),Bend && Bend!=Cap && Bend!=Solo && T.Rotator().IsNearlyZero());
    Layout.Paint(C+FIntPoint(0,1),Dirt);
    auto* Full=Layout.PathMesh(C,Dirt,T);
    Test.TestTrue(TEXT("Three-way join"),Full && Full!=Bend && Surface->TileCount()==4);
    Layout.Paint(C+FIntPoint(0,-1),ETownPath::Grass);
    Test.TestTrue(TEXT("Removal updates adjacent corners"),Layout.PathMesh(C,Dirt,T)==Bend &&
        FMath::IsNearlyEqual(T.Rotator().Yaw,90.,.01) && Surface->TileCount()==3);

    // Exercise instance IDs after many removals, replacements and a full restore.
    for (int32 X=53;X<66;++X)
        for (int32 Y=46;Y<54;++Y)
            for (int32 I=0;I<3;++I) Layout.Paint({X,Y},ETownPath((X+Y+I)%4));
    auto State=Layout.Snapshot();
    Test.TestTrue(TEXT("One instance per path"),State.Paths.Num()>45 && Surface->TileCount()==State.Paths.Num());
    Test.TestTrue(TEXT("Restoring does not double rendered paths"),Layout.Restore(State) &&
        Surface->TileCount()==State.Paths.Num());
    for (const auto& Pair : State.Paths) Layout.Paint(Pair.Key,ETownPath::Grass);
    Test.TestTrue(TEXT("Last instance removed"),Surface->TileCount()==0 && Layout.Snapshot().Paths.IsEmpty());
}
}

DEFINE_LATENT_AUTOMATION_COMMAND_TWO_PARAMETER(FTownDecoratorRoute,FAutomationTestBase*,Test,TSharedPtr<DecorationTest::FSession>,Session);

bool FTownDecoratorRoute::Update()
{
    using namespace DecorationTest;
    if (FPlatformTime::Seconds()>Session->Deadline)
    {
        Test->AddError(FString::Printf(TEXT("Decoration PIE timeout at step %d"),Session->Step));
        return true;
    }
    UWorld* World=GEditor->PlayWorld;
    if (!World || !World->HasBegunPlay() || World->GetTimeSeconds()<Session->ResumeAt) return false;
    auto* PC=Cast<ATownController>(World->GetFirstPlayerController());
    auto* Player=PC ? PC->GetPawn<ATownPlayerCharacter>() : nullptr;
    if (!Test->TestNotNull(TEXT("Local island player"),Player)) return true;
    auto* Bag=Player->Inventory.Get();
    auto* ASC=Player->GetAbilitySystemComponent();
    auto* Layout=World->GetSubsystem<UTownDecorationSubsystem>();
    auto* Mode=PC->Decorator();
    if (!Test->TestTrue(TEXT("Available outdoor island"),Mode && Layout->IsAvailable())) return true;
    auto Key=[&](FKey K,EInputEvent Event)
    {
        PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),K,Event,FPlatformTime::Cycles64()));
    };
    auto Next=[&]()
    {
        ++Session->Step;
        Session->ResumeAt=World->GetTimeSeconds()+.1f;
        return false;
    };
    switch (Session->Step)
    {
    case 0:
    {
        Test->TestTrue(TEXT("Open moving parcel"),World->GetSubsystem<UTownOrchardSaveSubsystem>()->OfferFurniture(Player));
        auto* Initial=World->GetSubsystem<UTownOrchardSaveSubsystem>()->Capture(Player);
        Transfer(*Test,*Player,*Layout);
        Test->TestTrue(TEXT("Restore original fixture"),World->GetSubsystem<UTownOrchardSaveSubsystem>()->Restore(Player,Initial));
        Tiles(*Test,*Layout);
        Session->Initial=Bag->Snapshot();
        Session->Start=Player->GetActorLocation();
        PC->ToggleBag();
        PC->ClickBag(FName(TEXT("Slot"),Bag->FindSlot(TownItems::Bench)+1));
        PC->ClickBag(TEXT("Action"));
        if (!Test->TestTrue(TEXT("Bag starts two-cell placement"),Mode->Active() && !PC->bBagOpen &&
            Mode->Item()==TownItems::Bench && PC->GetViewTarget()!=Player)) return true;
        Test->TestTrue(TEXT("Decorator blocks interaction"),ASC->HasMatchingGameplayTag(TownTags::Decorating) &&
            !ASC->TryActivateAbilityByClass(UTownInteractAbility::StaticClass()));
        Key(EKeys::R,IE_Pressed);
        Key(EKeys::W,IE_Pressed);
        return Next();
    }
    case 1:
    {
        Key(EKeys::R,IE_Released);
        Key(EKeys::W,IE_Released);
        Test->TestEqual(TEXT("One quarter turn before placing"),int32(Mode->Rotation()),1);
        Test->TestTrue(TEXT("Editing never walks the pawn"),FVector::Dist2D(Session->Start,Player->GetActorLocation())<1);
        Key(EKeys::B,IE_Pressed);
        return Next();
    }
    case 2:
    {
        Key(EKeys::B,IE_Released);
        Test->TestTrue(TEXT("Cancel restores camera, input and property"),!Mode->Active() && PC->GetViewTarget()==Player &&
            !ASC->HasMatchingGameplayTag(TownTags::Decorating) && Bag->Snapshot()==Session->Initial &&
            Layout->Snapshot().Furniture.IsEmpty());
        Test->TestTrue(TEXT("Start conversation"),ASC->TryActivateAbilityByClass(UTownInteractAbility::StaticClass()) &&
            ASC->HasMatchingGameplayTag(TownTags::Talking));
        Test->TestFalse(TEXT("Do not interrupt conversation"),Mode->Begin(PC));
        World->GetSubsystem<UTownInteractionSubsystem>()->CancelFor(Player);
        return Next();
    }
    case 3:
        Key(EKeys::B,IE_Pressed);
        return Next();
    case 4:
        Key(EKeys::B,IE_Released);
        Test->TestTrue(TEXT("B selects paving"),Mode->Active() && Mode->Brush()==ETownBrush::Pave);
        PC->ClickBag(FName(TEXT("BuildPath"),int32(ETownPath::Deck)+1));
        Test->TestTrue(TEXT("Select timber"),Mode->Material()==ETownPath::Deck);
        PC->ClickBag(TEXT("StoreFurniture"));
        Test->TestTrue(TEXT("Select retrieval"),Mode->Brush()==ETownBrush::Collect);
        PC->ToggleBag();
        Test->TestTrue(TEXT("Opening the bag releases edit mode"),PC->bBagOpen && !Mode->Active());
        PC->ToggleBag();
        Mode->Begin(PC);
        PC->UnPossess();
        Test->TestTrue(TEXT("Unpossess cleans up camera and tag"),!Mode->Active() &&
            !ASC->HasMatchingGameplayTag(TownTags::Decorating));
        return true;
    default: return true;
    }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTownDecorationTest,"SubProject.Decoration.IslandPIE",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FTownDecorationTest::RunTest(const FString& Parameters)
{
    FAutomationEditorCommonUtils::LoadMap(FPaths::ProjectContentDir()/TEXT("SubProject/Town/Orchard/L_Orchard.umap"));
    ADD_LATENT_AUTOMATION_COMMAND(FStartPIECommand(false));
    ADD_LATENT_AUTOMATION_COMMAND(FTownDecoratorRoute(this,MakeShared<DecorationTest::FSession>()));
    ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
    return true;
}
#endif
