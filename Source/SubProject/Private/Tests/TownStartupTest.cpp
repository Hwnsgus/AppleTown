#include "Business/Startup/TownBusinessSubsystem.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
#include "AbilitySystemComponent.h"
#include "Business/Cafe/TownCafeStockComponent.h"
#include "Business/Employment/TownHiringSubsystem.h"
#include "Business/Employment/TownStaffComponent.h"
#include "Business/Startup/TownBusinessComponent.h"
#include "Business/Startup/TownLedgerComponent.h"
#include "Business/Startup/TownServeAbility.h"
#include "Business/Startup/TownTrades.h"
#include "Core/GAS/TownInteractAbility.h"
#include "Core/Interaction/TownInteractionPoint.h"
#include "Core/Interaction/TownInteractionSubsystem.h"
#include "Core/Inventory/TownInventoryComponent.h"
#include "Core/Inventory/TownItems.h"
#include "Core/Time/TownClockSubsystem.h"
#include "Core/Wallet/TownWalletComponent.h"
#include "Editor.h"
#include "Engine/LocalPlayer.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/AutomationTest.h"
#include "NPC/Character/TownNPCCharacter.h"
#include "NPC/Personality/TownResidentData.h"
#include "NPC/Schedule/TownRoutineSubsystem.h"
#include "NPC/TownNeighborSubsystem.h"
#include "Object/Building/TownCounter.h"
#include "Object/Building/TownDoor.h"
#include "Player/Character/TownPlayerCharacter.h"
#include "Player/Friendship/TownFriendshipComponent.h"
#include "Player/Input/TownController.h"
#include "Player/Owning/TownOwnerDesk.h"
#include "Tests/AutomationEditorCommon.h"
#include "Town/Decoration/TownDecorationSubsystem.h"
#include "Town/Environment/TownGrid.h"
#include "Town/Housing/TownRoomSubsystem.h"
#include "Town/Save/TownOrchardSave.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTownStartupRulesTest,"SubProject.Startup.Rules",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FTownStartupRulesTest::RunTest(const FString& Parameters)
{
    TestTrue(TEXT("Several kinds of business"),TownTrades::All().Num()>=3);
    for (const auto& Trade : TownTrades::All())
    {
        const FString Kind=Trade.Id.ToString();
        TestTrue(Kind+TEXT(" fits the panel"),Trade.Goods.Num()==6 && Trade.Names.Num()==4);
        for (const auto& Name : Trade.Names) TestEqual(Kind+TEXT(" suggests usable names"),UTownBusinessComponent::CleanName(Name),Name);
        for (const auto& Good : Trade.Goods)
        {
            const auto* Item=TownItems::Find(Good.Icon);
            const FString Art=(Item ? Item->Art : Good.Icon).ToString();
            TestNotNull(Good.Id.ToString()+TEXT(" has a picture"),LoadObject<UTexture2D>(nullptr,*FString::Printf(TEXT("/Game/SubProject/Player/UI/Icons/T_%s.T_%s"),*Art,*Art)));
            TestTrue(Good.Id.ToString()+TEXT(" earns something"),TownTrades::FindGood(Trade.Id,Good.Id)==&Good && TownTrades::Cost(Good.Price)<Good.Price);
        }
    }

    auto* Shop=NewObject<UTownBusinessComponent>();
    TestFalse(TEXT("A shop needs a kind and a name"),Shop->Found(TEXT("Nothing"),TEXT("이름")) || Shop->Found(TEXT("Bakery"),TEXT("  ")) || Shop->IsFounded());
    TestTrue(TEXT("Any short name"),Shop->Found(TEXT("Bakery"),TEXT("  내 빵집\n ")) && Shop->Get().Name==TEXT("내 빵집") && Shop->Get().Menu.Num()==6);
    for (int32 I=0;I<5;++I) TestTrue(TEXT("Off the menu"),Shop->Toggle(TownTrades::Find(TEXT("Bakery"))->Goods[I].Id));
    TestFalse(TEXT("One thing stays on the menu"),Shop->Toggle(TEXT("Muffin")) || Shop->Toggle(TEXT("Latte")));
    TestTrue(TEXT("A new name keeps the menu"),Shop->Found(TEXT("Bakery"),TEXT("다른 이름")) && Shop->Get().Menu.Num()==1);
    auto Broken=Shop->Get();
    Broken.Menu.Add(TEXT("Latte"));
    TestFalse(TEXT("Broken plan refused"),Shop->Restore(Broken));

    auto* Book=NewObject<UTownLedgerComponent>();
    Book->Turn(1);
    TestTrue(TEXT("No sales, no wages, no debt"),Book->PayWage(80)==0 && Book->Get().Till==0);
    Book->Sell(100,40);
    TestTrue(TEXT("Wages stop at the till"),Book->PayWage(80)==60 && Book->Get().Till==0 && Book->Collect()==0);
    Book->Sell(100,40);
    Book->Turn(2);
    TestTrue(TEXT("A new page keeps the till"),Book->Get().Sales==0 && Book->Collect()==60 && Book->Collect()==0);

    auto* Staff=NewObject<UTownStaffComponent>();
    TestTrue(TEXT("Two places"),Staff->Sign(TEXT("A"),70,false) && Staff->Sign(TEXT("B"),30,true) && !Staff->Sign(TEXT("C"),10,true) && Staff->IsFull());
    TestTrue(TEXT("New terms for the same person"),Staff->Sign(TEXT("A"),30,true) && Staff->Contracts().Num()==2 && Staff->Find(TEXT("A"))->Wage==30);
    TestTrue(TEXT("Paid once a day"),Staff->MarkPaid(TEXT("A"),4) && !Staff->MarkPaid(TEXT("A"),4) && Staff->MarkPaid(TEXT("A"),5));
    TestTrue(TEXT("Ended once"),Staff->End(TEXT("A")) && !Staff->End(TEXT("A")));

    auto Before=UTownHiringSubsystem::Terms(0);
    TestTrue(TEXT("A stranger is paid in full"),!Before.bFriend && Before.Fee==300 && Before.Wage==80);
    for (int32 I=1;I<=100;++I)
    {
        const auto Now=UTownHiringSubsystem::Terms(I);
        TestTrue(TEXT("Friendship never costs more"),Now.Fee<=Before.Fee && Now.Wage<=Before.Wage && Now.Wage>0);
        TestEqual(TEXT("Friends help from 80"),Now.bFriend,I>=80);
        TestEqual(TEXT("Friends ask no fee"),Now.Fee==0,I>=80);
        Before=Now;
    }
    return true;
}

namespace TownStartupTest
{
struct FVisit
{
    double Deadline=FPlatformTime::Seconds()+140;
    double Next=.4;
    int32 Phase=0;
    int32 Sale=0;
    int32 Coins=0;
    int32 Sold=0;
    int32 Lamps=0;
};
}

DEFINE_LATENT_AUTOMATION_COMMAND_TWO_PARAMETER(FTownStartupRoute,FAutomationTestBase*,Test,TSharedPtr<TownStartupTest::FVisit>,Visit);

bool FTownStartupRoute::Update()
{
    using E=ETownBusinessResult;
    using H=ETownHiringResult;
    using S=ETownSaleStage;
    if (FPlatformTime::Seconds()>Visit->Deadline)
    {
        Test->AddError(FString::Printf(TEXT("Startup timed out in phase %d"),Visit->Phase));
        return true;
    }
    UWorld* World=GEditor->PlayWorld;
    if (!World || !World->HasBegunPlay() || World->GetTimeSeconds()<Visit->Next) return false;
    auto* PC=Cast<ATownController>(World->GetFirstPlayerController());
    auto* Player=PC ? PC->GetPawn<ATownPlayerCharacter>() : nullptr;
    if (!Test->TestNotNull(TEXT("Player"),Player)) return true;
    auto* Shop=World->GetSubsystem<UTownBusinessSubsystem>();
    auto* Hiring=World->GetSubsystem<UTownHiringSubsystem>();
    auto* Rooms=World->GetSubsystem<UTownRoomSubsystem>();
    auto* Routines=World->GetSubsystem<UTownRoutineSubsystem>();
    auto* Neighbors=World->GetSubsystem<UTownNeighborSubsystem>();
    auto* Layout=World->GetSubsystem<UTownDecorationSubsystem>();
    auto* Clock=World->GetSubsystem<UTownClockSubsystem>();
    auto* Saves=World->GetSubsystem<UTownOrchardSaveSubsystem>();
    auto* Desk=PC->GetLocalPlayer()->GetSubsystem<UTownOwnerDesk>();
    auto* Plan=Player->Business.Get();
    auto* Staff=Player->Staff.Get();
    auto* Ledger=Player->Ledger.Get();
    auto* Wallet=Player->Wallet.Get();
    const auto Who=[&](const TCHAR* Name){ return Neighbors->ResidentAt(Name); };
    const auto Click=[&](const TCHAR* Name,int32 Index=-1){ PC->ClickBag(Index<0 ? FName(Name) : FName(Name,Index+1)); };
    const auto MeetIndex=[&](const TCHAR* Name){ return Neighbors->Residents().IndexOfByKey(Who(Name)); };
    const auto Serving=[&](const ATownCharacterBase* User){ return User->GetAbilitySystemComponent()->HasMatchingGameplayTag(TownTags::Serving); };
    const auto UseDoor=[&](bool bExit)
    {
        for (TActorIterator<ATownDoor> It(World);It;++It)
        {
            if (It->bExit!=bExit || (!bExit && It->Address!=UTownBusinessSubsystem::Hall)) continue;
            // The landing inside is one step out of reach, so nobody leaves by accident.
            FVector Place=It->Landing()-It->GetActorForwardVector()*(bExit ? 60. : 0.);
            Place.Z=bExit ? Player->GetActorLocation().Z : 92.;
            Player->SetActorLocation(Place,false,nullptr,ETeleportType::TeleportPhysics);
            return Player->GetAbilitySystemComponent()->TryActivateAbilityByClass(UTownInteractAbility::StaticClass()) && Rooms->IsChangingRooms();
        }
        return false;
    };
    const auto Wait=[&](float Seconds)
    {
        ++Visit->Phase;
        Visit->Next=World->GetTimeSeconds()+Seconds;
        return false;
    };
    // The customer who was sent away first may not come back by chance and disturb the numbers.
    const auto AllHome=[&]{ for (auto* Resident : Neighbors->Residents()) Routines->Send(*Resident,ETownErrand::Home,true); };
    switch (Visit->Phase)
    {
    case 0:
        Test->TestTrue(TEXT("Open moving parcel"),Saves->OfferFurniture(Player));
        Clock->SkipTo(ETownPhase::Afternoon);
        Routines->Start();
        AllHome();
        Test->TestTrue(TEXT("Not from outside"),Shop->Open(Player)==E::NotHere);
        Click(TEXT("BizShop"));
        Test->TestTrue(TEXT("No papers outside"),Desk->Page()==ETownDeskPage::Closed);
        if (!Test->TestTrue(TEXT("Into the hall"),UseDoor(false))) return true;
        return Wait(.2f);
    case 1:
    {
        if (!Shop->IsAtShop(Player)) return false;
        Test->TestTrue(TEXT("Still empty"),!Shop->Counter() && Shop->Open(Player)==E::NotFounded);
        // Furniture stands where the counter will be.
        const FIntPoint Size=Layout->ActiveGrid()->Dimensions;
        Visit->Lamps=Player->Inventory->Count(TownItems::Lamp);
        const FTownFurnishing Lamp{TownItems::Lamp,{Size.X/2,1},0};
        Test->TestTrue(TEXT("Lamp"),Layout->Place(Player,Player->Inventory->FindSlot(TownItems::Lamp),Lamp)==ETownEditResult::Ok);
        Click(TEXT("BizShop"));
        Test->TestTrue(TEXT("No papers before founding"),Desk->Page()==ETownDeskPage::Closed && !Plan->IsFounded());
        Test->TestTrue(TEXT("Needs a kind and a name"),Shop->Found(Player,NAME_None,TEXT("빵집"))==E::BadPlan && Shop->Found(Player,TEXT("Bakery"),TEXT(" "))==E::BadPlan);
        Test->TestTrue(TEXT("Signed"),Shop->Found(Player,TEXT("Bakery"),TownTrades::All()[1].Names[2])==E::Ok);
        Click(TEXT("BizShop"));
        Test->TestTrue(TEXT("Founded"),Plan->Get().Trade==TEXT("Bakery") && Plan->Get().Name==TownTrades::All()[1].Names[2] && Shop->Counter() && Desk->Page()==ETownDeskPage::Shop);
        Test->TestTrue(TEXT("Furniture is returned"),Player->Inventory->Count(TownItems::Lamp)==Visit->Lamps && Layout->At(Lamp.Cell).Item.IsNone());
        Test->TestTrue(TEXT("The counter keeps its place"),Layout->Place(Player,Player->Inventory->FindSlot(TownItems::Lamp),Lamp)==ETownEditResult::Reserved);
        Click(TEXT("BizMenu"),0);
        Test->TestFalse(TEXT("Off the menu"),Plan->Sells(TEXT("Loaf")));

        // A stranger works for wages.
        Player->Friendship->Restore({});
        Wallet->Restore(100);
        Click(TEXT("BizStaff"));
        Click(TEXT("BizMeet"),MeetIndex(TEXT("Toto")));
        Test->TestTrue(TEXT("Ordinary terms"),Hiring->Stage(Player)==ETownTalk::Offer && !Hiring->Offer().bFriend && Hiring->Offer().Fee==300 && !Hiring->Words().IsEmpty());
        Test->TestTrue(TEXT("Toto came in"),!Who(TEXT("Toto"))->IsHidden() && FVector::Dist2D(Who(TEXT("Toto"))->GetActorLocation(),Shop->Counter()->CustomerSpot(2))<5.);
        Test->TestTrue(TEXT("Too expensive"),Hiring->Accept(Player)==H::Poor && Staff->Contracts().IsEmpty() && Wallet->Balance()==100);
        Wallet->Restore(1000);
        Click(TEXT("BizAccept"));
        Click(TEXT("BizAccept"));
        Test->TestTrue(TEXT("Signed and paid once"),Staff->Contracts().Num()==1 && !Staff->Find(TEXT("Toto"))->bFriend && Wallet->Balance()==700);
        Click(TEXT("BizBye"));
        Test->TestTrue(TEXT("Toto leaves"),Hiring->Stage(Player)==ETownTalk::None && Who(TEXT("Toto"))->Routine->Stance()!=ETownStance::Away && Desk->Page()==ETownDeskPage::Staff);
        return Wait(.1f);
    }
    case 2:
    {
        // A close friend offers to help.
        FTownFriendship Close;
        Close.Resident=TEXT("Miso");
        Close.Points=119;
        Player->Friendship->Restore({Close});
        Test->TestTrue(TEXT("79 is not 80"),!Hiring->TermsFor(Player,TEXT("Miso")).bFriend);
        Close.Points=120;
        Player->Friendship->Restore({Close});
        Click(TEXT("BizMeet"),MeetIndex(TEXT("Miso")));
        Test->TestTrue(TEXT("What are friends for"),Hiring->Offer().bFriend && Hiring->Offer().Fee==0 && Hiring->Offer().Closeness==80);
        Hiring->Postpone(Player);
        Test->TestTrue(TEXT("Thinking it over is free"),Hiring->Accept(Player)==H::NoTalk && Staff->Contracts().Num()==1);
        // Walking away ends the talk, too.
        Test->TestTrue(TEXT("Leave"),PC->LeaveVisit() && Hiring->Stage(Player)==ETownTalk::None);
        Click(TEXT("BizStaff"));
        Click(TEXT("BizMeet"),MeetIndex(TEXT("Miso")));
        Click(TEXT("BizAccept"));
        Click(TEXT("BizBye"));
        Test->TestTrue(TEXT("A friend for free"),Staff->Find(TEXT("Miso")) && Staff->Find(TEXT("Miso"))->bFriend && Wallet->Balance()==700 && Staff->IsFull());
        Test->TestTrue(TEXT("No third place"),Hiring->Meet(Player,TEXT("Nari"))==H::Full);
        // Friendship with somebody already hired makes the contract cheaper, without a fee.
        FTownFriendship Toto;
        Toto.Resident=TEXT("Toto");
        Toto.Points=150;
        Player->Friendship->Restore({Close,Toto});
        Click(TEXT("BizMeet"),MeetIndex(TEXT("Toto")));
        Test->TestTrue(TEXT("Better terms"),Hiring->Stage(Player)==ETownTalk::Offer && Hiring->Offer().Fee==0 && Hiring->Offer().Wage==20);
        Click(TEXT("BizAccept"));
        Click(TEXT("BizBye"));
        Test->TestTrue(TEXT("Signed again"),Staff->Contracts().Num()==2 && Staff->Find(TEXT("Toto"))->Wage==20 && Wallet->Balance()==700);
        // Ending takes two clicks. Miso will not be there today.
        Click(TEXT("BizMeet"),MeetIndex(TEXT("Miso")));
        Test->TestTrue(TEXT("Just a chat"),Hiring->Stage(Player)==ETownTalk::Chat);
        Click(TEXT("BizEnd"));
        Test->TestNotNull(TEXT("Asked first"),Staff->Find(TEXT("Miso")));
        Click(TEXT("BizEnd"));
        Test->TestNull(TEXT("Ended"),Staff->Find(TEXT("Miso")));
        Click(TEXT("BizBye"));
        AllHome();

        // Open without staff on duty first.
        const auto Contracts=Staff->Contracts();
        Staff->Restore({});
        Click(TEXT("BizOpen"));
        Test->TestTrue(TEXT("Open by click"),Shop->IsTrading() && Desk->Page()==ETownDeskPage::Closed && Shop->Open(Player)==E::Open);
        Test->TestTrue(TEXT("Behind the counter"),FVector::Dist2D(Player->GetActorLocation(),Shop->Counter()->StaffSpot(0))<5. && Shop->IsQuiet() && Shop->StockLeft()==12);
        Test->TestTrue(TEXT("Closed for contracts and changes"),Hiring->Meet(Player,TEXT("Toto"))==H::Trading && Shop->Found(Player,TEXT("Cafe"),TEXT("카페"))==E::Open);
        Staff->Restore(Contracts);
        Staff->End(TEXT("Toto"));
        Test->TestTrue(TEXT("Not on the menu"),Shop->Seat(*Who(TEXT("Nari")),TEXT("Loaf"))==0);
        Visit->Sale=Shop->Seat(*Who(TEXT("Nari")),TEXT("Pie"));
        Test->TestTrue(TEXT("Nari is waiting"),Visit->Sale>0 && Shop->Find(Visit->Sale)->Stage==S::Waiting && !Who(TEXT("Nari"))->IsHidden() && !Shop->Words().IsEmpty());
        Click(TEXT("BizSale"),Visit->Sale);
        Test->TestTrue(TEXT("Wrapping holds one"),Serving(Player) && Shop->StockLeft()==11 && Shop->Serve(Player,Visit->Sale)==E::NoOrder);
        return Wait(.3f);
    }
    case 3:
        // Interrupted. The order simply waits again.
        Player->GetAbilitySystemComponent()->CancelAbility(GetMutableDefault<UTownServeAbility>());
        Test->TestTrue(TEXT("Nothing lost"),Shop->Find(Visit->Sale)->Stage==S::Waiting && Shop->StockLeft()==12 && Ledger->Get().Till==0 && !Serving(Player));
        Click(TEXT("BizSale"),Visit->Sale);
        return Wait(UTownServeAbility::ServeSeconds+.2f);
    case 4:
        Test->TestTrue(TEXT("Sold once"),Ledger->Get().Sold==1 && Ledger->Get().Till==90-36 && Shop->StockLeft()==11 && Shop->Serve(Player,Visit->Sale)==E::NoOrder);
        Test->TestTrue(TEXT("Not in the purse yet"),Wallet->Balance()==700);
        return Wait(3.4f);
    case 5:
        Test->TestTrue(TEXT("Nari went outside"),!Shop->Find(Visit->Sale) && Who(TEXT("Nari"))->Routine->Stance()!=ETownStance::Away);
        AllHome();
        // Closing in the middle of an order.
        Visit->Sale=Shop->Seat(*Who(TEXT("Lumi")),TEXT("Donut"));
        Click(TEXT("BizSale"),Visit->Sale);
        Test->TestTrue(TEXT("Wrapping for Lumi"),Serving(Player));
        Wallet->Restore(UTownWalletComponent::Limit);
        Click(TEXT("BizClose"));
        Test->TestTrue(TEXT("A full purse keeps the till"),!Shop->IsTrading() && Shop->Last().bKept && Ledger->Get().Till==54 && !Serving(Player) &&
            Shop->Sales().IsEmpty() && Shop->StockLeft()==11 && Who(TEXT("Lumi"))->Routine->Stance()!=ETownStance::Away && Desk->Page()==ETownDeskPage::Shop);
        Wallet->Restore(700);
        Click(TEXT("BizCollect"));
        Click(TEXT("BizCollect"));
        Test->TestTrue(TEXT("Collected once"),Wallet->Balance()==754 && Ledger->Get().Till==0);
        // With staff, using the same ability.
        AllHome();
        Staff->Sign(TEXT("Toto"),20,true);
        Click(TEXT("BizOpen"));
        Test->TestTrue(TEXT("Toto is on duty"),Shop->IsOnDuty(TEXT("Toto")) && FVector::Dist2D(Who(TEXT("Toto"))->GetActorLocation(),Shop->Counter()->StaffSpot(1))<5.);
        Visit->Sale=Shop->Seat(*Who(TEXT("Nari")),TEXT("Cream"));
        return Wait(4.8f);
    case 6:
        if (Ledger->Get().Sold<2) return false;
        Test->TestTrue(TEXT("Toto served"),Ledger->Get().Till==70-28);
        Visit->Sold=Ledger->Get().Sold;
        // Out of the door. The shop goes on without its owner.
        AllHome();
        if (!Test->TestTrue(TEXT("Out of the hall"),UseDoor(true))) return true;
        return Wait(.3f);
    case 7:
        if (Rooms->IsChangingRooms() || !Rooms->CurrentAddress().IsNone()) return false;
        Test->TestTrue(TEXT("Toto stays at work, out of sight"),Shop->IsTrading() && Shop->IsOnDuty(TEXT("Toto")) && Who(TEXT("Toto"))->IsHidden() && !Shop->Counter());
        Visit->Sale=Shop->Seat(*Who(TEXT("Nari")),TEXT("Salt"));
        Test->TestTrue(TEXT("Not from outside"),Shop->Serve(Player,Visit->Sale)==E::NotHere);
        return Wait(4.f);
    case 8:
    {
        if (Ledger->Get().Sold<=Visit->Sold) return false;
        Visit->Coins=Wallet->Balance();
        const int32 Till=Ledger->Get().Till;
        // The last contract ends while the owner is away, so the shop closes by itself and settles.
        Staff->MarkPaid(TEXT("Toto"),0);
        auto* State=Saves->Capture(Player);
        TArray<uint8> Bytes;
        UGameplayStatics::SaveGameToMemory(State,Bytes);
        auto* Read=Cast<UTownOrchardSave>(UGameplayStatics::LoadGameFromMemory(Bytes));
        if (!Test->TestTrue(TEXT("Saved"),Read && Read->Version==UTownOrchardSave::CurrentVersion && Read->Island.Business.Trade==TEXT("Bakery") && Read->Island.Staff.Num()==1 && Read->Island.Ledger.Till==Till)) return true;
        Test->TestTrue(TEXT("Closed from anywhere"),Shop->Close(Player)==E::Ok && Wallet->Balance()==Visit->Coins+Till-20 && Shop->Last().Wages==20);
        Test->TestTrue(TEXT("Toto is free"),!Who(TEXT("Toto"))->IsHidden() && Who(TEXT("Toto"))->Routine->Stance()!=ETownStance::Away);
        Test->TestTrue(TEXT("Closing twice pays once"),Shop->Close(Player)==E::Closed && Wallet->Balance()==Visit->Coins+Till-20);
        Player->Business->Restore({});
        Staff->Restore({});
        Test->TestTrue(TEXT("Round trip"),Saves->Restore(Player,Read) && Plan->Get().Name==TownTrades::All()[1].Names[2] && !Plan->Sells(TEXT("Loaf")) &&
            Staff->Find(TEXT("Toto"))->Wage==20 && Ledger->Get().Till==Till && Wallet->Balance()==Visit->Coins);
        for (TActorIterator<ATownDoor> It(World);It;++It)
            if (!It->bExit && It->Address==UTownBusinessSubsystem::Hall)
                Test->TestEqual(TEXT("The name is on the door"),It->Point->DisplayName.ToString(),Plan->Get().Name);
        Read->Island.Business.Trade=TEXT("Nothing");
        Test->TestFalse(TEXT("Broken shop refused"),Saves->Restore(Player,Read));
        AllHome();
        if (!Test->TestTrue(TEXT("Back into the hall"),UseDoor(false))) return true;
        return Wait(.3f);
    }
    case 9:
        if (!Shop->IsAtShop(Player)) return false;
        Test->TestNotNull(TEXT("The counter is back"),Shop->Counter());
        Staff->Restore({});
        Click(TEXT("BizOpen"));
        Test->TestTrue(TEXT("Open again"),Shop->IsTrading());
        // A customer disappears from the world while being served.
        Visit->Sale=Shop->Seat(*Who(TEXT("Lumi")),TEXT("Muffin"));
        Click(TEXT("BizSale"),Visit->Sale);
        Visit->Sold=Shop->StockLeft();
        Who(TEXT("Lumi"))->Destroy();
        return Wait(.7f);
    case 10:
        Test->TestTrue(TEXT("A missing customer frees the goods"),!Shop->Find(Visit->Sale) && !Serving(Player) && Shop->StockLeft()==Visit->Sold+1 && Shop->IsTrading());
        if (!Test->TestTrue(TEXT("Leave the shop alone"),UseDoor(true))) return true;
        return Wait(.8f);
    case 11:
        if (Rooms->IsChangingRooms()) return false;
        if (Shop->IsTrading()) return false;
        Test->TestTrue(TEXT("Nobody minds the shop, so it closes"),Shop->Sales().IsEmpty() && Ledger->Get().Till==0);
        Routines->Stop();
        return true;
    default: return true;
    }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTownStartupTest,"SubProject.Startup.RoutePIE",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FTownStartupTest::RunTest(const FString& Parameters)
{
    FAutomationEditorCommonUtils::LoadMap(FPaths::ProjectContentDir()/TEXT("SubProject/Town/Orchard/L_Orchard.umap"));
    ADD_LATENT_AUTOMATION_COMMAND(FStartPIECommand(false));
    ADD_LATENT_AUTOMATION_COMMAND(FTownStartupRoute(this,MakeShared<TownStartupTest::FVisit>()));
    ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
    return true;
}
#endif
