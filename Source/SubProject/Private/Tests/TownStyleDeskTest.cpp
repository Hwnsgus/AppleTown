// The page for one's own look: choosing, leaving, saving, what is locked, a long list, a new island, a friend and the night.
#include "TownGuestTrip.h"
#include "TownStyleSample.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Player/Customization/TownStyleComponent.h"
#include "Player/Customization/TownStyleDesk.h"
#include "Player/Customization/TownStyleStage.h"
#include "Player/Customization/TownStyleSubsystem.h"
#include "Player/Phone/TownPhoneView.h"
#include "Town/Housing/TownRoomCamera.h"
#include "Town/Rest/TownRestSubsystem.h"
#include "Town/Session/TownNameSubsystem.h"

namespace TownStyleDeskTest
{
using namespace TownVisitTest;
using TownStyleTest::EKind;
using TownStyleTest::Style;

FString Wears(const AActor* User,const TCHAR* Joint)
{
    const auto* Piece=User ? FindObject<UStaticMeshComponent>(const_cast<AActor*>(User),Joint) : nullptr;
    return Piece && Piece->GetStaticMesh() ? Piece->GetStaticMesh()->GetName() : FString();
}

UTownStyleDesk* Desk(const FWindow& In) { return In.PC()->StyleDesk(); }
AActor* Star(const FWindow& In) { return Desk(In)->Stage() ? Desk(In)->Stage()->Star() : nullptr; }
void Press(const FWindow& In,const TCHAR* Button) { In.PC()->ClickBag(Button); }
void Tab(const FWindow& In,EKind Kind)
{
    for (int32 I=0;I<UTownStyleDesk::Tabs().Num();++I) if (UTownStyleDesk::Tabs()[I].Shape==Kind) Click(In,TEXT("StyleTab"),I);
}
void Pick(const FWindow& In,const TCHAR* Id)
{
    Click(In,TEXT("StylePick"),TownStyles::Options().IndexOfByPredicate([Id](const FTownStyleOption& Option){ return Option.Id==Id; }));
}
FTownStyle Chosen(const FWindow& In) { return UTownStyleSubsystem::Chosen(In.Player()); }
void Restore(const FWindow& In,const FTownStyle& Look) { In.Get<UTownStyleSubsystem>()->Restore(*In.Player(),Look); }
// What somebody wears who has come to the page in these tests. Nothing on the page may change it.
FTownStyle Clothes() { return Style({{EKind::Hat,TEXT("Hat.2")},{EKind::HatColor,TEXT("HatColor.4")},{EKind::Outfit,TEXT("Outfit.2")},{EKind::TopColor,TEXT("TopColor.3")}}); }
FTownStyle Dressed(FTownStyle Look,const FTownStyle& In)
{
    for (int32 I=0;I<int32(EKind::Count);++I) if (TownStyles::IsClothes(EKind(I))) Look.At(EKind(I))=In.At(EKind(I));
    return Look;
}

// Neither the model nor its camera is left, and the village is seen again.
bool IsGone(const FWindow& In)
{
    for (TActorIterator<ATownStyleStage> It(In.World());It;++It) if (!It->IsActorBeingDestroyed()) return false;
    for (TActorIterator<ATownMannequin> It(In.World());It;++It) if (!It->IsActorBeingDestroyed()) return false;
    return !In.PC()->IsStyling() && In.PC()->GetViewTarget()==In.Player();
}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTownStyleDeskTest,"SubProject.Phone.StyleDesk",EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FTownStyleDeskTest::RunTest(const FString& Parameters)
{
    using namespace TownStyleDeskTest;
    const auto Party=OpenWindows(this,1);
    if (!Party) return false;
    TownStyles::TestOptions()=TownStyleTest::Crowd();
    auto& P=*Party;
    const auto Step=[this](const TCHAR* Name,TFunction<bool()> Do){ ADD_LATENT_AUTOMATION_COMMAND(FTownGuestStep(this,Name,0.,MoveTemp(Do))); };
    Step(TEXT("A new island"),[this,Party,&P]
    {
        auto& Me=P[0];
        auto* View=Desk(Me);
        // Already in the clothes that came with the island, and in nothing else.
        const auto Given=Chosen(Me);
        TestTrue(TEXT("Dressed"),!Given.IsPlain() && Dressed({},Given)==Given && Me.Disk()->Personal.Style==Given);
        for (int32 I=0;I<int32(EKind::Count);++I) TestEqual(TEXT("A tab for everything but the clothes"),UTownStyleDesk::Offers(EKind(I)),!TownStyles::IsClothes(EKind(I)));
        TestTrue(TEXT("New"),Me.Get<UTownOrchardSaveSubsystem>()->IsKeeping() && Me.Get<UTownOrchardSaveSubsystem>()->IsNewIsland());
        TestFalse(TEXT("Not before the name"),View->Welcome(Me.PC()));
        Me.Get<UTownNameSubsystem>()->Choose(*Me.Player(),TEXT("토리"));
        // A list in which there is nothing to decide. Clothes do not count.
        TownStyles::TestOptions().RemoveAll([](const FTownStyleOption& Option){ return !TownStyles::IsClothes(Option.Kind) && &Option!=&TownStyles::Default(Option.Kind); });
        TestFalse(TEXT("Only if there is a choice"),View->HasChoice(*Me.Player()) || View->Welcome(Me.PC()));
        TownStyles::TestOptions()=TownStyleTest::Crowd();
        TestTrue(TEXT("Once after the name"),View->Welcome(Me.PC()) && View->IsFirst() && Me.PC()->IsStyling());
        TestTrue(TEXT("In these clothes"),View->Draft()==Given && Wears(Star(Me),TEXT("Hat"))==Wears(Me.Player(),TEXT("Hat")));
        Press(Me,TEXT("StyleRandom"));
        Press(Me,TEXT("StyleCancel"));
        TestTrue(TEXT("Skipped"),IsGone(Me) && Chosen(Me)==Given && Me.Disk()->Personal.Style==Given);
        TestFalse(TEXT("Not again"),View->Welcome(Me.PC()));
        Restore(Me,Clothes());
        return true;
    });
    Step(TEXT("From the phone"),[this,Party,&P]
    {
        auto& Me=P[0];
        Me.PC()->TogglePhone();
        TestTrue(TEXT("The app"),Me.PC()->Phone()->Apps().Contains(ETownPhoneApp::Style) && Me.PC()->Phone()->AppName(ETownPhoneApp::Style)==TEXT("내 모습"));
        Click(Me,TEXT("PhoneApp"),int32(ETownPhoneApp::Style));
        if (!TestTrue(TEXT("Open"),Me.PC()->IsStyling() && !Me.PC()->IsOnPhone() && !Desk(Me)->IsFirst() && Star(Me))) return true;
        TestTrue(TEXT("Its own camera"),Me.PC()->GetViewTarget()==Desk(Me)->Stage()->Camera());
        Me.PC()->TogglePhone();
        Me.PC()->ToggleBag();
        Me.PC()->ToggleCatalog();
        TestTrue(TEXT("Nothing opens over it"),Me.PC()->IsStyling() && !Me.PC()->IsOnPhone() && !Me.PC()->bBagOpen && !Me.PC()->IsReadingCatalog());
        P.From=Me.Player()->GetActorLocation();
        TownVisitTest::Press(Me,EKeys::W,true);
        P.Since=FPlatformTime::Seconds();
        return true;
    });
    Step(TEXT("Stands still"),[this,Party,&P]
    {
        auto& Me=P[0];
        if (FPlatformTime::Seconds()-P.Since<.4) return false;
        TownVisitTest::Press(Me,EKeys::W,false);
        return TestTrue(TEXT("The player waits"),FVector::Dist2D(P.From,Me.Player()->GetActorLocation())<1. && Me.PC()->IsStyling());
    });
    Step(TEXT("Chooses"),[this,Party,&P]
    {
        auto& Me=P[0];
        const FString Before=Wears(Me.Player(),TEXT("Head"));
        Pick(Me,TEXT("Face.2"));
        TestEqual(TEXT("Seen at once"),Wears(Star(Me),TEXT("Head")),FString(TEXT("SM_Miso_Head")));
        TestTrue(TEXT("Only on the model"),Wears(Me.Player(),TEXT("Head"))==Before && Chosen(Me)==Clothes() &&
            Me.Player()->Style->Get()==Clothes() && Desk(Me)->IsChanged());
        Pick(Me,TEXT("Hair.3"));
        TestTrue(TEXT("Only what the tab shows"),Desk(Me)->Draft().Hair.IsNone());
        Pick(Me,TEXT("Skin.4"));
        TestEqual(TEXT("A color of the tab"),Desk(Me)->Draft().Skin,FName(TEXT("Skin.4")));
        TestTrue(TEXT("Marked"),Desk(Me)->IsWorn(*TownStyles::Find(EKind::Skin,TEXT("Skin.4"))) && !Desk(Me)->IsWorn(TownStyles::Default(EKind::Skin)) &&
            Desk(Me)->IsWorn(*TownStyles::Find(EKind::Hat,TEXT("Hat.2"))));

        for (const TCHAR* Each : {TEXT("Hat.3"),TEXT("HatColor.2"),TEXT("Outfit.1"),TEXT("TopColor.2"),TEXT("BottomColor.2")}) Pick(Me,Each);
        TestTrue(TEXT("No clothes"),Dressed({},Desk(Me)->Draft())==Clothes());
        TestEqual(TEXT("The hat"),Wears(Star(Me),TEXT("Hat")),FString(TEXT("SM_CherryTree")));
        Tab(Me,EKind::Hair);
        Pick(Me,TEXT("Hair.3"));
        TestTrue(TEXT("Hair without the hat"),Desk(Me)->IsHatOff() && Wears(Star(Me),TEXT("Hat")).IsEmpty() && Wears(Star(Me),TEXT("Hair"))==TEXT("SM_Toto_Head"));
        TestEqual(TEXT("The hat stays chosen"),Desk(Me)->Draft().Hat,FName(TEXT("Hat.2")));
        Press(Me,TEXT("StyleHat"));
        TestTrue(TEXT("With the hat"),Wears(Star(Me),TEXT("Hat"))==TEXT("SM_CherryTree") && Wears(Star(Me),TEXT("Hair"))==TEXT("SM_Petal"));
        Press(Me,TEXT("StyleHat"));
        Tab(Me,EKind::Eyes);
        TestEqual(TEXT("On again elsewhere"),Wears(Star(Me),TEXT("Hat")),FString(TEXT("SM_CherryTree")));
        Tab(Me,EKind::Hair);

        // From the shop.
        const auto Kept=Desk(Me)->Draft();
        Pick(Me,TEXT("Hair.4"));
        TestTrue(TEXT("Locked"),Desk(Me)->IsLocked(*TownStyles::Find(EKind::Hair,TEXT("Hair.4"))) && Desk(Me)->Draft()==Kept && Said(Me)==TEXT("옷가게에서 살 수 있어요."));
        Pick(Me,TEXT("HairColor.8"));
        TestTrue(TEXT("A locked color"),Desk(Me)->Draft()==Kept);
        // Somebody without a hat.
        Press(Me,TEXT("StyleCancel"));
        Restore(Me,Style({{EKind::Hat,TEXT("Hat.None")}}));
        Desk(Me)->Open(Me.PC());
        Tab(Me,EKind::Hair);
        TestFalse(TEXT("No hat to take off"),Desk(Me)->HasBareHair());
        Press(Me,TEXT("StyleCancel"));
        Restore(Me,Clothes());
        return TestTrue(TEXT("With a hat again"),Desk(Me)->Open(Me.PC()) && !Desk(Me)->IsChanged());
    });
    Step(TEXT("Every line of the list"),[this,Party,&P]
    {
        auto& Me=P[0];
        TSet<int32> Seen;
        for (const auto& Each : UTownStyleDesk::Tabs())
        {
            Tab(Me,Each.Shape);
            auto Kinds=Each.Colors;
            Kinds.Add(Each.Shape);
            for (const auto Kind : Kinds)
                for (int32 I=0,Pages=Desk(Me)->Sheets(Kind);I<Pages;++I)
                {
                    const auto Shown=Desk(Me)->Shown(Kind);
                    TestTrue(TEXT("Fits"),!Shown.IsEmpty() && Shown.Num()<=(Kind<EKind::Skin ? UTownStyleDesk::Shapes : UTownStyleDesk::Colors));
                    Seen.Append(Shown);
                    Click(Me,TEXT("StyleNext"),int32(Kind));
                }
        }
        int32 All=0;
        for (const auto& Option : TownStyles::Options()) All+=!TownStyles::IsClothes(Option.Kind);
        return TestEqual(TEXT("All of them"),Seen.Num(),All);
    });
    Step(TEXT("Turns"),[this,Party,&P]
    {
        auto& Me=P[0];
        Tab(Me,EKind::Face);
        Desk(Me)->Update(0);
        const double Front=Star(Me)->GetActorRotation().Yaw;
        Press(Me,TEXT("StyleRight"));
        Desk(Me)->Update(0);
        TestEqual(TEXT("A button"),FMath::Abs(FMath::FindDeltaAngleDegrees(Front,Star(Me)->GetActorRotation().Yaw)),45.,.1);
        Me.PC()->TestPointer=FVector2D(200,300);
        TownVisitTest::Press(Me,EKeys::LeftMouseButton,true);
        Me.PC()->TestPointer=FVector2D(260,300);
        Desk(Me)->Update(0);
        const double Dragged=Star(Me)->GetActorRotation().Yaw;
        TestTrue(TEXT("Dragged"),FMath::Abs(FMath::FindDeltaAngleDegrees(Front,Dragged))<44.9 || FMath::Abs(FMath::FindDeltaAngleDegrees(Front,Dragged))>45.1);
        TownVisitTest::Press(Me,EKeys::LeftMouseButton,false);
        Me.PC()->TestPointer=FVector2D(400,300);
        Desk(Me)->Update(0);
        TestEqual(TEXT("Let go"),Star(Me)->GetActorRotation().Yaw,Dragged,.01);
        Me.PC()->TestPointer.Reset();
        return true;
    });
    Step(TEXT("By chance, and as in the beginning"),[this,Party,&P]
    {
        auto& Me=P[0];
        TSet<FName> Hairs;
        bool bClothes=true;
        for (int32 I=0;I<60;++I)
        {
            Press(Me,TEXT("StyleRandom"));
            Hairs.Add(Desk(Me)->Draft().Hair);
            bClothes&=Dressed({},Desk(Me)->Draft())==Clothes();
            for (int32 Kind=0;Kind<int32(EKind::Count);++Kind)
                TestFalse(TEXT("Nothing from the shop"),Desk(Me)->IsLocked(TownStyles::Worn(Desk(Me)->Draft(),EKind(Kind))));
        }
        TestTrue(TEXT("Different ones"),Hairs.Num()>4);
        TestTrue(TEXT("In the same clothes"),bClothes);
        Press(Me,TEXT("StylePlain"));
        TestTrue(TEXT("The first face in the same clothes"),!Desk(Me)->IsChanged() && Desk(Me)->Draft()==Clothes());
        Tab(Me,EKind::Face);
        Pick(Me,TEXT("Face.3"));
        TestTrue(TEXT("Something to lose"),Desk(Me)->IsChanged());
        // Escape.
        Tap(Me,EKeys::Escape);
        return true;
    });
    Step(TEXT("Left"),[this,Party,&P]
    {
        auto& Me=P[0];
        if (Me.PC()->IsStyling()) return false;
        TestTrue(TEXT("As before"),IsGone(Me) && Chosen(Me)==Clothes() && Wears(Me.Player(),TEXT("Head"))==TEXT("SM_Pip_Head"));
        TestTrue(TEXT("Opens again"),Desk(Me)->Open(Me.PC()) && Desk(Me)->Draft()==Clothes());
        Pick(Me,TEXT("Face.2"));
        Pick(Me,TEXT("Skin.3"));
        Press(Me,TEXT("StyleSave"));
        const auto Wanted=Dressed(Style({{EKind::Face,TEXT("Face.2")},{EKind::Skin,TEXT("Skin.3")}}),Clothes());
        return TestTrue(TEXT("Saved"),IsGone(Me) && Chosen(Me)==Wanted && Wears(Me.Player(),TEXT("Head"))==TEXT("SM_Miso_Head"));
    });
    Step(TEXT("On disk"),[this,Party,&P]
    {
        auto& Me=P[0];
        const auto* File=Me.Disk();
        if (!File || File->Personal.Style.Face!=TEXT("Face.2")) return false;
        TestTrue(TEXT("Everything"),File->Personal.Style==Chosen(Me) && File->Version==13);
        Me.Get<UTownStyleSubsystem>()->Restore(*Me.Player(),{});
        TestTrue(TEXT("Read again"),Me.Get<UTownOrchardSaveSubsystem>()->RestorePersonal(Me.Player(),File) && Wears(Me.Player(),TEXT("Head"))==TEXT("SM_Miso_Head"));
        // The page begins with what is worn.
        TestTrue(TEXT("Once more"),Desk(Me)->Open(Me.PC()) && Desk(Me)->Draft()==File->Personal.Style && Wears(Star(Me),TEXT("Head"))==TEXT("SM_Miso_Head"));
        Pick(Me,TEXT("Face.3"));
        // What the night does with everything that covers the screen.
        Me.Get<UTownRestSubsystem>()->OnNight.Broadcast();
        TestTrue(TEXT("The night"),IsGone(Me) && Chosen(Me)==File->Personal.Style && Wears(Me.Player(),TEXT("Head"))==TEXT("SM_Miso_Head"));
        // Somebody is taken out of their body.
        TestTrue(TEXT("And again"),Desk(Me)->Open(Me.PC()));
        auto* Body=Me.Player();
        Me.PC()->UnPossess();
        TestFalse(TEXT("Closed"),Me.PC()->IsStyling());
        Me.PC()->Possess(Body);
        return true;
    });
    CloseWindows(this,Party);
    ADD_LATENT_AUTOMATION_COMMAND(FDelayedFunctionLatentCommand([]{ TownStyles::TestOptions().Empty(); },.1f));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTownGuestStyleDeskTest,"SubProject.Multiplayer.StyleDeskPIE",EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FTownGuestStyleDeskTest::RunTest(const FString& Parameters)
{
    using namespace TownStyleDeskTest;
    const auto Party=OpenWindows(this,2);
    if (!Party) return false;
    // The island is closed on purpose.
    AddExpectedError(TEXT("BroadcastNetworkFailure"),EAutomationExpectedErrorFlags::Contains,0);
    TownStyles::TestOptions()=TownStyleTest::Crowd();
    auto& P=*Party;
    const auto Trip=Begin(*this,Party);
    const auto& Step=Trip.Step;
    const auto Pause=[Step,Party,&P](double Seconds)
    {
        Step(TEXT("A moment"),[Party,&P]{ P.Since=FPlatformTime::Seconds(); return true; });
        Step(TEXT("Passed"),[Party,&P,Seconds]{ return FPlatformTime::Seconds()-P.Since>Seconds; });
    };
    Step(TEXT("Both try something on"),[this,Party,&P]
    {
        for (const auto& In : P.Windows)
        {
            // In the first lines, which are then the clothes they own.
            In.Get<UTownStyleSubsystem>()->Restore(*In.Player(),{});
            if (!TestTrue(TEXT("Open"),Desk(In)->Open(In.PC()))) return true;
            Pick(In,TEXT("Face.2"));
            TestEqual(TEXT("On the model"),Wears(Star(In),TEXT("Head")),FString(TEXT("SM_Miso_Head")));
        }
        return true;
    });
    // Longer than a card takes, and longer than the game keeps somebody who is out of range.
    Pause(6.5);
    Step(TEXT("Nobody else sees it"),[this,Party,&P]
    {
        for (const auto& In : P.Windows)
        {
            TestEqual(TEXT("The host"),Wears(See(In,P[0]),TEXT("Head")),FString(TEXT("SM_Pip_Head")));
            TestEqual(TEXT("The guest"),Wears(See(In,P[1]),TEXT("Head")),FString(TEXT("SM_Pip_Head")));
            int32 Models=0;
            for (TActorIterator<ATownMannequin> It(In.World());It;++It) ++Models;
            TestEqual(TEXT("Only their own models"),Models,2);
            Press(In,TEXT("StyleSave"));
            TestTrue(TEXT("Put away"),IsGone(In));
        }
        return true;
    });
    Step(TEXT("Seen once it is saved"),[Party,&P]
    {
        for (const auto& In : P.Windows) for (const auto& Who : P.Windows) if (Wears(See(In,Who),TEXT("Head"))!=TEXT("SM_Miso_Head")) return false;
        return true;
    });
    Step(TEXT("The night, for both"),[this,Party,&P]
    {
        for (const auto& In : P.Windows)
        {
            TestTrue(TEXT("Open"),Desk(In)->Open(In.PC()));
            Pick(In,TEXT("Face.3"));
        }
        for (const auto& In : P.Windows) In.Get<UTownRestSubsystem>()->OnNight.Broadcast();
        for (const auto& In : P.Windows) TestTrue(TEXT("Put away"),IsGone(In) && Chosen(In).Face==TEXT("Face.2"));
        // The island closes while the guest is choosing.
        TestTrue(TEXT("The original again"),P[1].Get<UTownStyleSubsystem>()->Choose(*P[1].Player(),{}));
        TestTrue(TEXT("Named"),P[1].Get<UTownNameSubsystem>()->Choose(*P[1].Player(),TEXT("하늘")));
        TestFalse(TEXT("Nobody is asked on a friend's island"),Desk(P[1])->Welcome(P[1].PC()));
        TestTrue(TEXT("Open again"),Desk(P[1])->Open(P[1].PC()));
        Pick(P[1],TEXT("Face.3"));
        P.Since=FPlatformTime::Seconds();
        return true;
    });
    Step(TEXT("The island closes"),[Party,&P]
    {
        if (FPlatformTime::Seconds()-P.Since<1.) return false;
        P[0].Session()->Close();
        return true;
    });
    Step(TEXT("At home"),[this,Party,&P]
    {
        if (!P[1].AtHome()) return false;
        TestTrue(TEXT("Nothing is left"),IsGone(P[1]) && Chosen(P[1]).IsPlain() && Wears(P[1].Player(),TEXT("Head"))==TEXT("SM_Pip_Head"));
        // This island is not new any more: a game from before, with a name and no look.
        TestTrue(TEXT("Kept"),P[1].Get<UTownOrchardSaveSubsystem>()->IsKeeping() && !UTownNameSubsystem::Chosen(P[1].Player()).IsEmpty());
        TestFalse(TEXT("Does not open by itself"),Desk(P[1])->Welcome(P[1].PC()) || P[1].PC()->IsStyling());
        return TestTrue(TEXT("Still opens from the phone"),Desk(P[1])->Open(P[1].PC()));
    });
    CloseWindows(this,Party);
    ADD_LATENT_AUTOMATION_COMMAND(FDelayedFunctionLatentCommand([]{ TownStyles::TestOptions().Empty(); },.1f));
    return true;
}
#endif
