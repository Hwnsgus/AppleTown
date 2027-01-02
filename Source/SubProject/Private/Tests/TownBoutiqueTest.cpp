// The clothes shop: what hangs there, buying, selling, wearing, files from before it, and friends at the same counter.
#include "TownGuestTrip.h"
#include "TownStyleSample.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
#include "NPC/Service/TownServiceManager.h"
#include "NPC/Service/TownServiceNPC.h"
#include "Player/Customization/TownStyleComponent.h"
#include "Player/Customization/TownStyleDesk.h"
#include "Player/Customization/TownStyleStage.h"
#include "Player/Customization/TownStyleSubsystem.h"
#include "Player/Customization/TownWardrobeComponent.h"
#include "Player/Customization/TownWardrobeDesk.h"
#include "Player/Customization/TownWardrobeSubsystem.h"
#include "Player/Phone/TownPhoneView.h"
#include "Player/Shopping/TownBoutiqueDesk.h"
#include "Player/Visiting/TownServiceVisit.h"
#include "Town/Shop/TownBoutiqueSubsystem.h"

namespace TownBoutiqueTest
{
using namespace TownVisitTest;
using TownStyleTest::EKind;
using E=ETownClothResult;

UTownBoutiqueDesk* Counter(const FWindow& In) { return In.PC()->BoutiqueDesk(); }
UTownBoutiqueSubsystem* Shop(const FWindow& In) { return In.Get<UTownBoutiqueSubsystem>(); }
int32 Coins(const FWindow& In) { return In.Player()->Wallet->Balance(); }
bool Owns(const FWindow& In,const FTownCloth& Cloth) { return In.Get<UTownWardrobeSubsystem>()->Owns(*In.Player(),Cloth); }
int32 Things(const FWindow& In) { return In.Get<UTownWardrobeSubsystem>()->Owned(*In.Player()).Num(); }
FTownStyle Look(const FWindow& In) { return UTownStyleSubsystem::Chosen(In.Player()); }
void Hit(const FWindow& In,const TCHAR* Button) { In.PC()->ClickBag(Button); }
void Pick(const FWindow& In,const TCHAR* Button,const FTownCloth& Cloth) { Click(In,Button,TownClothes::Number(Cloth)); }
bool Inside(const FWindow& In) { return !In.Get<UTownRoomSubsystem>()->IsChangingRooms() && In.Get<UTownRoomSubsystem>()->CurrentAddress()==TEXT("Boutique"); }
bool AtDoor(FParty& P,int32 Who)
{
    return Stand(P,Who,ETownAction::Door,[](const AActor& Owner){ const auto* Door=Cast<ATownDoor>(&Owner); return Door && !Door->bExit && Door->Address==TEXT("Boutique"); },Who)!=nullptr;
}
bool AtCounter(FParty& P,int32 Who)
{
    return Stand(P,Who,ETownAction::Talk,[](const AActor& Owner){ const auto* NPC=Cast<ATownServiceNPC>(&Owner); return NPC && NPC->Services.Contains(ETownService::BuyClothes); },Who)!=nullptr;
}
UTownServiceVisit* Talk(const FWindow& In) { return In.PC()->GetLocalPlayer()->GetSubsystem<UTownServiceVisit>(); }
void Job(const FWindow& In,ETownService Kind) { Click(In,TEXT("SvcJob"),int32(Kind)); }
bool IsGone(const FWindow& In)
{
    for (TActorIterator<ATownMannequin> It(In.World());It;++It) if (!It->IsActorBeingDestroyed()) return false;
    return !In.PC()->IsStyling();
}
FTownCloth NewPiece(const FWindow& In,bool bHat)
{
    for (const auto& Cloth : Shop(In)->Display()) if (TownClothes::IsHat(Cloth)==bHat && !Owns(In,Cloth)) return Cloth;
    return {};
}
// Another day, on which this piece does not hang there.
void Turn(const FWindow& In,const FTownCloth& Without)
{
    auto* Clock=In.Get<UTownClockSubsystem>();
    for (int32 I=0;I<30;++I)
    {
        Clock->Restore(Clock->Day()*UTownClockSubsystem::DaySeconds+4000.,Clock->Epoch());
        if (!Shop(In)->Display().Contains(Without)) return;
    }
}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTownBoutiqueRulesTest,"SubProject.Market.BoutiqueRules",EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FTownBoutiqueRulesTest::RunTest(const FString& Parameters)
{
    using namespace TownBoutiqueTest;
    TownStyles::TestOptions().Empty();
    ON_SCOPE_EXIT { TownStyles::TestOptions().Empty(); };
    const auto Shapes=[](EKind Kind)
    {
        TSet<FName> All;
        for (const auto& Option : TownStyles::Options()) if (Option.Kind==Kind && !Option.Art.IsEmpty()) All.Add(Option.Id);
        return All;
    };
    // The list of today, the one there will be with ten outfits and eight hats, and lists that are too short for the hangers.
    for (int32 List=0;List<4;++List)
    {
        const TArray<FTownStyleOption> Real(TownStyles::Options().GetData(),TownStyles::Options().Num());
        if (List==1)
        {
            auto Grown=Real;
            for (int32 I=0;I<7;++I) Grown.Add({EKind::Outfit,*FString::Printf(TEXT("Outfit.New%d"),I),INVTEXT("New"),ETownStyleFrom::Shop,TEXT("New")});
            for (int32 I=0;I<5;++I) Grown.Add({EKind::Hat,*FString::Printf(TEXT("Hat.New%d"),I),INVTEXT("New"),ETownStyleFrom::Shop,TEXT("New")});
            TownStyles::TestOptions()=MoveTemp(Grown);
        }
        if (List==2) TownStyles::TestOptions()=TownStyleTest::Crowd();
        if (List==3) TownStyles::TestOptions()=TownStyleTest::Sample();
        const auto Outfits=Shapes(EKind::Outfit),Hats=Shapes(EKind::Hat);
        // A round and a half at most.
        const int32 Soon=2*FMath::Max(FMath::DivideAndRoundUp(Outfits.Num(),UTownBoutiqueSubsystem::Outfits),FMath::DivideAndRoundUp(Hats.Num(),UTownBoutiqueSubsystem::Hats))-1;
        bool bSame=true,bFull=true,bKnown=true,bCloth=true,bTwice=false,bApart=true,bNumbers=true,bAll=true,bColors=false,bIslands=false;
        for (const int32 Seed : {0,1,2027,99999})
        {
            TMap<FName,int32> Last;
            for (const FName Id : Outfits.Union(Hats)) Last.Add(Id,0);
            for (int32 Day=1;Day<=60;++Day)
            {
                const auto Now=UTownBoutiqueSubsystem::DisplayFor(Seed,Day);
                bSame&=Now==UTownBoutiqueSubsystem::DisplayFor(Seed,Day);
                bIslands|=Now!=UTownBoutiqueSubsystem::DisplayFor(Seed+1,Day);
                int32 Worn=0;
                TSet<FName> Today;
                for (int32 I=0;I<Now.Num();++I)
                {
                    const auto& Cloth=Now[I];
                    bKnown&=TownClothes::IsKnown(Cloth);
                    Worn+=!TownClothes::IsHat(Cloth);
                    bTwice|=Now.Find(Cloth)!=I;
                    Today.Add(Cloth.Shape);
                    Last[Cloth.Shape]=Day;
                    bNumbers&=TownClothes::Number(Cloth)>0 && TownClothes::FromNumber(TownClothes::Number(Cloth))==Cloth;
                    const auto* Shape=TownClothes::Shape(Cloth);
                    bColors|=Shape && Shape->From==ETownStyleFrom::Start && Cloth.Color!=TownStyles::Default(TownClothes::IsHat(Cloth) ? EKind::HatColor : EKind::TopColor).Id;
                    if (!TownClothes::IsHat(Cloth))
                        bCloth&=!TownStyles::IsSameCloth(TownStyles::Find(EKind::TopColor,Cloth.Color)->Color,TownStyles::Find(EKind::BottomColor,Cloth.Second)->Color);
                }
                bApart&=Today.Num()==FMath::Min(Outfits.Num(),UTownBoutiqueSubsystem::Outfits)+FMath::Min(Hats.Num(),UTownBoutiqueSubsystem::Hats);
                if (List<2) bFull&=Worn==UTownBoutiqueSubsystem::Outfits && Now.Num()==UTownBoutiqueSubsystem::Outfits+UTownBoutiqueSubsystem::Hats;
                for (const auto& Each : Last) bAll&=Day-Each.Value<=Soon;
            }
        }
        const FString Name=FString::Printf(TEXT(" in list %d"),List);
        TestTrue(TEXT("The same for everybody")+Name,bSame && bIslands);
        TestTrue(TEXT("Three outfits and two hats")+Name,bFull);
        TestTrue(TEXT("From the list")+Name,bKnown && bNumbers);
        TestTrue(TEXT("Top and bottom are two colors")+Name,bCloth);
        TestFalse(TEXT("Nothing twice")+Name,bTwice);
        TestTrue(TEXT("As many shapes as there are")+Name,bApart);
        TestTrue(FString::Printf(TEXT("Everything within %d days%s"),Soon,*Name),bAll);
        if (List<2) TestTrue(TEXT("What everybody starts with, in other colors")+Name,bColors);
        if (List==1) TestTrue(TEXT("Within a week when the list has grown"),Soon<=7);
        TownStyles::TestOptions().Empty();
    }

    // Never any money out of nothing, whatever the list says.
    int32 Priced=0;
    for (const auto& Option : TownStyles::Options())
    {
        if (!TownStyles::IsClothes(Option.Kind) || Option.Kind>=EKind::Skin || Option.Art.IsEmpty()) continue;
        const bool bHat=Option.Kind==EKind::Hat;
        const FTownCloth Cloth{Option.Id,TownStyles::Default(bHat ? EKind::HatColor : EKind::TopColor).Id,bHat ? FName() : TownStyles::Default(EKind::BottomColor).Id};
        const int32 Price=TownClothes::Price(Cloth);
        TestTrue(Option.Id.ToString()+TEXT(" costs something"),Option.Price>0 && Price==Option.Price && !TownClothes::Name(Cloth).IsEmpty() && !TownClothes::Colors(Cloth).IsEmpty());
        TestEqual(TEXT("Half of it back"),TownClothes::SalePrice({Cloth,Price}),Price/2);
        TestEqual(TEXT("Half of what was paid then"),TownClothes::SalePrice({Cloth,Price/3}),Price/3/2);
        TestTrue(TEXT("A gift"),TownClothes::SalePrice({Cloth})<Price);
        ++Priced;
    }
    TestTrue(TEXT("All of them"),Priced>=6);

    // Numbers and names nobody sells.
    for (const int32 Number : {-1,0,1,1023,1<<20,MAX_int32}) TestTrue(TEXT("No such thing"),TownClothes::FromNumber(Number).IsNone());
    for (const auto& Cloth : {FTownCloth(),FTownCloth{TEXT("Hat.None"),TEXT("HatColor.Apple")},FTownCloth{TEXT("Hat.Ribbon"),TEXT("TopColor.Teal")},
        FTownCloth{TEXT("Hat.Ribbon"),TEXT("HatColor.Apple"),TEXT("BottomColor.Teal")},FTownCloth{TEXT("Outfit.Hoodie"),TEXT("TopColor.Teal")},FTownCloth{TEXT("Hair.Bob"),TEXT("HatColor.Apple")}})
        TestTrue(TEXT("Nothing to sell"),!TownClothes::IsKnown(Cloth) && !TownClothes::Number(Cloth));
    const FTownCloth Hat{TEXT("Hat.Ribbon"),TEXT("HatColor.Denim")},Coat{TEXT("Outfit.Sailor"),TEXT("TopColor.Oat"),TEXT("BottomColor.Teal")};
    FTownStyle Person;
    Person.Face=TEXT("Face.Oval");
    auto Look=TownClothes::PutOn(TownClothes::PutOn(Person,Hat),Coat);
    TestTrue(TEXT("Both on"),TownClothes::Hat(Look)==Hat && TownClothes::Outfit(Look)==Coat && Look.Face==Person.Face);
    Look=TownClothes::WithoutHat(Look);
    TestTrue(TEXT("Only the hat is off"),TownClothes::Hat(Look).IsNone() && TownClothes::Outfit(Look)==Coat && Look.Face==Person.Face);

    // The closet itself. What is not in the list of this game stays, and nothing hangs there twice.
    auto* Closet=NewObject<UTownWardrobeComponent>();
    const FTownCloth Later{TEXT("Outfit.OneDay"),TEXT("TopColor.Oat"),TEXT("BottomColor.Teal")};
    Closet->Restore({{Hat,260},{Later,300},{Hat,1},{{},5},{Coat,-8}});
    TestTrue(TEXT("Put in order"),Closet->Get().Num()==3 && Closet->Find(Hat)->Paid==260 && Closet->Find(Later) && Closet->Find(Coat)->Paid==0);
    TestTrue(TEXT("Once each"),!Closet->Add(Hat,1) && !Closet->Add({},1) && Closet->Remove(Hat) && !Closet->Remove(Hat) && Closet->Get().Num()==2);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTownBoutiqueTest,"SubProject.Market.BoutiquePIE",EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FTownBoutiqueTest::RunTest(const FString& Parameters)
{
    using namespace TownBoutiqueTest;
    const auto Party=OpenWindows(this,1);
    if (!Party) return false;
    auto& P=*Party;
    struct FScene { FTownCloth First,Coat,Hat; FTownStyle Before; int32 Paid=0; };
    const auto Scene=MakeShared<FScene>();
    auto& S=*Scene;
    const auto Step=[this](const TCHAR* Name,TFunction<bool()> Do){ ADD_LATENT_AUTOMATION_COMMAND(FTownGuestStep(this,Name,0.,MoveTemp(Do))); };
    Step(TEXT("Files from before the shop"),[this,Party,Scene,&P,&S]
    {
        auto& Me=P[0];
        auto* Saves=Me.Get<UTownOrchardSaveSubsystem>();
        S.Before=Look(Me);
        // What came with the island is theirs, and nothing else.
        TestTrue(TEXT("The first clothes"),!S.Before.IsPlain() && Me.Disk()->Personal.Clothes.Num()==Things(Me) && Owns(Me,TownClothes::Outfit(S.Before)));
        TestEqual(TEXT("One outfit and maybe a hat"),Things(Me),TownClothes::Hat(S.Before).IsNone() ? 1 : 2);
        const FTownCloth Wool{TEXT("Hat.PomPom"),TEXT("HatColor.Plum")},Sailor{TEXT("Outfit.Sailor"),TEXT("TopColor.Oat"),TEXT("BottomColor.Denim")};
        for (const int32 Number : {5,12,13})
        {
            auto* Old=Saves->Capture(Me.Player());
            Old->Personal.Style=TownClothes::PutOn(TownClothes::PutOn(S.Before,Wool),Sailor);
            Old->Personal.Clothes.Reset();
            Old->SetVersion(Number);
            TArray<uint8> Bytes;
            UGameplayStatics::SaveGameToMemory(Old,Bytes);
            const auto* Read=Cast<UTownOrchardSave>(UGameplayStatics::LoadGameFromMemory(Bytes));
            // Versions before 13 do not know a look at all, so they wear the first lines.
            const auto Expected=Read->Personal.Style;
            TestTrue(TEXT("Nothing written down"),Read->Personal.Clothes.IsEmpty() && (Number<13 || Expected==Old->Personal.Style));
            TestTrue(TEXT("Read"),Saves->RestorePersonal(Me.Player(),Read));
            TestTrue(FString::Printf(TEXT("Version %d owns what it wears"),Number),Look(Me)==Expected && Things(Me)==2 &&
                Owns(Me,TownClothes::Outfit(Expected)) && Owns(Me,TownClothes::Hat(Expected)) && Saves->CapturePersonal(*Me.Player()).Clothes.Num()==2);
        }
        // What one wears may be taken off and stays in the wardrobe. What one never had stays out of reach.
        TestTrue(TEXT("Hat off"),Me.Get<UTownStyleSubsystem>()->Choose(*Me.Player(),TownClothes::WithoutHat(Look(Me))) && Things(Me)==2 && Owns(Me,Wool));
        TestTrue(TEXT("And on again"),Me.Get<UTownStyleSubsystem>()->Choose(*Me.Player(),TownClothes::PutOn(Look(Me),Wool)));
        auto Other=Wool;
        Other.Color=TEXT("HatColor.Cream");
        TestFalse(TEXT("The same hat in another color"),Me.Get<UTownStyleSubsystem>()->Choose(*Me.Player(),TownClothes::PutOn(Look(Me),Other)));
        auto Mixed=Sailor;
        Mixed.Color=TEXT("TopColor.Coral");
        TestFalse(TEXT("The same outfit with another top"),Me.Get<UTownStyleSubsystem>()->Choose(*Me.Player(),TownClothes::PutOn(Look(Me),Mixed)));
        // A file in which something is worn that nobody wrote down, and something this game does not know.
        auto* Odd=Saves->Capture(Me.Player());
        Odd->Personal.Clothes={{{TEXT("Outfit.OneDay"),TEXT("TopColor.Oat"),TEXT("BottomColor.Teal")},300}};
        TestTrue(TEXT("Read too"),Saves->RestorePersonal(Me.Player(),Odd) && Things(Me)==3 && Saves->CapturePersonal(*Me.Player()).Clothes[0].Paid==300);
        // Back to the clothes of this island.
        auto* Own=Saves->Capture(Me.Player());
        Own->Personal.Style=S.Before;
        Own->Personal.Clothes.Reset();
        TestTrue(TEXT("As before"),Saves->RestorePersonal(Me.Player(),Own) && Look(Me)==S.Before);
        TestTrue(TEXT("Not without a talk"),Shop(Me)->Buy(Me.Player(),Shop(Me)->Display()[0])==E::Closed && !Counter(Me)->Open(Me.PC(),false));
        return TestTrue(TEXT("At the door"),AtDoor(P,0));
    });
    Step(TEXT("In"),[Party,&P]{ P[0].Get<UTownInteractionSubsystem>()->Advance(P[0].Player()); return true; });
    Step(TEXT("Inside"),[Party,&P]{ return Inside(P[0]); });
    Step(TEXT("Bogeul"),[this,Party,Scene,&P,&S]
    {
        auto& Me=P[0];
        if (!TestTrue(TEXT("In front of the counter"),AtCounter(P,0))) return true;
        Me.Get<UTownInteractionSubsystem>()->Advance(Me.Player());
        TestTrue(TEXT("Asks what it may be"),Talk(Me)->Page()==ETownServicePage::Menu && Talk(Me)->Host()->Services.Contains(ETownService::SellClothes));
        Me.Player()->Wallet->Restore(100);
        Job(Me,ETownService::BuyClothes);
        if (!TestTrue(TEXT("The display"),Counter(Me)->IsOpen() && Me.PC()->IsStyling() && Counter(Me)->Tiles().Num()==5 && !Counter(Me)->Words().IsEmpty())) return true;
        S.Coat=NewPiece(Me,false);
        S.Hat=NewPiece(Me,true);
        if (!TestTrue(TEXT("Something new"),!S.Coat.IsNone() && !S.Hat.IsNone())) return true;
        Pick(Me,TEXT("TailorPick"),S.Coat);
        Pick(Me,TEXT("TailorPick"),S.Hat);
        TestTrue(TEXT("Both tried on, by the model alone"),TownClothes::Outfit(Counter(Me)->Draft())==S.Coat && TownClothes::Hat(Counter(Me)->Draft())==S.Hat &&
            Look(Me)==S.Before && Me.Player()->Style->Get()==S.Before);
        Hit(Me,TEXT("TailorWear"));
        TestTrue(TEXT("Not put on without paying"),Look(Me)==S.Before);
        Hit(Me,TEXT("TailorTrade"));
        TestTrue(TEXT("Too few coins"),Coins(Me)==100 && !Owns(Me,S.Hat) && Said(Me).Contains(TEXT("모자라요")));
        Me.Player()->Wallet->Restore(5000);
        const int32 Had=Things(Me);
        Hit(Me,TEXT("TailorTrade"));
        Hit(Me,TEXT("TailorTrade"));
        S.Paid=TownClothes::Price(S.Hat);
        TestTrue(TEXT("Paid once"),Coins(Me)==5000-S.Paid && Owns(Me,S.Hat) && Things(Me)==Had+1);
        TestTrue(TEXT("Not by another way either"),Shop(Me)->Buy(Me.Player(),S.Hat)==E::Owned && Coins(Me)==5000-S.Paid);
        Hit(Me,TEXT("TailorWear"));
        TestTrue(TEXT("Put on at once"),TownClothes::Hat(Look(Me))==S.Hat && TownClothes::Outfit(Look(Me))==TownClothes::Outfit(S.Before));
        // Something that does not hang there.
        FTownCloth Never=S.Coat;
        for (const auto& Option : TownStyles::Options()) { Never.Second=Option.Id; if (Option.Kind==EKind::BottomColor && !Shop(Me)->Display().Contains(Never)) break; }
        TestTrue(TEXT("Only today's"),Shop(Me)->Buy(Me.Player(),Never)==E::Gone && Coins(Me)==5000-S.Paid);
        // Six in the morning, between the picture and the click.
        Pick(Me,TEXT("TailorPick"),S.Coat);
        Turn(Me,S.Coat);
        Hit(Me,TEXT("TailorTrade"));
        TestTrue(TEXT("Yesterday's is gone"),!Owns(Me,S.Coat) && Coins(Me)==5000-S.Paid && Said(Me).Contains(TEXT("진열이 바뀌었어요")));
        TestTrue(TEXT("Today's hangs there"),Counter(Me)->IsOpen() && !Counter(Me)->Tiles().Contains(TownClothes::Number(S.Coat)) && Counter(Me)->Picked()==0);
        S.Coat=NewPiece(Me,false);
        Pick(Me,TEXT("TailorPick"),S.Coat);
        Hit(Me,TEXT("TailorTrade"));
        S.Paid+=TownClothes::Price(S.Coat);
        TestTrue(TEXT("One of today"),Owns(Me,S.Coat) && Coins(Me)==5000-S.Paid);
        // Back to the talk, and to the other side.
        Tap(Me,EKeys::Escape);
        return true;
    });
    Step(TEXT("Still talking"),[this,Party,Scene,&P,&S]
    {
        auto& Me=P[0];
        if (Me.PC()->IsStyling()) return false;
        TestTrue(TEXT("The menu again"),IsGone(Me) && Talk(Me)->Page()==ETownServicePage::Menu);
        Job(Me,ETownService::SellClothes);
        if (!TestTrue(TEXT("What they own"),Counter(Me)->IsOpen() && Counter(Me)->IsSelling() && Counter(Me)->Tiles().Num()==Things(Me))) return true;
        S.First=TownClothes::Outfit(S.Before);
        const int32 Had=Things(Me),Money=Coins(Me);
        Pick(Me,TEXT("TailorPick"),S.First);
        Hit(Me,TEXT("TailorTrade"));
        TestTrue(TEXT("Not off their back"),Owns(Me,S.First) && Coins(Me)==Money && Said(Me).Contains(TEXT("입고 있는")));
        Pick(Me,TEXT("TailorPick"),S.Hat);
        Hit(Me,TEXT("TailorTrade"));
        TestTrue(TEXT("Nor off their head"),Owns(Me,S.Hat) && Coins(Me)==Money && Things(Me)==Had);
        Pick(Me,TEXT("TailorPick"),S.Coat);
        Hit(Me,TEXT("TailorTrade"));
        Hit(Me,TEXT("TailorTrade"));
        TestTrue(TEXT("Half of it back, once"),!Owns(Me,S.Coat) && Things(Me)==Had-1 && Coins(Me)==Money+TownClothes::Price(S.Coat)/2);
        TestTrue(TEXT("Not what one never had"),Shop(Me)->Sell(Me.Player(),S.Coat)==E::Missing);
        // Again and again is no business.
        const int32 Start=Coins(Me);
        for (int32 I=0;I<3;++I)
            TestTrue(TEXT("Bought and sold"),Shop(Me)->Buy(Me.Player(),S.Coat)==E::Ok && Shop(Me)->Sell(Me.Player(),S.Coat)==E::Ok);
        TestTrue(TEXT("No profit"),Coins(Me)<=Start-3*(TownClothes::Price(S.Coat)/2));
        // A full purse.
        TestTrue(TEXT("Bought"),Shop(Me)->Buy(Me.Player(),S.Coat)==E::Ok);
        Me.Player()->Wallet->Restore(UTownWalletComponent::Limit);
        TestTrue(TEXT("Nothing is lost"),Shop(Me)->Sell(Me.Player(),S.Coat)==E::PurseFull && Owns(Me,S.Coat));
        Me.Player()->Wallet->Restore(1000);
        // The same key that ends a talk.
        Tap(Me,EKeys::F);
        return true;
    });
    Step(TEXT("The wardrobe on the phone"),[this,Party,Scene,&P,&S]
    {
        auto& Me=P[0];
        if (Me.PC()->IsStyling() || Me.PC()->IsInputKeyDown(EKeys::F)) return false;
        TestTrue(TEXT("Nobody is kept waiting"),IsGone(Me) && !Talk(Me)->IsOpen());
        Me.PC()->TogglePhone();
        TestTrue(TEXT("The app"),Me.PC()->Phone()->Apps().Contains(ETownPhoneApp::Wardrobe) && Me.PC()->Phone()->AppName(ETownPhoneApp::Wardrobe)==TEXT("옷장"));
        Click(Me,TEXT("PhoneApp"),int32(ETownPhoneApp::Wardrobe));
        auto* Closet=Me.PC()->WardrobeDesk();
        if (!TestTrue(TEXT("Open"),Closet->IsOpen() && Me.PC()->IsStyling() && !Me.PC()->IsOnPhone() && !Me.PC()->StyleDesk()->IsOpen())) return true;
        TestTrue(TEXT("Everything of theirs"),Closet->Tiles(false).Num()+Closet->Tiles(true).Num()-1==Things(Me));
        S.Before=Look(Me);
        Pick(Me,TEXT("WearPick"),S.Coat);
        TestTrue(TEXT("Only on the model"),TownClothes::Outfit(Closet->Draft())==S.Coat && Look(Me)==S.Before && Closet->IsChanged());
        // Nothing that is not in there, and nothing of the other tab.
        FTownCloth Other=S.Coat;
        Other.Shape=Other.Shape==TEXT("Outfit.Hoodie") ? TEXT("Outfit.Sailor") : TEXT("Outfit.Hoodie");
        if (!Owns(Me,Other)) Pick(Me,TEXT("WearPick"),Other);
        Click(Me,TEXT("WearPick"),UTownWardrobeDesk::Bare);
        TestTrue(TEXT("Only what the tab shows"),TownClothes::Outfit(Closet->Draft())==S.Coat && TownClothes::Hat(Closet->Draft())==S.Hat);
        Click(Me,TEXT("WearTab"),1);
        Click(Me,TEXT("WearPick"),UTownWardrobeDesk::Bare);
        TestTrue(TEXT("The hat is off"),Closet->IsHats() && TownClothes::Hat(Closet->Draft()).IsNone() && Closet->IsOn(UTownWardrobeDesk::Bare));
        Hit(Me,TEXT("WearSave"));
        TestTrue(TEXT("Changed"),IsGone(Me) && TownClothes::Outfit(Look(Me))==S.Coat && TownClothes::Hat(Look(Me)).IsNone() && Look(Me).Face==S.Before.Face && Owns(Me,S.Hat));
        // Once it is off it can be sold.
        if (!TestTrue(TEXT("At the counter"),AtCounter(P,0))) return true;
        Me.Get<UTownInteractionSubsystem>()->Advance(Me.Player());
        const int32 Money=Coins(Me);
        TestTrue(TEXT("The hat"),Talk(Me)->Host() && Talk(Me)->Host()->Manager->SellCloth(Me.Player(),S.Hat)==E::Ok && Coins(Me)==Money+TownClothes::Price(S.Hat)/2);
        TestTrue(TEXT("And the first clothes, now that there are others"),Shop(Me)->Sell(Me.Player(),S.First)==E::Ok);
        TestTrue(TEXT("Never the last"),Shop(Me)->Sell(Me.Player(),S.Coat)==E::Worn && Owns(Me,S.Coat));
        Me.PC()->LeaveVisit();
        // Escape and the night forget what was only tried on.
        TestTrue(TEXT("Open again"),Closet->Open(Me.PC()));
        Click(Me,TEXT("WearTab"),1);
        Me.PC()->PutAway();
        return TestTrue(TEXT("Put away"),IsGone(Me) && TownClothes::Outfit(Look(Me))==S.Coat);
    });
    Step(TEXT("On disk"),[this,Party,Scene,&P,&S]
    {
        auto& Me=P[0];
        const auto* File=Me.Disk();
        if (!File || File->Personal.Coins!=Coins(Me) || File->Personal.Clothes.Num()!=Things(Me)) return false;
        const auto* Own=File->Personal.Clothes.FindByPredicate([&](const FTownOwnedCloth& Each){ return Each.Cloth==S.Coat; });
        return TestTrue(TEXT("With what was paid"),Own && Own->Paid==TownClothes::Price(S.Coat) && File->Version==13 && File->Personal.Style==Look(Me));
    });
    CloseWindows(this,Party);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTownGuestBoutiqueTest,"SubProject.Multiplayer.BoutiquePIE",EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FTownGuestBoutiqueTest::RunTest(const FString& Parameters)
{
    using namespace TownBoutiqueTest;
    const auto Party=OpenWindows(this,3);
    if (!Party) return false;
    auto& P=*Party;
    struct FScene { FTownCloth Coat,Hat; int32 Mine=0; FRotator Facing; TArray<FTownCloth> Day; };
    const auto Scene=MakeShared<FScene>();
    auto& S=*Scene;
    const auto Trip=Begin(*this,Party);
    const auto& Step=Trip.Step;
    const auto& Settle=Trip.Settle;
    const auto Keeper=[&P]()->ATownServiceNPC*
    {
        for (TActorIterator<ATownServiceNPC> It(P[0].World());It;++It) if (It->Services.Contains(ETownService::BuyClothes)) return *It;
        return nullptr;
    };
    Step(TEXT("At the door"),[this,Party,&P]{ for (int32 I=0;I<3;++I) TestTrue(TEXT("A door"),AtDoor(P,I)); return true; });
    Settle();
    Step(TEXT("Everybody in"),[Party,&P]{ for (const auto& In : P.Windows) Tap(In,EKeys::F); return true; });
    Step(TEXT("Inside"),[Party,&P]{ for (const auto& In : P.Windows) if (!Inside(In) || In.PC()->IsInputKeyDown(EKeys::F)) return false; return true; });
    Settle();
    Step(TEXT("At the counter"),[this,Party,Scene,Keeper,&P,&S]
    {
        if (Keeper()) S.Facing=Keeper()->GetActorRotation();
        for (int32 I=0;I<3;++I) TestTrue(TEXT("A place"),AtCounter(P,I));
        return true;
    });
    Settle();
    Step(TEXT("Everybody asks"),[Party,&P]{ for (const auto& In : P.Windows) Tap(In,EKeys::F); return true; });
    Step(TEXT("All at the same time"),[this,Party,Scene,&P,&S]
    {
        for (const auto& In : P.Windows) if (Talk(In)->Page()!=ETownServicePage::Menu || In.PC()->IsInputKeyDown(EKeys::F)) return false;
        S.Day=Shop(P[0])->Display();
        for (const auto& In : P.Windows)
        {
            TestTrue(TEXT("The host's display"),Shop(In)->Display()==S.Day);
            Job(In,ETownService::BuyClothes);
            TestTrue(TEXT("Open"),Counter(In)->IsOpen());
        }
        // The same piece for both of them, in the same moment.
        for (const auto& Cloth : S.Day)
            if (!Owns(P[1],Cloth) && !Owns(P[2],Cloth)) (TownClothes::IsHat(Cloth) ? S.Hat : S.Coat)=Cloth;
        if (!TestTrue(TEXT("New for both"),!S.Coat.IsNone() && !S.Hat.IsNone())) return true;
        S.Mine=Things(P[0]);
        P[2].Player()->Wallet->Restore(50);
        for (int32 I=1;I<3;++I)
        {
            Pick(P[I],TEXT("TailorPick"),S.Coat);
            Hit(P[I],TEXT("TailorTrade"));
            Hit(P[I],TEXT("TailorTrade"));
        }
        TestTrue(TEXT("Asked, nothing paid"),Waiting(P[1]) && Coins(P[1])==5000 && !Owns(P[1],S.Coat));
        TestTrue(TEXT("Too few coins, not even asked"),!Waiting(P[2]) && Said(P[2]).Contains(TEXT("모자라요")));
        return true;
    });
    Step(TEXT("Theirs"),[this,Party,Scene,&P,&S]
    {
        if (Waiting(P[1]) || P[0].Get<UTownDealSubsystem>()->Underway() || P[1].Get<UTownDealSubsystem>()->IsTelling()) return false;
        TestTrue(TEXT("Paid once"),Coins(P[1])==5000-TownClothes::Price(S.Coat) && Owns(P[1],S.Coat));
        TestTrue(TEXT("Nobody else's"),Coins(P[0])==5000 && Things(P[0])==S.Mine && Coins(P[2])==50 && !Owns(P[2],S.Coat));
        P[2].Player()->Wallet->Restore(5000);
        // There is one for everybody.
        Pick(P[2],TEXT("TailorPick"),S.Coat);
        Hit(P[2],TEXT("TailorTrade"));
        // The purse is emptied before the answer comes.
        Pick(P[1],TEXT("TailorPick"),S.Hat);
        Hit(P[1],TEXT("TailorTrade"));
        P[1].Player()->Wallet->Restore(7);
        return true;
    });
    Step(TEXT("One each"),[this,Party,Scene,&P,&S]
    {
        if (Waiting(P[1]) || Waiting(P[2]) || P[0].Get<UTownDealSubsystem>()->Underway()) return false;
        TestTrue(TEXT("The other has one too"),Owns(P[2],S.Coat) && Coins(P[2])==5000-TownClothes::Price(S.Coat));
        TestTrue(TEXT("No coin and no hat"),Coins(P[1])==7 && !Owns(P[1],S.Hat) && Said(P[1]).Contains(TEXT("모자라요")));
        P[1].Player()->Wallet->Restore(5000);
        Hit(P[2],TEXT("TailorWear"));
        TestTrue(TEXT("Put on"),TownClothes::Outfit(Look(P[2]))==S.Coat);
        // It is six in the morning on the host's computer, and the guest has not heard of it.
        Turn(P[0],S.Hat);
        Hit(P[1],TEXT("TailorTrade"));
        return TestTrue(TEXT("Asked for yesterday's"),Waiting(P[1]));
    });
    Step(TEXT("Seen by everybody"),[Party,Scene,&P,&S]
    {
        for (const auto& In : P.Windows) if (!(TownClothes::Outfit(See(In,P[2])->Style->Get())==S.Coat)) return false;
        return true;
    });
    Step(TEXT("Gone with the night"),[this,Party,Scene,&P,&S]
    {
        if (Waiting(P[1]) || !(Shop(P[1])->Display()==Shop(P[0])->Display()) || !(Shop(P[2])->Display()==Shop(P[0])->Display())) return false;
        TestTrue(TEXT("Not sold any more"),Coins(P[1])==5000 && !Owns(P[1],S.Hat) && Said(P[1]).Contains(TEXT("진열이 바뀌었어요")));
        for (const auto& Cloth : Shop(P[0])->Display())
            if (!Owns(P[1],Cloth) && !Owns(P[2],Cloth) && TownClothes::IsHat(Cloth)) S.Hat=Cloth;
        // What they bring back is counted on their own computer. What the other wears cannot be sold.
        Hit(P[1],TEXT("TailorBack"));
        Hit(P[2],TEXT("TailorBack"));
        for (int32 I=1;I<3;++I)
        {
            Job(P[I],ETownService::SellClothes);
            Pick(P[I],TEXT("TailorPick"),S.Coat);
            Hit(P[I],TEXT("TailorTrade"));
        }
        TestTrue(TEXT("Sold"),!Owns(P[1],S.Coat) && Coins(P[1])==5000+TownClothes::Price(S.Coat)/2);
        TestTrue(TEXT("Worn"),Owns(P[2],S.Coat) && Coins(P[2])==5000-TownClothes::Price(S.Coat));
        for (int32 I=1;I<3;++I)
        {
            P[I].Player()->Wallet->Restore(5000);
            Hit(P[I],TEXT("TailorBack"));
            Job(P[I],ETownService::BuyClothes);
            Pick(P[I],TEXT("TailorPick"),S.Hat);
            Hit(P[I],TEXT("TailorTrade"));
        }
        TestTrue(TEXT("Asked again"),Waiting(P[1]) && Waiting(P[2]));
        // One of them is gone before the answer, the other right after paying.
        P[1].Session()->Leave();
        return true;
    });
    Step(TEXT("Pays and goes"),[this,Party,Scene,&P,&S]
    {
        if (Waiting(P[2])) return false;
        TestTrue(TEXT("Paid"),Owns(P[2],S.Hat) && Coins(P[2])==5000-TownClothes::Price(S.Hat) && P[2].Get<UTownDealSubsystem>()->IsTelling());
        P[2].Session()->Leave();
        return true;
    });
    Step(TEXT("Both at home"),[Party,&P]{ return P[1].AtHome() && P[2].AtHome() && People(P[0])==1; });
    Step(TEXT("On their own islands"),[this,Party,Scene,Keeper,&P,&S]
    {
        TestTrue(TEXT("Nothing bought, nothing paid"),Coins(P[1])==5000 && !Owns(P[1],S.Hat) && IsGone(P[1]));
        TestTrue(TEXT("Still theirs"),Owns(P[2],S.Hat) && Owns(P[2],S.Coat) && Coins(P[2])==5000-TownClothes::Price(S.Hat) && TownClothes::Outfit(Look(P[2]))==S.Coat);
        TestEqual(TEXT("Nobody is waited for"),P[0].Get<UTownDealSubsystem>()->Underway(),0);
        auto* Closet=P[2].PC()->WardrobeDesk();
        if (!TestTrue(TEXT("Their wardrobe"),Closet->Open(P[2].PC()))) return true;
        Click(P[2],TEXT("WearTab"),1);
        Pick(P[2],TEXT("WearPick"),S.Hat);
        Hit(P[2],TEXT("WearSave"));
        TestTrue(TEXT("Worn at home"),TownClothes::Hat(Look(P[2]))==S.Hat && TownClothes::Hat(P[2].Player()->Style->Get())==S.Hat);
        // The host still stands there, alone. Bogeul turns back when the last talk is over.
        TestTrue(TEXT("Still at the counter"),Counter(P[0])->IsOpen() && Things(P[0])==S.Mine && Coins(P[0])==5000);
        Hit(P[0],TEXT("TailorLeave"));
        TestTrue(TEXT("Looks ahead again"),IsGone(P[0]) && Keeper() && Keeper()->GetActorRotation().Equals(S.Facing,.1) &&
            !Keeper()->GetAbilitySystemComponent()->HasMatchingGameplayTag(TownTags::Talking));
        return true;
    });
    Step(TEXT("In the files"),[this,Party,Scene,&P,&S]
    {
        const auto* Guest=P[2].Disk();
        const auto* Host=P[0].Disk();
        if (!Guest || Guest->Personal.Style.Hat!=Look(P[2]).Hat || !Host || !(Guest->Personal.Style==Look(P[2]))) return false;
        TestTrue(TEXT("The guest's"),Guest->Personal.Clothes.Num()==Things(P[2]) && Guest->Personal.Coins==Coins(P[2]));
        return TestTrue(TEXT("The host's"),Host->Personal.Clothes.Num()==S.Mine);
    });
    CloseWindows(this,Party);
    return true;
}
#endif
