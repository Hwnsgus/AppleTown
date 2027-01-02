#include "NPC/Service/TownServiceManager.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
#include "AbilitySystemComponent.h"
#include "Business/Startup/TownBusinessComponent.h"
#include "Business/Startup/TownBusinessSubsystem.h"
#include "Business/Startup/TownTrades.h"
#include "Core/GAS/TownInteractAbility.h"
#include "Core/Interaction/TownInteractionPoint.h"
#include "Core/Interaction/TownInteractionSubsystem.h"
#include "Core/Inventory/TownInventoryComponent.h"
#include "Core/Wallet/TownWalletComponent.h"
#include "Editor.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/AutomationTest.h"
#include "NPC/Personality/TownResidentData.h"
#include "NPC/TownNeighborSubsystem.h"
#include "Object/Building/TownDoor.h"
#include "Player/Character/TownPlayerCharacter.h"
#include "Player/Input/TownController.h"
#include "Player/UI/TownNameField.h"
#include "Player/Visiting/TownServiceVisit.h"
#include "Tests/AutomationEditorCommon.h"
#include "Town/Decoration/TownDecorationSubsystem.h"
#include "Town/Environment/TownGrid.h"
#include "Town/Housing/TownLoanComponent.h"
#include "Town/Housing/TownLoanSubsystem.h"
#include "Town/Housing/TownRoomSubsystem.h"
#include "Town/Museum/TownExhibit.h"
#include "Town/Museum/TownMuseumSubsystem.h"
#include "Town/Save/TownOrchardSave.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTownServiceRulesTest,"SubProject.Service.Rules",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FTownServiceRulesTest::RunTest(const FString& Parameters)
{
    auto* Loan=NewObject<UTownLoanComponent>();
    TestTrue(TEXT("Only real repayments"),Loan->Owed()==UTownLoanComponent::Principal && !Loan->Reduce(0) && !Loan->Reduce(-5) &&
        !Loan->Reduce(UTownLoanComponent::Principal+1) && Loan->Reduce(100) && Loan->Owed()==UTownLoanComponent::Principal-100);
    TestTrue(TEXT("Never below zero"),!Loan->Restore(-1) && !Loan->Restore(UTownLoanComponent::Principal+1) && Loan->Restore(0) && !Loan->Reduce(1));
    const auto Wanted=UTownMuseumSubsystem::Wanted();
    TestTrue(TEXT("Everything found in nature"),Wanted.Num()==56 && Wanted.Contains(TownItems::Shell) && !Wanted.Contains(TownItems::Plank) &&
        !Wanted.Contains(TownItems::Rod) && !Wanted.Contains(TownItems::Chair));
    TestTrue(TEXT("Broken collections refused"),UTownMuseumSubsystem::IsValidSnapshot(Wanted) &&
        !UTownMuseumSubsystem::IsValidSnapshot({TownItems::Apple,TownItems::Apple}) && !UTownMuseumSubsystem::IsValidSnapshot({TownItems::Cloth}));
    return true;
}

namespace TownServiceTest
{
struct FVisit
{
    double Deadline=FPlatformTime::Seconds()+90;
    double Next=.4;
    int32 Phase=0;
    int32 Room=0;
};
}

DEFINE_LATENT_AUTOMATION_COMMAND_TWO_PARAMETER(FTownServiceRoute,FAutomationTestBase*,Test,TSharedPtr<TownServiceTest::FVisit>,Visit);

bool FTownServiceRoute::Update()
{
    using P=ETownServicePage;
    if (FPlatformTime::Seconds()>Visit->Deadline)
    {
        Test->AddError(FString::Printf(TEXT("Services timed out in phase %d"),Visit->Phase));
        return true;
    }
    UWorld* World=GEditor->PlayWorld;
    if (!World || !World->HasBegunPlay() || World->GetTimeSeconds()<Visit->Next) return false;
    auto* PC=Cast<ATownController>(World->GetFirstPlayerController());
    auto* Player=PC ? PC->GetPawn<ATownPlayerCharacter>() : nullptr;
    if (!Test->TestNotNull(TEXT("Player"),Player)) return true;
    auto* Rooms=World->GetSubsystem<UTownRoomSubsystem>();
    auto* Actions=World->GetSubsystem<UTownInteractionSubsystem>();
    auto* Layout=World->GetSubsystem<UTownDecorationSubsystem>();
    auto* Museum=World->GetSubsystem<UTownMuseumSubsystem>();
    auto* Saves=World->GetSubsystem<UTownOrchardSaveSubsystem>();
    auto* Talk=PC->GetLocalPlayer()->GetSubsystem<UTownServiceVisit>();
    auto* Field=PC->GetLocalPlayer()->GetSubsystem<UTownNameField>();
    const auto Click=[&](const TCHAR* Name,int32 Index=-1){ PC->ClickBag(Index<0 ? FName(Name) : FName(Name,Index+1)); };
    const auto Job=[&](ETownService Kind){ Click(TEXT("SvcJob"),int32(Kind)); };
    const auto Press=[&]{ return Player->GetAbilitySystemComponent()->TryActivateAbilityByClass(UTownInteractAbility::StaticClass()); };
    const auto Find=[&](FName Id)->ATownServiceNPC*
    {
        for (TActorIterator<ATownServiceNPC> It(World);It;++It) if (It->Profile && It->Profile->Id==Id) return *It;
        return nullptr;
    };
    // Steps in front of somebody and presses F.
    const auto Meet=[&](ATownServiceNPC* NPC,float Away)
    {
        FVector Place=NPC->GetActorLocation()+NPC->GetActorForwardVector()*Away;
        Place.Z=Player->GetActorLocation().Z;
        Player->SetActorLocation(Place,false,nullptr,ETeleportType::TeleportPhysics);
        Press();
        return Actions->ActivePoint(Player)==NPC->TalkPoint;
    };
    const auto UseDoor=[&](FName Address,bool bExit)
    {
        for (TActorIterator<ATownDoor> It(World);It;++It)
        {
            if (It->bExit!=bExit || (!bExit && It->Address!=Address)) continue;
            FVector Place=It->Landing()-It->GetActorForwardVector()*(bExit ? 60. : 0.);
            Place.Z=bExit ? Player->GetActorLocation().Z : 92.;
            Player->SetActorLocation(Place,false,nullptr,ETeleportType::TeleportPhysics);
            return Press() && Rooms->IsChangingRooms();
        }
        return false;
    };
    const auto Wait=[&](float Seconds)
    {
        ++Visit->Phase;
        Visit->Next=World->GetTimeSeconds()+Seconds;
        return false;
    };
    const FName Places[]={UTownMuseumSubsystem::Hall,TEXT("Boutique"),TEXT("Office")};
    const FName Keepers[]={TEXT("Beodeul"),TEXT("Bogeul"),TEXT("Syami")};
    switch (Visit->Phase)
    {
    case 0:
    {
        Test->TestTrue(TEXT("Open moving parcel"),Saves->OfferFurniture(Player));
        Test->TestTrue(TEXT("Into the empty hall"),UseDoor(UTownBusinessSubsystem::Hall,false));
        return Wait(.3f);
    }
    case 1:
    {
        if (Rooms->IsChangingRooms() || Rooms->CurrentAddress()!=UTownBusinessSubsystem::Hall) return false;
        // Left where the counter will be, and the room is closed when the shop is founded.
        const FIntPoint Size=Layout->ActiveGrid()->Dimensions;
        Test->TestTrue(TEXT("Lamp inside"),Layout->Place(Player,Player->Inventory->FindSlot(TownItems::Lamp),{TownItems::Lamp,{Size.X/2,1},0})==ETownEditResult::Ok);
        Test->TestTrue(TEXT("Out"),UseDoor(NAME_None,true));
        return Wait(.3f);
    }
    case 2:
    {
        if (Rooms->IsChangingRooms() || !Rooms->CurrentAddress().IsNone()) return false;
        auto* Duri=Find(TEXT("Duri"));
        if (!Test->TestNotNull(TEXT("The manager stands in the village"),Duri)) return true;
        Test->TestTrue(TEXT("A Blueprint with three jobs"),!Duri->GetClass()->HasAnyClassFlags(CLASS_Native) && Duri->Services.Num()==3);
        Test->TestTrue(TEXT("Not a neighbour with a home"),World->GetSubsystem<UTownNeighborSubsystem>()->Residents().Num()==5);
        Test->TestTrue(TEXT("Nothing without a talk"),Duri->Manager->Repay(Player,100)==ETownRepayResult::Nothing &&
            Duri->Manager->Found(Player,TEXT("Cafe"),TEXT("이름"))==ETownBusinessResult::NotHere && !Duri->Manager->Decorate(Player));
        Test->TestTrue(TEXT("Talk"),Meet(Duri,110) && Talk->Page()==P::Menu && !Talk->Words().IsEmpty());
        Test->TestTrue(TEXT("Not a job of hers"),Duri->Manager->Donate(Player,TownItems::Apple)==ETownDonation::Missing);
        Job(ETownService::Museum);
        Test->TestTrue(TEXT("Still the menu"),Talk->Page()==P::Menu);

        // A name of one's own.
        const int32 Lamps=Player->Inventory->Count(TownItems::Lamp);
        auto* Plan=Player->Business.Get();
        Job(ETownService::Startup);
        Click(TEXT("SvcTrade"),1);
        Test->TestTrue(TEXT("Asked for a name"),Talk->Page()==P::Name && Field->IsOpen() && Field->Text().IsEmpty());
        Click(TEXT("SvcNamed"));
        Test->TestTrue(TEXT("Blank refused"),Talk->Page()==P::Name && Field->IsOpen());
        Field->Fill(TEXT("열두 글자보다 훨씬 더 긴 이름"));
        Click(TEXT("SvcNamed"));
        Test->TestTrue(TEXT("Too long is kept for editing"),Talk->Page()==P::Name && Field->Text().Len()>12);
        Click(TEXT("SvcIdea"),2);
        Test->TestEqual(TEXT("A suggestion fills the field"),Field->Text(),TownTrades::All()[1].Names[2]);
        Field->Fill(TEXT("  준이네 {0} 빵집 "));
        Click(TEXT("SvcRetrade"));
        Click(TEXT("SvcTrade"),1);
        Test->TestTrue(TEXT("Going back keeps the words"),Field->Text().Contains(TEXT("준이네")));
        Click(TEXT("SvcNamed"));
        Test->TestTrue(TEXT("Read back"),Talk->Page()==P::Confirm && !Field->IsOpen() && Talk->Words().ToString().Contains(TEXT("준이네 {0} 빵집")) && !Plan->IsFounded());
        Click(TEXT("SvcRename"));
        Field->Fill(TEXT("햇살 빵집"));
        Field->OnEnter.ExecuteIfBound();
        Click(TEXT("SvcFound"));
        Test->TestTrue(TEXT("Founded from the square"),Talk->Page()==P::Done && Plan->Get().Name==TEXT("햇살 빵집") && Plan->Get().Trade==TEXT("Bakery"));
        Test->TestTrue(TEXT("Furniture came back from the closed room"),Player->Inventory->Count(TownItems::Lamp)==Lamps+1 && Layout->RoomSize(UTownBusinessSubsystem::Hall)==FIntPoint::ZeroValue);
        Click(TEXT("SvcFound"));
        Test->TestTrue(TEXT("Signed once"),Talk->Page()==P::Done);

        // The house.
        auto* Loan=Player->Loan.Get();
        auto* Wallet=Player->Wallet.Get();
        Wallet->Restore(750);
        Click(TEXT("SvcMenu"));
        Job(ETownService::HomeLoan);
        Click(TEXT("SvcRepay"));
        Test->TestTrue(TEXT("No sum, no payment"),Wallet->Balance()==750 && Loan->Owed()==UTownLoanComponent::Principal);
        Click(TEXT("SvcSum"),2);
        Click(TEXT("SvcRepay"));
        Test->TestTrue(TEXT("Too much for this purse"),Wallet->Balance()==750 && Loan->Owed()==UTownLoanComponent::Principal);
        Click(TEXT("SvcSum"),1);
        Click(TEXT("SvcRepay"));
        Click(TEXT("SvcRepay"));
        Test->TestTrue(TEXT("Paid once"),Wallet->Balance()==250 && Loan->Owed()==UTownLoanComponent::Principal-500);
        Click(TEXT("SvcSum"),4);
        Click(TEXT("SvcRepay"));
        Test->TestTrue(TEXT("All of the purse"),Wallet->Balance()==0 && Loan->Owed()==UTownLoanComponent::Principal-750);
        Wallet->Restore(UTownLoanComponent::Principal*2);
        Click(TEXT("SvcSum"),4);
        Click(TEXT("SvcRepay"));
        Test->TestTrue(TEXT("Never more than the rest"),Loan->Owed()==0 && Wallet->Balance()==UTownLoanComponent::Principal+750);
        Click(TEXT("SvcSum"),0);
        Click(TEXT("SvcRepay"));
        Test->TestTrue(TEXT("Nothing left to pay"),Wallet->Balance()==UTownLoanComponent::Principal+750);

        // Building starts where the talk ends.
        Click(TEXT("SvcMenu"));
        Job(ETownService::Decorate);
        Test->TestTrue(TEXT("Ready to build"),PC->IsDecorating() && !Actions->ActivePoint(Player) && !Talk->IsOpen());
        PC->ClickBag(TEXT("Decorate"));
        Test->TestTrue(TEXT("A new talk starts over"),Meet(Duri,110) && Talk->Page()==P::Menu);
        Job(ETownService::Startup);
        Click(TEXT("SvcTrade"),0);
        Test->TestTrue(TEXT("The old name is offered"),Field->Text()==TEXT("햇살 빵집"));
        Test->TestTrue(TEXT("Leaving changes nothing"),PC->LeaveVisit() && !Talk->IsOpen() && Plan->Get().Trade==TEXT("Bakery"));
        Test->TestTrue(TEXT("Next visit"),Meet(Duri,110) && Talk->Page()==P::Menu && !Field->IsOpen());
        PC->LeaveVisit();
        return Wait(.1f);
    }
    case 3:
        if (!Test->TestTrue(TEXT("Into a public building"),UseDoor(Places[Visit->Room],false))) return true;
        return Wait(.3f);
    case 4:
    {
        if (Rooms->IsChangingRooms() || Rooms->CurrentAddress()!=Places[Visit->Room]) return false;
        Test->TestTrue(TEXT("As large as the shop"),Rooms->CurrentGrid()->Dimensions==FIntPoint(10,6));
        auto* Keeper=Find(Keepers[Visit->Room]);
        if (!Test->TestNotNull(TEXT("Somebody works here"),Keeper)) return true;
        Test->TestTrue(TEXT("Greets across the counter"),Meet(Keeper,165) && !Keeper->TalkPoint->Dialogue.IsEmpty());
        if (Visit->Room>0)
        {
            // Bogeul buys and sells. Syami only talks until there is something to do there.
            Test->TestEqual(TEXT("Work at the counter, or just a chat"),Talk->IsOpen(),Keeper->Services.Contains(ETownService::BuyClothes));
            Actions->CancelFor(Player);
        }
        else
        {
            auto* Bag=Player->Inventory.Get();
            int32 Stands=0,Shown=0;
            for (const FName Item : UTownMuseumSubsystem::Wanted())
            {
                // Fossils, and the fruit and fish that came after the hall was built only stand in the wings.
                if (UTownMuseumSubsystem::SectionOf(Item)==TEXT("Season") || UTownMuseumSubsystem::SectionOf(Item)==TEXT("Insect")) continue;
                if (UTownMuseumSubsystem::SectionOf(Item)==TEXT("Fossil") || (TownItems::IsFruit(Item) && Item!=TownItems::Apple) ||
                    (TownItems::Find(Item)->Bites && Item!=TownItems::Minnow && Item!=TownItems::Carp && Item!=TownItems::Koi)) continue;
                int32 Found=0;
                for (TActorIterator<ATownExhibit> It(World);It;++It) Found+=It->Item==Item;
                Test->TestEqual(TEXT("One stand each"),Found,1);
                Stands+=Found;
            }
            Test->TestEqual(TEXT("Eight stands"),Stands,8);
            while (Bag->FindSlot(TownItems::Koi)!=INDEX_NONE) Bag->RemoveAt(Bag->FindSlot(TownItems::Koi));
            Bag->TryAdd(TownItems::Apple,2);
            const int32 Apples=Bag->Count(TownItems::Apple);
            Job(ETownService::Museum);
            Click(TEXT("SvcGive"),UTownMuseumSubsystem::Wanted().Find(TownItems::Koi));
            Click(TEXT("SvcGive"),0);
            Click(TEXT("SvcGive"),0);
            Test->TestTrue(TEXT("One apple, once, and no fish"),Museum->Count()==1 && Museum->Has(TownItems::Apple) && Bag->Count(TownItems::Apple)==Apples-1);
            for (TActorIterator<ATownExhibit> It(World);It;++It) Shown+=It->Model->IsVisible();
            Test->TestEqual(TEXT("On its stand"),Shown,1);
            PC->LeaveVisit();
            for (TActorIterator<ATownExhibit> It(World);It;++It)
            {
                // Somebody can stand close enough to read every label.
                bool bReach=false;
                for (int32 I=0;I<16 && !bReach;++I)
                {
                    FVector Place=It->GetActorLocation()+FRotator(0,I*22.5f,0).Vector()*115.;
                    Place.Z=92;
                    Player->SetActorLocation(Place,false,nullptr,ETeleportType::TeleportPhysics);
                    bReach=FMath::Abs(Place.X-Rooms->CurrentGrid()->GetActorLocation().X)<260. && Actions->FindNearest(Player)==It->Point;
                }
                Test->TestTrue(It->Item.ToString()+TEXT(" can be looked at"),bReach);
            }

            auto* State=Saves->Capture(Player);
            TArray<uint8> Bytes;
            UGameplayStatics::SaveGameToMemory(State,Bytes);
            auto* Read=Cast<UTownOrchardSave>(UGameplayStatics::LoadGameFromMemory(Bytes));
            if (!Test->TestTrue(TEXT("Saved"),Read && Read->Version==UTownOrchardSave::CurrentVersion && Read->Island.Loan==0 && Read->Island.Museum==TArray<FName>{TownItems::Apple})) return true;
            Player->Loan->Restore(UTownLoanComponent::Principal);
            Museum->Restore({});
            Test->TestTrue(TEXT("Round trip"),Saves->Restore(Player,Read) && Player->Loan->Owed()==0 && Museum->Has(TownItems::Apple));
            Read->Island.Loan=-1;
            Test->TestFalse(TEXT("Broken loan refused"),Saves->Restore(Player,Read));
            Read->Island.Loan=0;
            Read->Island.Museum.Add(TownItems::Rod);
            Test->TestFalse(TEXT("Broken museum refused"),Saves->Restore(Player,Read));
        }
        if (!Test->TestTrue(TEXT("Leave"),UseDoor(NAME_None,true))) return true;
        return Wait(.3f);
    }
    case 5:
        if (Rooms->IsChangingRooms() || !Rooms->CurrentAddress().IsNone()) return false;
        if (++Visit->Room<UE_ARRAY_COUNT(Places))
        {
            Visit->Phase=3;
            return false;
        }
        {
            // An older village with furniture, a path and an apple where the museum is now.
            const auto* Grid=Layout->IslandGrid();
            FVector Site=FVector::ZeroVector;
            for (TActorIterator<ATownDoor> It(World);It;++It) if (It->Address==UTownMuseumSubsystem::Hall) Site=It->GetActorLocation()+It->GetActorForwardVector()*-60.;
            FIntPoint Cell;
            Test->TestTrue(TEXT("Museum site"),Grid->WorldToCell(Site,Cell));
            auto* Old=Saves->Capture(Player);
            Old->SetVersion(7);
            Old->Island.Layout.Furniture.Add({TownItems::Chair,Cell,0});
            Old->Island.Layout.Paths.Add(Cell,ETownPath::Stone);
            Old->Island.Drops.Reset();
            auto& Drop=Old->Island.Drops.AddDefaulted_GetRef();
            Drop.Item=TownItems::Apple;
            Drop.Position=FVector(Site.X,Site.Y,16);
            Old->Island.Loan=UTownLoanComponent::Principal;
            Old->Island.Museum.Reset();
            const int32 Chairs=Player->Inventory->Count(TownItems::Chair);
            Test->TestTrue(TEXT("Version 7 upgrade"),Saves->Restore(Player,Old) && Player->Inventory->Count(TownItems::Chair)==Chairs+1 && Museum->Count()==0);
            const auto* Now=Saves->Capture(Player);
            Test->TestTrue(TEXT("The apple is outside the walls"),Now->Island.Drops.Num()==1 && FVector::Dist2D(Now->Island.Drops[0].Position,Site)>90. &&
                Layout->IslandPath(Cell)==ETownPath::Grass);
        }
        return true;
    default: return true;
    }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTownServiceTest,"SubProject.Service.RoutePIE",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FTownServiceTest::RunTest(const FString& Parameters)
{
    FAutomationEditorCommonUtils::LoadMap(FPaths::ProjectContentDir()/TEXT("SubProject/Town/Orchard/L_Orchard.umap"));
    ADD_LATENT_AUTOMATION_COMMAND(FStartPIECommand(false));
    ADD_LATENT_AUTOMATION_COMMAND(FTownServiceRoute(this,MakeShared<TownServiceTest::FVisit>()));
    ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
    return true;
}
#endif
