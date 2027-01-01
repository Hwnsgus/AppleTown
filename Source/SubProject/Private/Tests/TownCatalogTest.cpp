#include "Player/Catalog/TownFurnitureBookComponent.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
#include "AbilitySystemComponent.h"
#include "Core/Crafting/TownRecipeBookComponent.h"
#include "Core/Crafting/TownRecipes.h"
#include "Core/GAS/TownInteractAbility.h"
#include "Core/Interaction/TownInteractionSubsystem.h"
#include "Core/Inventory/TownInventoryComponent.h"
#include "Core/Wallet/TownWalletComponent.h"
#include "Editor.h"
#include "Engine/LocalPlayer.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/AutomationTest.h"
#include "NPC/Character/TownNPCCharacter.h"
#include "Object/Building/TownStall.h"
#include "Player/Catalog/TownCatalogView.h"
#include "Player/Catalog/TownFurnitureDiscoverySubsystem.h"
#include "Player/Character/TownPlayerCharacter.h"
#include "Player/Decoration/TownDecorator.h"
#include "Player/Input/TownController.h"
#include "Tests/AutomationEditorCommon.h"
#include "Town/Decoration/TownDecorationSubsystem.h"
#include "Town/Save/TownOrchardSave.h"
#include "Town/Shop/TownShopSubsystem.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTownCatalogBookTest,"SubProject.Catalog.Book",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FTownCatalogBookTest::RunTest(const FString& Parameters)
{
    using namespace TownItems;
    auto* Book=NewObject<UTownFurnitureBookComponent>();
    int32 Changes=0;
    Book->OnChanged.AddLambda([&]{ ++Changes; });
    TestTrue(TEXT("No free discoveries"),Book->Count()==0 && !Book->Discover(Rod) && !Book->Discover(NAME_None));
    TestTrue(TEXT("A repeat does not add a second page"),Book->Discover(Citrus) && !Book->Discover(Citrus) &&
        Book->Discover(Chair) && Book->Count()==2 && Book->Count(ETownFurnitureGroup::Garden)==1 && Changes==2);
    const TArray<FName> Expected{Chair,Citrus},Duplicate{Chair,Chair},Wrong{Rod},Missing{FName(TEXT("Furniture.Invalid"))};
    TestTrue(TEXT("Buying again keeps the newest discovery"),!Book->Discover(Citrus) && Book->LatestDiscovery()==Chair);
    TestTrue(TEXT("Stable ordering, atomic rejection"),Book->Snapshot()==Expected && !Book->Restore(Duplicate) &&
        !Book->Restore(Wrong) && !Book->Restore(Missing) && Book->Snapshot()==Expected && Changes==2);
    TestTrue(TEXT("Independent profile"),Book->Restore({}) && !Book->Knows(Chair) && Book->Restore(Expected) &&
        Book->Snapshot()==Expected && Book->LatestDiscovery().IsNone());
    Book->OnChanged.Clear();

    auto* Bag=NewObject<UTownInventoryComponent>();
    TArray<FName> Gains;
    Bag->OnReceived.AddLambda([&](FName Id){ Gains.Add(Id); });
    const FTownStack Payment[]={{Branch,2}};
    TestFalse(TEXT("No gains on a failed exchange"),Bag->TryExchange(Payment,{Citrus,1}));
    Bag->TryAdd(Branch,2);
    Bag->MoveStack(Bag->FindSlot(Branch),5);
    Bag->Organize();
    TestTrue(TEXT("Exactly one gain per successful insert and exchange"),Bag->TryExchange(Payment,{Chair,1}) &&
        Bag->Restore(Bag->Snapshot()) && Bag->RemoveAt(Bag->FindSlot(Chair)) && Gains==TArray<FName>{Branch,Chair});
    Bag->OnReceived.Clear();
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTownCatalogAssetsTest,"SubProject.Catalog.ArtAndCategories",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FTownCatalogAssetsTest::RunTest(const FString& Parameters)
{
    using namespace TownItems;
    const auto Items=Furniture();
    TestEqual(TEXT("91 permanent slots"),Items.Num(),91);
    TSet<FName> Unique,ArtNames;
    for (int32 I=1;I<int32(ETownFurnitureGroup::Count);++I)
    {
        const auto Section=ETownFurnitureGroup(I);
        TestFalse(TEXT("Section name"),GroupName(Section).IsEmpty());
        const auto List=Furniture(Section);
        TestEqual(TEXT("Entries per section"),List.Num(),Section==ETownFurnitureGroup::Exhibit ? 43 : 6);
        int32 Prev=INDEX_NONE;
        for (FName Id : List)
        {
            const int32 Number=Items.Find(Id);
            const auto* Spec=TownItems::Find(Id);
            if (!TestTrue(Id.ToString()+TEXT(" has a unique, stable slot"),Number>Prev && !Unique.Contains(Id) &&
                Spec && Spec->Group==Section && Spec->IsFurniture() && !ArtNames.Contains(Spec->Art))) continue;
            Unique.Add(Id);
            ArtNames.Add(Spec->Art);
            Prev=Number;
            const FString Name=Spec->Art.ToString();
            const auto* Mesh=LoadObject<UStaticMesh>(nullptr,*FString::Printf(
                TEXT("/Game/SubProject/Object/Furniture/SM_%s.SM_%s"),*Name,*Name));
            const auto* Icon=LoadObject<UTexture2D>(nullptr,*FString::Printf(
                TEXT("/Game/SubProject/Player/UI/Icons/T_%s.T_%s"),*Name,*Name));
            // NullRHI does not allocate the display texture. Check the actual imported source instead.
            TestTrue(Name+TEXT(" has an icon"),Icon && Icon->Source.GetSizeX()>0 && Icon->Source.GetSizeY()>0);
            if (!TestNotNull(Name+TEXT(" imported mesh"),Mesh)) continue;
            const auto Bounds=Mesh->GetBoundingBox();
            TestTrue(Name+TEXT(" tile bounds"),FMath::Max(FMath::Abs(Bounds.Min.X),FMath::Abs(Bounds.Max.X))<=Spec->Footprint.Y*50+.1 &&
                FMath::Max(FMath::Abs(Bounds.Min.Y),FMath::Abs(Bounds.Max.Y))<=Spec->Footprint.X*50+.1);
            TestTrue(Name+TEXT(" has a price and a recipe"),Spec->Price>0 && TownRecipes::Find(Id));
        }
    }
    TestEqual(TEXT("No unclassified items"),Unique.Num(),Items.Num());
    for (int32 Seed : {1,37,1731,32345})
    {
        TSet<FName> Rotation;
        const int32 Days=FMath::DivideAndRoundUp(Items.Num()-1,UTownShopSubsystem::DailyFurniture);
        for (int32 Day=1;Day<=Days;++Day) Rotation.Append(UTownShopSubsystem::FurnitureFor(Seed,Day));
        TestEqual(TEXT("Includes last partial page of stock"),Rotation.Num(),Items.Num()-1);
    }
    return true;
}

DEFINE_LATENT_AUTOMATION_COMMAND_TWO_PARAMETER(FTownCatalogRoute,FAutomationTestBase*,Test,double,Deadline);

bool FTownCatalogRoute::Update()
{
    using namespace TownItems;
    using E=ETownTradeResult;
    if (FPlatformTime::Seconds()>Deadline) { Test->AddError(TEXT("Catalog PIE timeout")); return true; }
    UWorld* World=GEditor->PlayWorld;
    if (!World || !World->HasBegunPlay() || World->GetTimeSeconds()<.35f) return false;
    auto* PC=Cast<ATownController>(World->GetFirstPlayerController());
    auto* Player=PC ? PC->GetPawn<ATownPlayerCharacter>() : nullptr;
    if (!Test->TestNotNull(TEXT("Local player"),Player)) return true;
    auto* Bag=Player->Inventory.Get();
    auto* Book=Player->FurnitureBook.Get();
    auto* Wallet=Player->Wallet.Get();
    auto* View=PC->CatalogView();
    auto* Shop=World->GetSubsystem<UTownShopSubsystem>();
    auto* Saves=World->GetSubsystem<UTownOrchardSaveSubsystem>();
    auto* Layout=World->GetSubsystem<UTownDecorationSubsystem>();
    auto* Discovery=World->GetSubsystem<UTownFurnitureDiscoverySubsystem>();
    auto Button=[](const TCHAR* Prefix,FName Id){ return FName(Prefix,TownItems::Furniture().Find(Id)+1); };
    auto* Fresh=Saves->Capture(Player);
    Test->TestTrue(TEXT("Fresh save starts sealed"),Book->Count()==0 && Saves->PendingGifts()==9 && Fresh->Personal.DiscoveredFurniture.IsEmpty());
    TActorIterator<ATownNPCCharacter> NPC(World);
    if (Test->TestTrue(TEXT("Has a resident"),bool(NPC)))
    {
        Discovery->Register(*NPC);
        Test->TestTrue(TEXT("NPC bag is independent"),NPC->Inventory->TryAdd(Citrus) && Book->Count()==0);
        NPC->Inventory->RemoveAt(NPC->Inventory->FindSlot(Citrus));
    }
    Discovery->Register(Player);
    Discovery->Register(Player);
    Test->TestTrue(TEXT("Recipe alone is not discovery"),Player->Recipes->Learn(TulipLight) && Book->Count()==0);
    Test->TestTrue(TEXT("No pre-order from a locked card"),Shop->Order(Player,TulipLight)==E::Closed && Wallet->Balance()==500);
    PC->ToggleCatalog();
    Test->TestTrue(TEXT("Global list"),View->IsOpen() && View->Pages()==FMath::DivideAndRoundUp(TownItems::Furniture().Num(),UTownCatalogView::PerPage));
    PC->ClickBag(FName(TEXT("CatalogGroup"),int32(ETownFurnitureGroup::Lighting)+1));
    PC->ClickBag(Button(TEXT("CatalogCard"),TulipLight));
    const int32 Position=View->Selection();
    PC->ClickBag(Button(TEXT("CatalogPlace"),TulipLight));
    Test->TestTrue(TEXT("Unknown entry cannot start editing"),View->Selected()==TulipLight && !PC->IsDecorating());
    const auto* Recipe=TownRecipes::Find(TulipLight);
    if (!Test->TestNotNull(TEXT("Tulip recipe"),Recipe)) return true;
    const auto Costs=Recipe->Cost();
    Test->TestTrue(TEXT("Missing ingredients keep card closed"),!Bag->TryExchange(Costs,{TulipLight,1}) && !Book->Knows(TulipLight));
    for (const auto& Cost : Costs) Bag->TryAdd(Cost.Item,Cost.Quantity);
    Test->TestTrue(TEXT("Craft fills the same card without changing selection"),Bag->TryExchange(Costs,{TulipLight,1}) &&
        Book->Knows(TulipLight) && Book->Count()==1 && View->Selection()==Position && View->Selected()==TulipLight);
    PC->ClickBag(Button(TEXT("CatalogOrder"),TulipLight));
    PC->ClickBag(TEXT("CatalogCancel"));
    Test->TestTrue(TEXT("Cancel order"),!View->Confirming() && Wallet->Balance()==500 && Bag->Count(TulipLight)==1);
    PC->ClickBag(Button(TEXT("CatalogOrder"),TulipLight));
    PC->ClickBag(Button(TEXT("CatalogConfirm"),TulipLight));
    PC->ClickBag(Button(TEXT("CatalogConfirm"),TulipLight));
    Test->TestTrue(TEXT("One order despite duplicate confirmation"),Bag->Count(TulipLight)==2 &&
        Wallet->Balance()==500-Find(TulipLight)->Price && Book->Count()==1);
    PC->ClickBag(Button(TEXT("CatalogPlace"),TulipLight));
    Test->TestTrue(TEXT("Pass held item to the decorator"),PC->IsDecorating() && !View->IsOpen() && PC->Decorator()->Item()==TulipLight);
    PC->ToggleCatalog();
    PC->ClickBag(TEXT("StoreFurniture"));
    Test->TestTrue(TEXT("Modal click cannot switch tools"),PC->Decorator()->Item()==TulipLight && View->IsOpen());
    PC->ToggleCatalog();
    PC->Decorator()->Finish();

    TActorIterator<ATownStall> Stall(World);
    if (!Test->TestTrue(TEXT("Stall"),bool(Stall))) return true;
    auto At=Stall->Landing();
    At.Z=92;
    Player->SetActorLocation(At,false,nullptr,ETeleportType::TeleportPhysics);
    Test->TestTrue(TEXT("Approach shop"),Player->GetAbilitySystemComponent()->TryActivateAbilityByClass(UTownInteractAbility::StaticClass()) &&
        Shop->IsTrading(Player));
    PC->ToggleCatalog();
    Test->TestFalse(TEXT("Do not cover active visit"),View->IsOpen());
    const auto& Offers=Shop->Offers(Player);
    if (!Test->TestTrue(TEXT("Has stock"),Offers.Num()>=4)) return true;
    int32 Line=0;
    while (Offers[Line].Item==TulipLight || Offers[Line].Item==Dresser) ++Line;
    const auto Goods=Offers[Line];
    Wallet->Restore(0);
    Test->TestTrue(TEXT("Browsing and poor purchases do not unlock"),Shop->Buy(Player,Line,Goods.Item)==E::Poor &&
        Shop->Order(Player,TulipLight)==E::Poor && !Book->Knows(Goods.Item));
    Wallet->Restore(5000);
    Test->TestTrue(TEXT("First market purchase"),Shop->Buy(Player,Line,Goods.Item)==E::Ok && Book->Knows(Goods.Item));
    Test->TestTrue(TEXT("Selling last copies keeps discovery"),Shop->Sell(Player,Bag->FindSlot(Goods.Item),Goods.Quantity)==E::Ok &&
        Shop->Sell(Player,Bag->FindSlot(TulipLight),2)==E::Ok && Bag->Count(Goods.Item)==0 && Book->Count()==2);
    PC->LeaveVisit();
    auto* Record=Saves->Capture(Player);
    const auto Expected=Book->Snapshot();
    TArray<uint8> Bytes;
    if (!Test->TestTrue(TEXT("Write as actual SaveGame"),UGameplayStatics::SaveGameToMemory(Record,Bytes))) return true;
    auto* Read=Cast<UTownOrchardSave>(UGameplayStatics::LoadGameFromMemory(Bytes));
    if (!Test->TestTrue(TEXT("Read current data"),Read && Read->Version==UTownOrchardSave::CurrentVersion)) return true;
    Bag->TryAdd(Apple,190);
    const int32 Before=Wallet->Balance();
    Test->TestTrue(TEXT("No room means no unlock or coin loss"),!Bag->TryAdd(Dresser) && !Book->Knows(Dresser) &&
        Shop->Order(Player,TulipLight)==E::NoSpace && Wallet->Balance()==Before);
    Test->TestFalse(TEXT("Full bag defers parcel"),Saves->OfferFurniture(Player));
    Test->TestTrue(TEXT("No pending gift counted"),Saves->PendingGifts()==9 && Book->Count()==2);
    Test->TestTrue(TEXT("Switching profiles clears discoveries"),Saves->Restore(Player,Fresh) && Book->Count()==0);
    Test->TestTrue(TEXT("Save reload after sale"),Saves->Restore(Player,Read) && Book->Snapshot()==Expected &&
        Bag->Count(Goods.Item)==0 && Shop->Offers(Player)[Line].Item==Goods.Item && Shop->Offers(Player)[Line].Stock==Goods.Stock-1);
    Read->Personal.DiscoveredFurniture.Add(Apple);
    const auto SavedBag=Bag->Snapshot();
    Test->TestTrue(TEXT("Bad book fails before mutations"),!Saves->Restore(Player,Read) && Book->Snapshot()==Expected && Bag->Snapshot()==SavedBag);
    Read->Personal.DiscoveredFurniture.Pop();
    Read->Personal.DiscoveredFurniture.Add(TulipLight);
    Test->TestFalse(TEXT("Reject duplicate discovery"),Saves->Restore(Player,Read));

    Fresh->SetVersion(6);
    Fresh->Island.Shop.Seed=1731;
    Fresh->Island.Shop.Day=1;
    Fresh->Island.Shop.Sold.Init(0,8);
    Fresh->Island.Shop.Sold[2]=1;
    Test->TestTrue(TEXT("v6 preserves the original stock without unlocking it"),
        Saves->Restore(Player,Fresh) && Book->Count()==0 && Shop->Snapshot().Display.Num()==4 &&
        Shop->Offers(Player)[2].Stock==1);
    for (FName Id : Shop->Snapshot().Display)
        Test->TestTrue(TEXT("Old stock only used the first fourteen furniture IDs"),Furniture().Find(Id)<14 && Id!=Workbench);
    Fresh->SetVersion(8);
    Fresh->Personal.Bag[1]={Keyboard,1};
    Fresh->Personal.StarterReceived.Add(Chair);
    auto& Home=Fresh->Island.Layout.Rooms.Add(TEXT("Player"));
    Home.Dimensions={6,6};
    Home.Furniture.Add({Table,{0,0},0});
    Fresh->Island.Layout.Furniture.Add({Stool,{57,50},0});
    Test->TestTrue(TEXT("Upgrade from bag, gifts, unloaded house and garden"),Saves->Restore(Player,Fresh) &&
        Book->Knows(Chair) && Book->Knows(Keyboard) && Book->Knows(Table) && Book->Knows(Stool) && Book->Count()==4 &&
        Layout->At({57,50}).Item==Stool && !Book->Knows(TulipLight));
    PC->ToggleBag();
    PC->ClickBag(TEXT("Catalog"));
    PC->ClickBag(TEXT("CatalogGifts"));
    PC->ClickBag(TEXT("CatalogGifts"));
    Test->TestTrue(TEXT("Legacy gifts never paid twice"),Book->Count()==12 && Bag->Count(Chair)==0 && Bag->Count(Fence)==30);
    PC->ClickBag(TEXT("CatalogClose"));
    Test->TestTrue(TEXT("Return to original bag"),PC->bBagOpen && !View->IsOpen());
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTownCatalogPIETest,"SubProject.Catalog.RoutePIE",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FTownCatalogPIETest::RunTest(const FString& Parameters)
{
    FAutomationEditorCommonUtils::LoadMap(FPaths::ProjectContentDir()/TEXT("SubProject/Town/Orchard/L_Orchard.umap"));
    ADD_LATENT_AUTOMATION_COMMAND(FStartPIECommand(false));
    ADD_LATENT_AUTOMATION_COMMAND(FTownCatalogRoute(this,FPlatformTime::Seconds()+60.));
    ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
    return true;
}
#endif
