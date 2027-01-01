#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
#include "AbilitySystemComponent.h"
#include "Core/GAS/TownInteractAbility.h"
#include "Core/Interaction/TownFieldTools.h"
#include "Core/Interaction/TownInteractionSubsystem.h"
#include "Core/Inventory/TownInventoryComponent.h"
#include "Core/Inventory/TownStorageComponent.h"
#include "Editor.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/AutomationTest.h"
#include "Object/Building/TownDoor.h"
#include "Player/Catalog/TownCatalogView.h"
#include "Player/Catalog/TownFurnitureBookComponent.h"
#include "Player/Character/TownPlayerCharacter.h"
#include "Player/Decoration/TownDecorator.h"
#include "Player/Input/TownController.h"
#include "Player/Phone/TownPhoneView.h"
#include "Tests/AutomationEditorCommon.h"
#include "Town/Decoration/TownDecorationSubsystem.h"
#include "Town/Housing/TownRoomSubsystem.h"
#include "Town/Housing/TownStorageSubsystem.h"
#include "Town/Save/TownOrchardSave.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTownStorageRulesTest,"SubProject.Phone.Storage",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FTownStorageRulesTest::RunTest(const FString& Parameters)
{
    using namespace TownItems;
    auto* Storage=NewObject<UTownStorageComponent>();
    int32 Changes=0;
    Storage->OnChanged.AddLambda([&]{ ++Changes; });
    TestTrue(TEXT("Tools and unknown things stay out"),!Storage->TryAdd(Rod) && !Storage->TryAdd(TEXT("Furniture.None")) && !Storage->TryAdd(Apple,0) && !Changes);
    TestTrue(TEXT("One entry beyond the bag's stack"),Storage->TryAdd(Bed,40) && Storage->TryAdd(Apple,25) && Storage->TryAdd(Apple,5) &&
        Storage->Snapshot().Num()==2 && Storage->Count(Apple)==30 && Storage->Total()==70);
    TestTrue(TEXT("Catalog order"),Storage->Snapshot()[0].Item==Apple);
    const auto Before=Storage->Snapshot();
    TestTrue(TEXT("Too many changes nothing"),!Storage->TryAdd(Apple,UTownStorageComponent::Capacity) && !Storage->TryRemove(Apple,31) &&
        !Storage->TryRemove(Koi) && Storage->Snapshot()==Before && Changes==3);
    TestTrue(TEXT("The last one leaves no entry"),Storage->TryRemove(Apple,30) && Storage->Snapshot().Num()==1);
    using C=UTownStorageComponent;
    TestTrue(TEXT("Broken records"),!C::IsValidSnapshot({{Rod,1}}) && !C::IsValidSnapshot({{Apple,0}}) && !C::IsValidSnapshot({{Apple,1},{Apple,1}}) &&
        !C::IsValidSnapshot({{Apple,C::Capacity},{Bed,1}}) && C::IsValidSnapshot(Before));
    auto* Book=NewObject<UTownFurnitureBookComponent>();
    TestTrue(TEXT("Finds are counted apart from furniture"),!Book->Discover(Rod) && Book->Discover(Pear) && Book->Discover(FossilEgg) && Book->Discover(Bed) &&
        !Book->Discover(Pear) && Book->Count()==1 && Book->CountFinds()==2 && Book->CountFinds(TEXT("Fruit"))==1 &&
        Book->LatestDiscovery()==Bed && Book->Snapshot().Num()==1);
    TestTrue(TEXT("Broken find records"),!Book->Restore({Bed},{Bed}) && !Book->Restore({Bed},{Pear,Pear}) && Book->CountFinds()==2);
    int32 Sum=0;
    for (const FName Chapter : UTownCatalogView::Chapters())
    {
        const int32 Kinds=Chapter==TEXT("Furniture") ? Furniture().Num() : UTownFurnitureBookComponent::Finds(Chapter).Num();
        TestTrue(Chapter.ToString()+TEXT(" has pages"),Kinds>0 && !UTownCatalogView::ChapterName(Chapter).IsEmpty());
        Sum+=Kinds;
    }
    TestEqual(TEXT("Everything but the rod is in one chapter"),Sum,TownItems::Catalog().Num()-1);
    return true;
}

DEFINE_LATENT_AUTOMATION_COMMAND_THREE_PARAMETER(FTownPhoneRoute,FAutomationTestBase*,Test,TSharedRef<int32>,Step,double,Deadline);

bool FTownPhoneRoute::Update()
{
    using namespace TownItems;
    using E=ETownEditResult;
    if (FPlatformTime::Seconds()>Deadline) { Test->AddError(FString::Printf(TEXT("Phone PIE timeout at %d"),*Step)); return true; }
    UWorld* World=GEditor->PlayWorld;
    if (!World || !World->HasBegunPlay() || World->GetTimeSeconds()<.35f) return false;
    auto* PC=Cast<ATownController>(World->GetFirstPlayerController());
    auto* Player=PC ? PC->GetPawn<ATownPlayerCharacter>() : nullptr;
    if (!Test->TestNotNull(TEXT("Player"),Player)) return true;
    auto* Phone=PC->Phone();
    auto* Bag=Player->Inventory.Get();
    auto* Storage=Player->Storage.Get();
    auto* Book=Player->FurnitureBook.Get();
    auto* Layout=World->GetSubsystem<UTownDecorationSubsystem>();
    auto* Rooms=World->GetSubsystem<UTownRoomSubsystem>();
    auto* Saves=World->GetSubsystem<UTownOrchardSaveSubsystem>();
    const auto App=[&](ETownPhoneApp Id){ PC->ClickBag(FName(TEXT("PhoneApp"),int32(Id)+1)); };
    const auto Slot=[&](FName Item){ return FName(TEXT("PhoneSlot"),Bag->FindSlot(Item)+1); };
    const auto Kind=[&](FName Item){ return FName(TEXT("PhoneKind"),int32(Find(Item)-TownItems::Catalog().GetData())+1); };
    if (*Step==0)
    {
        PC->TogglePhone();
        Test->TestTrue(TEXT("P opens the phone"),PC->IsOnPhone() && Phone->Page()==ETownPhonePage::Home && Phone->Apps().Contains(ETownPhoneApp::Gifts));
        for (const int32 Tool : {0,1,2,3,3})
        {
            auto* ASC=Player->GetAbilitySystemComponent();
            const int32 Before=TownFieldTools::Equipped(*ASC);
            PC->ClickBag(FName(TEXT("PhoneTool"),Tool+1));
            Test->TestEqual(TEXT("Exactly one tool or none"),TownFieldTools::Equipped(*ASC),Before==Tool ? INDEX_NONE : Tool);
            Test->TestFalse(TEXT("Tool closes phone"),PC->IsOnPhone());
            PC->TogglePhone();
        }
        Test->TestTrue(TEXT("Rod still in bag"),Bag->Count(Rod)==1 && !PC->HasRod());
        App(ETownPhoneApp::Gifts);
        Test->TestTrue(TEXT("The parcel leaves the phone once it is empty"),Saves->PendingGifts()==0 && Bag->Count(Bed)==8 && !Phone->Apps().Contains(ETownPhoneApp::Gifts));
        Bag->TryAdd(Peach,3);
        App(ETownPhoneApp::Book);
        auto* View=PC->CatalogView();
        Test->TestTrue(TEXT("The book opens over the phone"),PC->IsReadingCatalog() && PC->IsOnPhone() && View->ShowsFurniture());
        PC->ClickBag(FName(TEXT("CatalogChapter"),2));
        PC->ClickBag(FName(TEXT("CatalogFind"),UTownFurnitureBookComponent::Finds().Find(Peach)+1));
        Test->TestTrue(TEXT("Picked fruit is in the book"),View->Selected()==Peach && Book->Knows(Peach) && !Book->Knows(Pear) && Book->CountFinds()==1);
        const auto Held=Bag->Snapshot();
        PC->ClickBag(FName(TEXT("CatalogPlace"),1));
        PC->ClickBag(FName(TEXT("CatalogOrder"),1));
        Test->TestTrue(TEXT("No furniture actions on a fruit"),!PC->IsDecorating() && !View->Confirming() && Bag->Snapshot()==Held);
        PC->ClickBag(FName(TEXT("CatalogChapter"),1));
        PC->ClickBag(TEXT("CatalogClose"));
        Test->TestTrue(TEXT("Closing the book returns to the phone"),!PC->IsReadingCatalog() && PC->IsOnPhone());
        App(ETownPhoneApp::Storage);
        PC->ClickBag(Slot(Bed));
        PC->ClickBag(TEXT("PhoneMoveAll"));
        PC->ClickBag(TEXT("PhoneTidy"));
        Test->TestTrue(TEXT("Nothing moves away from home"),Phone->Page()==ETownPhonePage::Storage && Storage->Total()==0 && Bag->Snapshot()==Held);
        PC->ClickBag(TEXT("PhoneBack"));
        App(ETownPhoneApp::Bag);
        Test->TestTrue(TEXT("The bag app is the I key"),PC->bBagOpen && !PC->IsOnPhone());
        PC->TogglePhone();
        Test->TestTrue(TEXT("One screen at a time"),!PC->bBagOpen && PC->IsOnPhone());
        App(ETownPhoneApp::Decorate);
        Test->TestTrue(TEXT("Decorate the island"),PC->IsDecorating() && !PC->IsOnPhone() && PC->Decorator()->Tray().Num()==9);
        PC->TogglePhone();
        Test->TestTrue(TEXT("The phone ends editing"),!PC->IsDecorating() && PC->IsOnPhone());
        PC->TogglePhone();
        // Even with something in the storage, the island is furnished from the bag alone.
        Storage->TryAdd(Keyboard,2);
        Test->TestTrue(TEXT("The island cannot reach the storage"),Layout->Available(Player,Keyboard)==0 &&
            Layout->Place(Player,INDEX_NONE,{Keyboard,{57,50},0})==E::Missing && Storage->Count(Keyboard)==2);
        for (TActorIterator<ATownDoor> It(World);It;++It)
            if (It->Address==UTownStorageSubsystem::Home && !It->bExit)
                Player->SetActorLocation(It->Landing(),false,nullptr,ETeleportType::TeleportPhysics);
        Test->TestTrue(TEXT("Go home"),Player->GetAbilitySystemComponent()->TryActivateAbilityByClass(UTownInteractAbility::StaticClass()));
        ++*Step;
        return false;
    }
    if (Rooms->IsChangingRooms() || Rooms->CurrentAddress()!=UTownStorageSubsystem::Home || !Layout->IsAvailable()) return false;
    auto* Mode=PC->Decorator();
    PC->TogglePhone();
    App(ETownPhoneApp::Storage);
    PC->ClickBag(Slot(Bed));
    PC->ClickBag(TEXT("PhoneMoveOne"));
    Test->TestTrue(TEXT("One away"),Bag->Count(Bed)==7 && Storage->Count(Bed)==1);
    PC->ClickBag(Slot(Bed));
    Test->TestTrue(TEXT("The second click moves the stack"),Bag->Count(Bed)==0 && Storage->Count(Bed)==8);
    PC->ClickBag(Slot(Rod));
    PC->ClickBag(TEXT("PhoneMoveAll"));
    Test->TestTrue(TEXT("The rod stays"),Bag->Count(Rod)==1 && Storage->Count(Rod)==0);
    PC->ClickBag(TEXT("PhoneTidy"));
    Test->TestTrue(TEXT("All furniture at once"),Bag->Count(Sofa)==0 && Storage->Count(Sofa)==8 && Storage->Count(Fence)==30 && Bag->Count(Peach)==3);
    PC->ClickBag(FName(TEXT("PhoneFilter"),int32(ETownShelfFilter::Finds)+1));
    Test->TestTrue(TEXT("Hidden kinds cannot be clicked"),Phone->Kinds().IsEmpty() && (PC->ClickBag(Kind(Bed)),Phone->Kept().IsNone()));
    PC->ClickBag(FName(TEXT("PhoneFilter"),1));
    PC->ClickBag(Kind(Fence));
    PC->ClickBag(TEXT("PhoneMoveAll"));
    Test->TestTrue(TEXT("A stack comes back"),Bag->Count(Fence)==FMath::Min(30,Find(Fence)->StackLimit) && Bag->Count(Fence)+Storage->Count(Fence)==30);
    const auto Room=Bag->Snapshot();
    Bag->TryAdd(Apple,10*(UTownInventoryComponent::Capacity-Bag->OccupiedSlots()));
    PC->ClickBag(Kind(Sofa));
    PC->ClickBag(TEXT("PhoneMoveOne"));
    Test->TestTrue(TEXT("A full bag keeps it on the shelf"),Bag->Count(Sofa)==0 && Storage->Count(Sofa)==8);

    // Furnishing the room uses both.
    PC->ClickBag(TEXT("PhoneBack"));
    App(ETownPhoneApp::Decorate);
    Test->TestTrue(TEXT("The tray offers both"),PC->IsDecorating() && Mode->Tray().Contains(Bed) && Mode->Tray().Contains(Fence) && !Mode->Tray().Contains(Oven));
    PC->ClickBag(FName(TEXT("TraySource"),2));
    Test->TestTrue(TEXT("Only the bag"),!Mode->Tray().Contains(Bed) && Mode->Tray().Contains(Fence));
    PC->ClickBag(FName(TEXT("TraySource"),3));
    Test->TestTrue(TEXT("Only the storage"),Mode->Tray().Contains(Bed));
    Test->TestTrue(TEXT("Choose from the storage"),Mode->UseFurniture(Bed) && Mode->Item()==Bed);
    Test->TestTrue(TEXT("Straight from the storage"),Layout->Place(Player,INDEX_NONE,{Bed,{0,0},0})==E::Ok && Storage->Count(Bed)==7);
    Test->TestTrue(TEXT("Refused pieces cost nothing"),Layout->Place(Player,INDEX_NONE,{Bed,{0,0},0})==E::Occupied && Storage->Count(Bed)==7);
    Test->TestTrue(TEXT("A full bag hands it to the storage"),Layout->Take(Player,{0,0})==E::Ok && Storage->Count(Bed)==8 && Bag->Count(Bed)==0);
    Test->TestTrue(TEXT("Otherwise the bag gets it"),Bag->Restore(Room) && Layout->Place(Player,INDEX_NONE,{Bed,{0,0},0})==E::Ok &&
        Layout->Take(Player,{0,0})==E::Ok && Storage->Count(Bed)==7 && Bag->Count(Bed)==1);
    Mode->Finish();

    auto* Record=Saves->Capture(Player);
    TArray<uint8> Bytes;
    UGameplayStatics::SaveGameToMemory(Record,Bytes);
    auto* Read=Cast<UTownOrchardSave>(UGameplayStatics::LoadGameFromMemory(Bytes));
    if (!Test->TestTrue(TEXT("Saved"),Read && Read->Version==UTownOrchardSave::CurrentVersion && Read->Personal.Storage==Storage->Snapshot() && Read->Personal.DiscoveredFinds.Contains(Peach))) return true;
    const auto Kept=Storage->Snapshot();
    World->GetSubsystem<UTownInteractionSubsystem>()->ToggleTool(Player,2);
    Storage->Restore({});
    Book->Restore({});
    Test->TestTrue(TEXT("Reloaded"),Saves->Restore(Player,Read) && Storage->Snapshot()==Kept && Book->Knows(Peach) && Book->Knows(Keyboard));
    Test->TestEqual(TEXT("Trial equipment cleared on restore"),TownFieldTools::Equipped(*Player->GetAbilitySystemComponent()),INDEX_NONE);
    Read->Personal.Storage.Add({Rod,1});
    Test->TestTrue(TEXT("Broken storage refused before any change"),!Saves->Restore(Player,Read) && Storage->Snapshot()==Kept);
    Read->Personal.Storage.Reset();
    Read->Personal.DiscoveredFinds.Reset();
    Read->SetVersion(9);
    Read->Island.Museum={Koi};
    Test->TestTrue(TEXT("Older files prove finds from the bag and the museum"),Saves->Restore(Player,Read) && Storage->Total()==0 &&
        Book->Knows(Koi) && Book->Knows(Peach) && !Book->Knows(Carp));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTownPhonePIETest,"SubProject.Phone.RoutePIE",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FTownPhonePIETest::RunTest(const FString& Parameters)
{
    FAutomationEditorCommonUtils::LoadMap(FPaths::ProjectContentDir()/TEXT("SubProject/Town/Orchard/L_Orchard.umap"));
    ADD_LATENT_AUTOMATION_COMMAND(FStartPIECommand(false));
    ADD_LATENT_AUTOMATION_COMMAND(FTownPhoneRoute(this,MakeShared<int32>(0),FPlatformTime::Seconds()+60.));
    ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
    return true;
}
#endif
