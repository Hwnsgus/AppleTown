#pragma once

#include "Town/Session/TownVisitSubsystem.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
#include "AbilitySystemComponent.h"
#include "Core/Audio/TownFeedback.h"
#include "Core/GAS/TownInteractAbility.h"
#include "Core/Interaction/TownInteractionPoint.h"
#include "Core/Interaction/TownInteractionSubsystem.h"
#include "Core/Inventory/TownInventoryComponent.h"
#include "Core/Time/TownClockSubsystem.h"
#include "Core/Wallet/TownWalletComponent.h"
#include "Editor.h"
#include "Engine/GameInstance.h"
#include "Engine/LocalPlayer.h"
#include "EngineUtils.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerState.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/AutomationTest.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "NPC/Character/TownNPCCharacter.h"
#include "Object/Building/TownDoor.h"
#include "Player/Character/TownPlayerCharacter.h"
#include "Player/Decoration/TownDecorator.h"
#include "Player/Input/TownController.h"
#include "Settings/LevelEditorPlaySettings.h"
#include "TimerManager.h"
#include "UObject/UObjectIterator.h"
#include "Tests/AutomationEditorCommon.h"
#include "Town/Decoration/TownDecorationSubsystem.h"
#include "Town/Environment/TownGrid.h"
#include "Town/Environment/TownIslandSubsystem.h"
#include "Town/Environment/TownWalkMap.h"
#include "Town/Harvest/TownHarvestSubsystem.h"
#include "Town/Housing/TownRoomSubsystem.h"
#include "Town/Museum/TownMuseumSubsystem.h"
#include "Town/Save/TownOrchardSave.h"
#include "Town/Save/TownSaveClaims.h"
#include "Town/Session/TownSessionSubsystem.h"
#include "Town/Shop/TownShopSubsystem.h"

// Several windows of the game in one editor, for tests in which people visit each other.
namespace TownVisitTest
{
// One window of the game. Its world changes with every trip, the window stays.
struct FWindow
{
    TWeakObjectPtr<UGameInstance> Game;
    FString Slot;
    int32 Seed=0;
    FTownIslandRecord Island;

    UWorld* World() const { return Game.IsValid() ? Game->GetWorld() : nullptr; }
    ATownController* PC() const { return World() ? Cast<ATownController>(Game->GetFirstLocalPlayerController(World())) : nullptr; }
    ATownPlayerCharacter* Player() const { return PC() ? PC()->GetPawn<ATownPlayerCharacter>() : nullptr; }
    template<typename T> T* Get() const { return World()->GetSubsystem<T>(); }
    UTownSessionSubsystem* Session() const { return Game->GetSubsystem<UTownSessionSubsystem>(); }
    const UTownOrchardSave* Disk() const { return Cast<UTownOrchardSave>(UGameplayStatics::LoadGameFromSlot(Slot,0)); }
    bool AtHome() const
    {
        return Player() && Player()->HasActorBegunPlay() && World()->GetNetMode()!=NM_Client && !World()->bIsTearingDown &&
            World()->GetTimeSeconds()>.6 && !Get<UTownVisitSubsystem>()->IsAway();
    }
    bool Away() const
    {
        return Player() && World()->GetNetMode()==NM_Client && Get<UTownVisitSubsystem>()->IsAway() && !Get<UTownVisitSubsystem>()->IsArriving();
    }
};

struct FParty
{
    FString Slot=TEXT("Visit_")+FGuid::NewGuid().ToString();
    TArray<FWindow> Windows;
    FString Address;
    FString OldCommands;
    FVector Direction=FVector::ZeroVector;
    FKey Key;
    FVector From=FVector::ZeroVector;
    double Since=0;
    double HostFast=0,OtherFast=0;
    FTownFurnishing Chair;
    FWindow& operator[](int32 I) { return Windows[I]; }
};

inline bool SameIsland(const FTownIslandRecord& A,const FTownIslandRecord& B)
{
    return FTownIslandRecord::StaticStruct()->CompareScriptStruct(&A,&B,0);
}

// The character of somebody else, seen in this window.
inline ATownPlayerCharacter* See(const FWindow& In,const FWindow& Whom)
{
    const auto* State=Whom.Player() ? Whom.Player()->GetPlayerState() : nullptr;
    for (TActorIterator<ATownPlayerCharacter> It(In.World());State && It;++It)
        if (It->GetPlayerState() && It->GetPlayerState()->GetPlayerId()==State->GetPlayerId()) return *It;
    return nullptr;
}

inline void Press(const FWindow& Window,FKey Key,bool bDown)
{
    Window.PC()->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),Key,bDown ? IE_Pressed : IE_Released,FPlatformTime::Cycles64()));
}

inline int32 People(const FWindow& Window)
{
    int32 Count=0;
    for (TActorIterator<ATownPlayerCharacter> It(Window.World());It;++It) ++Count;
    return Count;
}

template<typename T> T* Named(const FWindow& In,const FString& Name)
{
    for (TActorIterator<T> It(In.World());It;++It) if (It->GetName()==Name) return *It;
    return nullptr;
}

// Puts somebody where they can use one thing of this kind. People with different sides do not stand in each other's way.
inline UTownInteractionPoint* StandAt(const FWindow& In,ATownCharacterBase& User,ETownAction Action,TFunctionRef<bool(const AActor&)> Suits,int32 Side=0)
{
    auto* Actions=In.Get<UTownInteractionSubsystem>();
    const double Height=User.GetActorLocation().Z;
    for (TObjectIterator<UTownInteractionPoint> It;It;++It)
    {
        if (It->GetWorld()!=In.World() || It->Action!=Action || !It->GetOwner() || !Suits(*It->GetOwner())) continue;
        for (int32 Turn=0;Turn<16;++Turn)
        {
            FVector Place=It->GetComponentLocation()+FRotator(0,(Turn+Side*5)*22.5,0).Vector()*(It->Radius+105.);
            Place.Z=Height;
            if (!User.TeleportTo(Place,FRotator::ZeroRotator,false,false)) continue;
            FHitResult Floor;
            if (In.World()->LineTraceSingleByChannel(Floor,Place,Place-FVector(0,0,130),ECC_Visibility) &&
                Actions->CheckInteraction(&User,*It)==ETownInteractionResult::Available && Actions->FindNearest(&User)==*It) return *It;
        }
    }
    return nullptr;
}

// The last notice on somebody's screen.
inline FString Said(const FWindow& In) { return In.Get<UTownFeedback>()->Message().ToString(); }

// A key has to be down for a frame to count.
inline void Tap(const FWindow& In,FKey Key)
{
    Press(In,Key,true);
    FTimerHandle Up;
    In.World()->GetTimerManager().SetTimer(Up,FTimerDelegate::CreateWeakLambda(In.PC(),[In,Key]{ if (In.PC()) Press(In,Key,false); }),.06f,false);
}

// The host's copy follows a guest who was put somewhere.
inline void Follow(FParty& P,int32 Who)
{
    if (Who) See(P[0],P[Who])->SetActorLocation(P[Who].Player()->GetActorLocation(),false,nullptr,ETeleportType::TeleportPhysics);
}

inline UTownInteractionPoint* Stand(FParty& P,int32 Who,ETownAction Action,TFunctionRef<bool(const AActor&)> Suits,int32 Side=0)
{
    auto* Point=StandAt(P[Who],*P[Who].Player(),Action,Suits,Side);
    Follow(P,Who);
    return Point;
}
}

// Repeats a step until it is done. Anything slower than the limit is a failure with that name.
DEFINE_LATENT_AUTOMATION_COMMAND_FOUR_PARAMETER(FTownGuestStep,FAutomationTestBase*,Test,FString,Name,double,Started,TFunction<bool()>,Step);
inline bool FTownGuestStep::Update()
{
    if (Test->HasAnyErrors()) return true;
    if (Started<=0)
    {
        Started=FPlatformTime::Seconds();
        UE_LOG(LogTemp,Display,TEXT("Visit step: %s"),*Name);
    }
    if (Step()) return true;
    if (FPlatformTime::Seconds()-Started<30) return false;
    Test->AddError(Name+TEXT(" took too long"));
    return true;
}

// Opens this many windows, each at home on an island of its own, and opens the first island to visitors.
inline TSharedPtr<TownVisitTest::FParty> OpenWindows(FAutomationTestBase* Test,int32 Count)
{
    using namespace TownVisitTest;
    if (!FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()).Contains(TEXT("/Saved/DecorQA/")))
    {
        Test->AddError(TEXT("Run through Tools/Dev/test.ps1. This test never touches the player's own folder."));
        return nullptr;
    }
    auto Party=MakeShared<FParty>();
    // Never listens to other computers.
    Party->OldCommands=FCommandLine::Get();
    FCommandLine::Append(TEXT(" -multihome=127.0.0.1"));
    UTownOrchardSaveSubsystem::TestSlot=Party->Slot;
    FAutomationEditorCommonUtils::LoadMap(FPaths::ProjectContentDir()/TEXT("SubProject/Town/Orchard/L_Orchard.umap"));
    auto* Settings=DuplicateObject(GetDefault<ULevelEditorPlaySettings>(),GetTransientPackage());
    Settings->SetPlayNetMode(EPlayNetMode::PIE_Standalone);
    Settings->SetRunUnderOneProcess(true);
    Settings->SetPlayNumberOfClients(Count);
    Settings->bLaunchSeparateServer=false;
    FRequestPlaySessionParams Params;
    Params.EditorPlaySettings=Settings;
    GEditor->RequestPlaySession(Params);
    ADD_LATENT_AUTOMATION_COMMAND(FTownGuestStep(Test,TEXT("Opening the windows"),0.,[Party,Count]
    {
        Party->Windows.Reset();
        for (const auto& Context : GEngine->GetWorldContexts())
            if (Context.WorldType==EWorldType::PIE && Context.OwningGameInstance)
                Party->Windows.Add({Context.OwningGameInstance.Get()});
        if (Party->Windows.Num()!=Count) return false;
        for (const auto& Window : Party->Windows) if (!Window.AtHome()) return false;
        return true;
    }));
    ADD_LATENT_AUTOMATION_COMMAND(FTownGuestStep(Test,TEXT("Settling in"),0.,[Test,Party,Count]
    {
        auto& P=*Party;
        for (int32 I=0;I<Count;++I)
        {
            auto& Window=P[I];
            Window.Slot=Window.Game->GetSubsystem<UTownSaveClaims>()->Claim(P.Slot);
            Window.Player()->Wallet->Restore(100+I);
            Window.Player()->Inventory->TryAdd(TownItems::Apple,3);
            // Everybody's own island and calendar are different.
            Test->TestTrue(TEXT("Island"),Window.Get<UTownIslandSubsystem>()->Restore(2027+I));
            Window.Get<UTownClockSubsystem>()->Restore(I ? 1300.+I : 20000.,I ? UTownClockSubsystem::LegacyDate() : FDateTime(2026,10,5));
            Window.Seed=2027+I;
        }
        TSet<FString> Names;
        for (const auto& Window : P.Windows) Names.Add(Window.Slot);
        Test->TestTrue(TEXT("Every window has its own file"),Names.Num()==Count && P[0].Slot==P.Slot);
        // Furniture and a path, so that guests have something to see.
        auto& Host=P[0];
        auto* Layout=Host.Get<UTownDecorationSubsystem>();
        Host.Player()->Inventory->TryAdd(TownItems::Chair,2);
        const auto* Grid=Layout->IslandGrid();
        const FIntPoint First=Grid->EditableStart();
        int32 Put=0;
        for (int32 Cell=0;Cell<Grid->Editable.X*Grid->Editable.Y && Put<2;++Cell)
        {
            const FIntPoint At=First+FIntPoint(Cell%Grid->Editable.X,Cell/Grid->Editable.X);
            if (!Put)
            {
                P.Chair={TownItems::Chair,At,1};
                Put+=Layout->Place(Host.Player(),Host.Player()->Inventory->FindSlot(TownItems::Chair),P.Chair)==ETownEditResult::Ok;
            }
            else Put+=Layout->IslandPiece(At).Item.IsNone() && Layout->Paint(At,ETownPath::Deck)==ETownEditResult::Ok;
        }
        Test->TestEqual(TEXT("Chair and path"),Put,2);
        Test->TestTrue(TEXT("Opened"),Host.Session()->Open(17777) && Host.Session()->IsOpen() && Host.Session()->Port()>0);
        Test->TestFalse(TEXT("Opened once"),Host.Session()->Open(17777));
        P.Address=FString::Printf(TEXT("127.0.0.1:%d"),Host.Session()->Port());
        P.Since=FPlatformTime::Seconds();
        return true;
    }));
    return Party;
}

inline void CloseWindows(FAutomationTestBase* Test,TSharedPtr<TownVisitTest::FParty> Party)
{
    ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
    ADD_LATENT_AUTOMATION_COMMAND(FDelayedFunctionLatentCommand([Party]
    {
        UTownOrchardSaveSubsystem::TestSlot.Reset();
        FCommandLine::Set(*Party->OldCommands);
    },.5f));
}

// Sends a guest over. The island on disk is remembered as it was on the way out.
inline bool Visit(TownVisitTest::FParty& P,int32 Who)
{
    return P[Who].Session()->Join(P.Address);
}
#endif
