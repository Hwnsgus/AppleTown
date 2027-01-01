#include "Town/Harvest/TownHarvestSubsystem.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "AbilitySystemComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/Audio/TownFeedback.h"
#include "Core/GAS/TownInteractAbility.h"
#include "Core/Interaction/TownInteractionPoint.h"
#include "Core/Interaction/TownInteractionSubsystem.h"
#include "Core/Inventory/TownInventoryComponent.h"
#include "Editor.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/AutomationTest.h"
#include "NPC/Character/TownNPCCharacter.h"
#include "NPC/Service/TownServiceNPC.h"
#include "Object/Collectible/TownAppleTree.h"
#include "Object/Collectible/TownFishingLine.h"
#include "Object/Collectible/TownPickup.h"
#include "Object/Collectible/TownPond.h"
#include "Player/Character/TownPlayerCharacter.h"
#include "Player/Input/TownController.h"
#include "Tests/AutomationEditorCommon.h"
#include "Town/Save/TownOrchardSave.h"

namespace OrchardTest
{
template<typename T>
TArray<T*> Actors(UWorld* World)
{
    TArray<T*> Result;
    for (TActorIterator<T> It(World); It; ++It)
        if (IsValid(*It) && !It->IsActorBeingDestroyed()) Result.Add(*It);
    return Result;
}

struct FRoute
{
    double Deadline = FPlatformTime::Seconds()+55;
    float Resume = .35f;
    int32 Step = 0;
    TArray<uint8> Bytes;
    TWeakObjectPtr<ATownAppleTree> Tree;
    TWeakObjectPtr<ATownPond> Pond;
};
}

DEFINE_LATENT_AUTOMATION_COMMAND_TWO_PARAMETER(FTownOrchardRoute, FAutomationTestBase*, Test,
    TSharedPtr<OrchardTest::FRoute>, Route);

bool FTownOrchardRoute::Update()
{
    using namespace OrchardTest;
    if (FPlatformTime::Seconds() > Route->Deadline)
    {
        Test->AddError(FString::Printf(TEXT("Orchard PIE stopped at step %d"),Route->Step));
        return true;
    }
    UWorld* World = GEditor->PlayWorld;
    if (!World || !World->HasBegunPlay() || World->GetTimeSeconds()<Route->Resume) return false;
    auto* PC = Cast<ATownController>(World->GetFirstPlayerController());
    auto* User = PC ? PC->GetPawn<ATownPlayerCharacter>() : nullptr;
    if (!Test->TestNotNull(TEXT("Possessed player"),User)) return true;
    auto* Bag = User->Inventory.Get();
    auto* ASC = User->GetAbilitySystemComponent();
    auto* Manager = World->GetSubsystem<UTownInteractionSubsystem>();
    auto* Saves = World->GetSubsystem<UTownOrchardSaveSubsystem>();
    auto* Harvest = World->GetSubsystem<UTownHarvestSubsystem>();
    auto* Audio = World->GetSubsystem<UTownFeedback>();

    auto Wait = [&](float Delay)
    {
        Route->Resume = World->GetTimeSeconds()+Delay;
        ++Route->Step;
        return false;
    };
    auto Input = [PC](FKey Key,EInputEvent Event)
    {
        PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),Key,Event,FPlatformTime::Cycles64()));
    };
    auto Press = [&](ATownCharacterBase* Who)
    {
        Test->TestTrue(TEXT("Contextual ability ran"),
            Who->GetAbilitySystemComponent()->TryActivateAbilityByClass(UTownInteractAbility::StaticClass()));
    };
    auto FishCount = [Bag]()
    {
        int32 Count=0;
        for (const auto& Spec : TownItems::Catalog())
            if (Spec.Bites>0 && !Spec.bSea) Count+=Bag->Count(Spec.Id);
        return Count;
    };
    auto Drops = [World]() { return Actors<ATownPickup>(World); };
    auto Lines = [World]() { return Actors<ATownFishingLine>(World).Num(); };
    auto* Tree = Route->Tree.Get();
    auto* Pond = Route->Pond.Get();
    if (Route->Step>0 && (!Tree || !Pond))
    {
        Test->AddError(TEXT("Fixtures removed unexpectedly"));
        return true;
    }
    switch (Route->Step)
    {
    case 0:
    {
        Test->TestEqual(TEXT("Initial tool"),Bag->Count(TownItems::Rod),1);
        Test->TestEqual(TEXT("Unopened parcel"),Bag->OccupiedSlots(),1);
        Test->TestTrue(TEXT("Open moving parcel"),Saves->OfferFurniture(User));
        Test->TestEqual(TEXT("Rod and nine stacks of furniture"),Bag->OccupiedSlots(),10);
        // Free the five gift slots so this route still exercises the original 190-apple limit.
        for (const auto& Spec : TownItems::Catalog())
            if (Spec.IsFurniture() && Bag->Count(Spec.Id))
                Test->TestTrue(TEXT("Take out starter stack"),Bag->RemoveAt(Bag->FindSlot(Spec.Id),Bag->Count(Spec.Id)));
        Test->TestTrue(TEXT("Player art loaded"),User->Look.IsValid());
        TSet<FName> Looks;
        for (auto* N : Actors<ATownNPCCharacter>(World))
        {
            if (N->Look.IsValid() && !N->IsA<ATownServiceNPC>()) Looks.Add(N->Look->GetFName());
            Test->TestTrue(TEXT("Resident greeting"),!N->TalkPoint->Dialogue.IsEmpty());
            Test->TestTrue(TEXT("Own empty bag"),N->Inventory!=Bag && !N->Inventory->OccupiedSlots());
        }
        Test->TestEqual(TEXT("Animal, insect and robot residents"),Looks.Num(),5);
        TSet<FName> Trees,Kinds;
        for (auto* T : Actors<ATownAppleTree>(World))
        {
            Test->TestTrue(TEXT("Unique tree identifier"),!T->TreeId.IsNone() && !Trees.Contains(T->TreeId));
            Trees.Add(T->TreeId);
            Kinds.Add(T->Kind);
            const auto* Spec=TownItems::Find(T->Kind);
            Test->TestTrue(T->TreeId.ToString()+TEXT(" wears its own fruit and crown"),Spec && TownItems::IsFruit(T->Kind) && T->Fruit.Num()==3 &&
                T->Fruit[0]->GetStaticMesh() && T->Fruit[0]->GetStaticMesh()->GetName()==TEXT("SM_")+Spec->Art.ToString() && T->Model->GetStaticMesh() &&
                T->Model->GetStaticMesh()->GetName()==(T->Kind==TownItems::Apple ? FString(TEXT("SM_OrchardTree")) : TEXT("SM_")+Spec->Art.ToString()+TEXT("Tree")));
            if (T->TreeId==TEXT("Square")) Route->Tree=T;
        }
        for (const auto& Spec : TownItems::Catalog())
            if (TownItems::IsFruit(Spec.Id)) Test->TestTrue(Spec.Id.ToString()+TEXT(" grows on the island"),Kinds.Contains(Spec.Id));
        for (auto* Water : Actors<ATownPond>(World)) Route->Pond=Water;
        if (!Route->Tree.IsValid() || !Route->Pond.IsValid()) { Test->AddError(TEXT("Orchard not populated")); return true; }
        for (const TCHAR* Name : {TEXT("Bag"),TEXT("Bite"),TEXT("Cast"),TEXT("Catch"),TEXT("Chat"),TEXT("Equip"),
            TEXT("Full"),TEXT("Land"),TEXT("Leaves"),TEXT("Pickup"),TEXT("Sort"),TEXT("Splash"),TEXT("Step")})
            Test->TestTrue(*FString::Printf(TEXT("Sound available %s"),Name),Audio->HasSound(Name));
        FHitResult Hit;
        const FVector Top = Route->Tree->GetActorLocation()+FVector(0,0,229);
        Test->TestTrue(TEXT("Tree hover from afar"),World->LineTraceSingleByChannel(Hit,Top-FVector(550,0,-125),Top,ECC_Camera)
            && Hit.GetActor()==Route->Tree.Get());
        User->SetActorLocation(FVector(15,-248,90));
        Test->TestTrue(TEXT("Close to tree"),Manager->FindNearest(User)==Route->Tree->Point);
        Input(EKeys::F,IE_Pressed);
        return Wait(.08f);
    }
    case 1:
    {
        Input(EKeys::F,IE_Released);
        if (!Test->TestEqual(TEXT("F shakes three apples loose"),Drops().Num(),3)) return true;
        Test->TestFalse(TEXT("Picked tree is on cooldown"),Tree->IsRipe());
        for (UStaticMeshComponent* Fruit : Tree->Fruit) Test->TestFalse(TEXT("Branch empty"),Fruit->IsVisible());
        for (auto* Drop : Drops())
        {
            Test->TestFalse(TEXT("Airborne apple unavailable"),Drop->Point->bEnabled);
            Test->TestEqual(TEXT("Apple ID"),Drop->ItemId(),TownItems::Apple);
        }
        Press(User);
        Test->TestEqual(TEXT("Repeated input cannot spawn another crop"),Drops().Num(),3);
        Test->TestEqual(TEXT("No pickup in flight"),Bag->Count(TownItems::Apple),0);
        auto* Snapshot = Saves->Capture(User);
        Test->TestEqual(TEXT("Falling apples recorded once"),Snapshot->Island.Drops.Num(),3);
        Test->TestTrue(TEXT("Cooldown recorded by ID"),Snapshot->Island.FruitTimers.FindRef(TEXT("Square"))>0);
        Test->TestTrue(TEXT("Serialize orchard"),UGameplayStatics::SaveGameToMemory(Snapshot,Route->Bytes));
        return Wait(1.55f);
    }
    case 2:
    {
        for (auto* Drop : Drops())
        {
            Test->TestTrue(TEXT("Pickup armed after landing"),Drop->Point->bEnabled);
            Test->TestTrue(TEXT("Lands at save location"),Drop->RestLocation().Equals(Drop->GetActorLocation(),.1));
        }
        auto* Nearest=Manager->FindNearest(User);
        if (!Test->TestTrue(TEXT("F prioritizes ground items"),Nearest && Nearest->Action==ETownAction::Pickup)) return true;
        Input(EKeys::F,IE_Pressed);
        return Wait(.1f);
    }
    case 3:
    {
        Input(EKeys::F,IE_Released);
        Test->TestEqual(TEXT("One F gives one apple"),Bag->Count(TownItems::Apple),1);
        Test->TestEqual(TEXT("Only collected actor removed"),Drops().Num(),2);
        Press(User);
        Press(User);
        Test->TestEqual(TEXT("Three apples stacked"),Bag->GetSlot(1).Quantity,3);
        Test->TestEqual(TEXT("No leftover apples"),Drops().Num(),0);
        Test->TestFalse(TEXT("Cannot discard the tool"),Harvest->PutDown(User,0));
        Input(EKeys::I,IE_Pressed);
        return Wait(.1f);
    }
    case 4:
    {
        Input(EKeys::I,IE_Released);
        Test->TestTrue(TEXT("I opens inventory"),PC->bBagOpen);
        PC->ClickBag(FName(TEXT("Slot"),2));
        PC->ClickBag(TEXT("Move"));
        PC->ClickBag(FName(TEXT("Slot"),20));
        Test->TestEqual(TEXT("Move via HUD buttons"),Bag->GetSlot(19).Quantity,3);
        PC->ClickBag(TEXT("Action"));
        Test->TestEqual(TEXT("Put down exactly one"),Bag->GetSlot(19).Quantity,2);
        Test->TestEqual(TEXT("One dropped item"),Drops().Num(),1);
        PC->ClickBag(TEXT("Sort"));
        Test->TestEqual(TEXT("Sort via HUD"),Bag->GetSlot(1).Quantity,2);
        PC->ClickBag(TEXT("Bag"));
        Test->TestTrue(TEXT("Fill remaining space"),Bag->TryAdd(TownItems::Apple,188));
        return Wait(1.2f);
    }
    case 5:
    {
        Press(User);
        Test->TestEqual(TEXT("Full bag preserves contents"),Bag->Count(TownItems::Apple),190);
        if (!Test->TestEqual(TEXT("Full bag leaves the item"),Drops().Num(),1)) return true;
        auto* Drop = Drops()[0];
        Test->TestTrue(TEXT("Full bag releases pickup lock"),Drop->Point->bEnabled);
        auto* Resident = World->SpawnActor<ATownNPCCharacter>(FVector(800,1100,95),FRotator::ZeroRotator);
        if (!Test->TestNotNull(TEXT("NPC participant"),Resident)) return true;
        Resident->SetActorLocation(Drop->GetActorLocation()+FVector(0,-58,75));
        Press(Resident);
        Test->TestEqual(TEXT("NPC uses the same pickup ability"),Resident->Inventory->Count(TownItems::Apple),1);
        Test->TestEqual(TEXT("No duplicate"),Drops().Num(),0);
        Resident->Destroy();
        auto* Snapshot = Cast<UTownOrchardSave>(UGameplayStatics::LoadGameFromMemory(Route->Bytes));
        if (!Test->TestNotNull(TEXT("Deserialize"),Snapshot)) return true;
        Test->TestTrue(TEXT("Restore world and inventory"),Saves->Restore(User,Snapshot));
        Test->TestTrue(TEXT("Reload same record"),Saves->Restore(User,Snapshot));
        Test->TestEqual(TEXT("No duplicates after loading twice"),Drops().Num(),3);
        Test->TestEqual(TEXT("Inventory matches snapshot"),Bag->Count(TownItems::Apple),0);
        Test->TestFalse(TEXT("Picking up under regrowing tree is safe"),Tree->IsRipe());
        Snapshot->Personal.Bag[0].Quantity=-1;
        Test->TestFalse(TEXT("Reject corrupt bag"),Saves->Restore(User,Snapshot));
        Test->TestEqual(TEXT("Roll back any provisional spawns"),Drops().Num(),3);
        Test->TestEqual(TEXT("Unchanged tool"),Bag->Count(TownItems::Rod),1);
        Press(User); Press(User); Press(User);
        Test->TestEqual(TEXT("Recover restored fruit"),Bag->Count(TownItems::Apple),3);
        Tree->SetRemaining(.12f);
        User->SetActorLocation(Pond->GetActorLocation()+FVector(-85,-303,90));
        Test->TestTrue(TEXT("Fishing needs rod"),Manager->CheckInteraction(User,Pond->Point)==ETownInteractionResult::NeedsRod);
        Test->TestTrue(TEXT("Show the bag shortcut at the water"),Manager->NeedsRodHint(User));
        PC->ClickBag(TEXT("Bag")); PC->ClickBag(TEXT("Action"));
        Test->TestTrue(TEXT("Equip rod and close bag"),PC->HasRod() && !PC->bBagOpen);
        Test->TestFalse(TEXT("Hide the shortcut while equipped"),Manager->NeedsRodHint(User));
        Test->TestTrue(TEXT("Shore in range"),Manager->FindNearest(User)==Pond->Point);
        Pond->Point->BiteDelay=.65f;
        Press(User); Press(User); Press(User);
        Test->TestTrue(TEXT("No early reel"),ASC->HasMatchingGameplayTag(TownTags::Fishing) && FishCount()==0);
        Test->TestEqual(TEXT("Only one bobber"),Lines(),1);
        Input(EKeys::S,IE_Pressed);
        return Wait(.1f);
    }
    case 6:
        Input(EKeys::S,IE_Released);
        Test->TestNull(TEXT("Movement cancels fishing"),Manager->ActivePoint(User));
        Test->TestEqual(TEXT("No stranded line"),Lines(),0);
        return Wait(.85f);
    case 7:
        Test->TestTrue(TEXT("Branch regrows"),Tree->IsRipe());
        for (UStaticMeshComponent* Part : Tree->Fruit) Test->TestTrue(TEXT("Fruit visible again"),Part->IsVisible());
        Test->TestTrue(TEXT("No previous timer or reward"),!Manager->HasBite(User) && !FishCount());
        User->SetActorLocation(Pond->GetActorLocation()+FVector(-85,-303,90));
        Press(User); Press(User);
        return Wait(.88f);
    case 8:
    {
        Test->TestTrue(TEXT("Fish has bitten"),Manager->HasBite(User));
        Press(User);
        Test->TestEqual(TEXT("Catch deposited on reel"),FishCount(),1);
        Test->TestTrue(TEXT("Result stage"),ASC->HasMatchingGameplayTag(TownTags::Finished));
        Press(User);
        Test->TestEqual(TEXT("Closing does not pay twice"),FishCount(),1);
        auto* Record=Saves->Capture(User);
        Test->TestTrue(TEXT("Equipment included"),Record->Personal.bRodEquipped);
        Test->TestTrue(TEXT("Serialize catch and equipped rod"),UGameplayStatics::SaveGameToMemory(Record,Route->Bytes));
        const FString Scratch=TEXT("OrchardPIE_")+FGuid::NewGuid().ToString(EGuidFormats::Digits);
        if (!UGameplayStatics::DoesSaveGameExist(Scratch,0) &&
            Test->TestTrue(TEXT("Write isolated save file"),UGameplayStatics::SaveGameToSlot(Record,Scratch,0)))
        {
            const auto* Read=Cast<UTownOrchardSave>(UGameplayStatics::LoadGameFromSlot(Scratch,0));
            Test->TestTrue(TEXT("Disk round trip retains items and equipment"),
                Read && Read->Version==Record->Version && Read->Personal.Bag==Record->Personal.Bag && Read->Personal.bRodEquipped);
            Test->TestTrue(TEXT("Release scratch profile"),UGameplayStatics::DeleteGameInSlot(Scratch,0));
        }
        Test->TestTrue(TEXT("Remove fish to fill all slots"),Bag->RemoveAt(2));
        Test->TestTrue(TEXT("Fill bag with fruit"),Bag->TryAdd(TownItems::Apple,187));
        Press(User); Press(User);
        return Wait(1.15f);
    }
    case 9:
    {
        Press(User); Press(User);
        Test->TestEqual(TEXT("Catch cannot replace an existing item"),FishCount(),0);
        if (!Test->TestEqual(TEXT("Full bag puts the fish on land"),Drops().Num(),1)) return true;
        Test->TestTrue(TEXT("Dropped item has a species"),Drops()[0]->ItemId().ToString().StartsWith(TEXT("Fish.")));
        Test->TestEqual(TEXT("No orphaned line after catch"),Lines(),0);
        Manager->ToggleRod(User);
        auto* Record=Cast<UTownOrchardSave>(UGameplayStatics::LoadGameFromMemory(Route->Bytes));
        Test->TestTrue(TEXT("Restore catch record"),Saves->Restore(User,Record));
        Test->TestTrue(TEXT("Same slots, species and equipment after loading"),
            Record && Bag->Snapshot()==Record->Personal.Bag && PC->HasRod() && FishCount()==1 && Drops().IsEmpty());
        Press(User); Press(User);
        Pond->Destroy();
        Test->TestNull(TEXT("Removed pond closes session"),Manager->ActivePoint(User));
        Test->TestEqual(TEXT("Removed pond cleans up line"),Lines(),0);
        return true;
    }
    default: return true;
    }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTownOrchardTest,"SubProject.Inventory.OrchardPIE",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FTownOrchardTest::RunTest(const FString& Parameters)
{
    FAutomationEditorCommonUtils::LoadMap(FPaths::ProjectContentDir()/TEXT("SubProject/Town/Orchard/L_Orchard.umap"));
    ADD_LATENT_AUTOMATION_COMMAND(FStartPIECommand(false));
    ADD_LATENT_AUTOMATION_COMMAND(FTownOrchardRoute(this,MakeShared<OrchardTest::FRoute>()));
    ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
    return true;
}
#endif
