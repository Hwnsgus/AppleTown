#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "AbilitySystemComponent.h"
#include "Business/Cafe/TownCafeStaffSubsystem.h"
#include "Core/GAS/TownInteractAbility.h"
#include "Core/GAS/TownRestAbility.h"
#include "Core/Interaction/TownInteractionPoint.h"
#include "Core/Inventory/TownInventoryComponent.h"
#include "Core/Time/TownClockSubsystem.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "HAL/FileManager.h"
#include "Kismet/GameplayStatics.h"
#include "NPC/Character/TownNPCCharacter.h"
#include "NPC/Personality/TownResidentData.h"
#include "NPC/Schedule/TownRoutineSubsystem.h"
#include "NPC/TownNeighborSubsystem.h"
#include "Object/Building/TownDoor.h"
#include "Object/Furniture/TownFurniture.h"
#include "Player/Catalog/TownFurnitureBookComponent.h"
#include "Player/Character/TownPlayerCharacter.h"
#include "Player/UI/TownHUD.h"
#include "TimerManager.h"
#include "Town/Decoration/TownDecorationSubsystem.h"
#include "Town/Decoration/TownResidentInteriors.h"
#include "Town/Environment/TownGrid.h"
#include "Town/Housing/TownRoomSubsystem.h"
#include "Town/Save/TownOrchardSave.h"
#include "UnrealClient.h"
#if WITH_EDITOR
#include "Editor.h"
#include "Misc/AutomationTest.h"
#include "Tests/AutomationEditorCommon.h"
#endif

namespace TownInteriorTest
{
const FName Homes[]={TEXT("Miso"),TEXT("Toto"),TEXT("Lumi"),TEXT("Bomi"),TEXT("Nari")};

bool Through(ATownPlayerCharacter* User,FName Address)
{
    for (TActorIterator<ATownDoor> It(User->GetWorld());It;++It)
    {
        if (It->bExit!=Address.IsNone() || (!It->bExit && It->Address!=Address) || It->bPassage) continue;
        FVector Place=It->bExit ? It->Point->GetComponentLocation()+FVector(79,0,0) : It->Landing();
        if (!It->bExit) Place.Z=92;
        User->SetActorLocation(Place,false,nullptr,ETeleportType::TeleportPhysics);
        User->GetAbilitySystemComponent()->TryActivateAbilityByClass(UTownInteractAbility::StaticClass());
        return User->GetWorld()->GetSubsystem<UTownRoomSubsystem>()->IsChangingRooms();
    }
    return false;
}

struct FTour
{
    int32 Index=0,Step=0;
    double Next=.5,Until=FPlatformTime::Seconds()+100;
    FString Error;

    bool Finish(const TCHAR* Why)
    {
        Error=FString::Printf(TEXT("Interior %d step %d: %s"),Index,Step,Why);
        return true;
    }

    bool Advance(float Delay,UWorld* World)
    {
        ++Step;
        Next=World->GetTimeSeconds()+Delay;
        return false;
    }

    bool Update(UWorld* World,bool bGallery)
    {
        if (FPlatformTime::Seconds()>Until) return Finish(TEXT("timed out"));
        if (!World || !World->HasBegunPlay() || World->GetTimeSeconds()<Next) return false;
        auto* PC=World->GetFirstPlayerController();
        auto* User=PC ? PC->GetPawn<ATownPlayerCharacter>() : nullptr;
        auto* HUD=PC ? Cast<ATownHUD>(PC->GetHUD()) : nullptr;
        auto* Rooms=World->GetSubsystem<UTownRoomSubsystem>();
        if (!User || !HUD || HUD->IsLoadingVillage() || Rooms->IsChangingRooms()) return false;
        auto* Layout=World->GetSubsystem<UTownDecorationSubsystem>();
        auto* Routines=World->GetSubsystem<UTownRoutineSubsystem>();
        auto* Clock=World->GetSubsystem<UTownClockSubsystem>();
        if (Index==UE_ARRAY_COUNT(Homes)) return true;
        const FName Home=Homes[Index];
        auto* Host=World->GetSubsystem<UTownNeighborSubsystem>()->ResidentAt(Home);
        if (!Host) return Finish(TEXT("missing resident"));
        const auto Snap=[&](const FString& Suffix)
        {
            if (!bGallery) return;
            const auto Folder=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("InteriorGallery"));
            IFileManager::Get().MakeDirectory(*Folder,true);
            FScreenshotRequest::RequestScreenshot(Folder/(Home.ToString()+Suffix+TEXT(".png")),false,false);
        };
        const auto OnFurniture=[&](bool bBed)
        {
            const auto* ASC=Host->GetAbilitySystemComponent();
            const auto Piece=Host->Routine->Target();
            return !Host->IsHidden() && !Piece.Item.IsNone() && Layout->PieceAt(Home,Piece.Cell)==Piece &&
                Host->GetAttachParentActor() && Host->GetAttachParentActor()==Layout->PieceActor(Home,Piece.Cell) &&
                ASC->HasMatchingGameplayTag(bBed ? TownTags::Lying : TownTags::Sitting) &&
                ASC->HasMatchingGameplayTag(TownTags::Asleep)==bBed;
        };
        switch (Step)
        {
        case 0:
            if (Index==0)
            {
                World->GetSubsystem<UTownCafeStaffSubsystem>()->Stop();
                Routines->Start();
                if (bGallery) HUD->bShowHUD=false;
            }
            Clock->SkipTo(ETownPhase::Afternoon);
            if (!Routines->Send(*Host,ETownErrand::Home,true) || !Through(User,Home)) return Finish(TEXT("enter"));
            return Advance(1.4f,World);
        case 1:
        {
            if (Rooms->CurrentAddress()!=Home || !OnFurniture(false)) return Finish(TEXT("seat"));
            const auto Pieces=Layout->Pieces(Home);
            const auto Expected=TownResidentInteriors::ForHome(Home);
            if (Pieces.Num()!=Expected.Num()) return Finish(TEXT("piece count"));
            const auto* Grid=Rooms->CurrentGrid();
            FTownWalkMap Walk;
            Walk.Build(*World,*Grid,*Layout,Home);
            TArray<FVector> Route;
            for (int32 Y=0;Y<8;++Y)
                for (int32 X=0;X<8;++X)
                {
                    const FIntPoint Cell(X,Y);
                    if (Y>=6 && (X==3 || X==4) && !Walk.IsOpen(Cell)) return Finish(TEXT("front step"));
                    if (Walk.IsOpen(Cell) && !Walk.Find(Grid->CellCenter({3,6}),Cell,Route))
                        return Finish(*FString::Printf(TEXT("unreachable %d,%d"),X,Y));
                }
            const auto Bag=User->Inventory->Snapshot();
            for (const auto& Piece : Expected)
            {
                const auto Far=Piece.Cell+Piece.Size()-FIntPoint(1,1);
                if (!Pieces.Contains(Piece) || Layout->PieceAt(Home,Far)!=Piece ||
                    Layout->Take(User,Far)!=ETownEditResult::ResidentOwned || Layout->Rotate(Far)!=ETownEditResult::ResidentOwned ||
                    Layout->TakeFrom(User,Home,{Far})!=ETownEditResult::ResidentOwned) return Finish(TEXT("protected piece"));
            }
            if (User->Inventory->Snapshot()!=Bag || Layout->Snapshot().Rooms.Contains(Home)) return Finish(TEXT("free item"));
            UE_LOG(LogTemp,Display,TEXT("%s: %d furnishings, sitting on %s"),*Home.ToString(),Pieces.Num(),*Host->Routine->Target().Item.ToString());
            if (bGallery)
            {
                // Keep the entry clear in the photo and turn the visitor towards the host.
                User->SetActorLocationAndRotation(Grid->CellCenter({4,7})+FVector(0,0,92),FRotator::ZeroRotator,
                    false,nullptr,ETeleportType::TeleportPhysics);
            }
            Snap(TEXT(""));
            return Advance(.5f,World);
        }
        case 2:
            // The night owl has no scheduled bedtime. Exercise that bed only in PIE with a temporary profile.
            if (Host->Resident->Personality==ETownPersonality::Grumpy)
            {
                if (bGallery) { Step=4; return false; }
                Host->Resident=DuplicateObject<UTownResidentData>(Host->Resident,Host);
                Host->Resident->Personality=ETownPersonality::Shy;
            }
            Clock->SkipTo(ETownPhase::Night);
            return Advance(1.5f,World);
        case 3:
            if (!OnFurniture(true)) return Finish(TEXT("bed"));
            UE_LOG(LogTemp,Display,TEXT("%s asleep on %s"),*Home.ToString(),*Host->Routine->Target().Item.ToString());
            Snap(TEXT("Sleep"));
            return Advance(.5f,World);
        case 4:
            if (!Through(User,NAME_None)) return Finish(TEXT("exit"));
            ++Index;
            Step=-1;
            return Advance(.6f,World);
        }
        return Finish(TEXT("invalid step"));
    }
};

void Photograph(UWorld* World,TSharedRef<FTour> Tour)
{
    if (!Tour->Update(World,true))
    {
        FTimerHandle Timer;
        World->GetTimerManager().SetTimer(Timer,FTimerDelegate::CreateWeakLambda(World,
            [World,Tour]{ Photograph(World,Tour); }),.1f,false);
        return;
    }
    if (!Tour->Error.IsEmpty()) { UE_LOG(LogTemp,Error,TEXT("%s"),*Tour->Error); }
    else { UE_LOG(LogTemp,Display,TEXT("InteriorGallery finished")); }
    FPlatformMisc::RequestExit(false);
}

FAutoConsoleCommandWithWorld Gallery(TEXT("Town.InteriorGallery"),TEXT("Visit the five residents in -game -TownNoSave"),
    FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* World)
    {
        if (!GIsEditor && World && World->WorldType==EWorldType::Game && World->GetMapName().EndsWith(TEXT("L_Orchard")) &&
            FParse::Param(FCommandLine::Get(),TEXT("TownNoSave"))) Photograph(World,MakeShared<FTour>());
    }));
}

#if WITH_EDITOR
DEFINE_LATENT_AUTOMATION_COMMAND_TWO_PARAMETER(FTownTourHomes,FAutomationTestBase*,Test,TSharedPtr<TownInteriorTest::FTour>,Tour);
bool FTownTourHomes::Update()
{
    if (!Tour->Update(GEditor->PlayWorld,false)) return false;
    if (!Tour->Error.IsEmpty()) Test->AddError(Tour->Error);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTownResidentInteriors,"SubProject.Residents.InteriorsPIE",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FTownResidentInteriors::RunTest(const FString& Parameters)
{
    FAutomationEditorCommonUtils::LoadMap(FPaths::ProjectContentDir()/TEXT("SubProject/Town/Orchard/L_Orchard.umap"));
    ADD_LATENT_AUTOMATION_COMMAND(FStartPIECommand(false));
    ADD_LATENT_AUTOMATION_COMMAND(FTownTourHomes(this,MakeShared<TownInteriorTest::FTour>()));
    ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
    return true;
}

namespace TownInteriorTest
{
struct FReload
{
    int32 Step=0;
    double Until=FPlatformTime::Seconds()+60;
};
}

DEFINE_LATENT_AUTOMATION_COMMAND_TWO_PARAMETER(FTownReloadHome,FAutomationTestBase*,Test,TSharedPtr<TownInteriorTest::FReload>,Run);
bool FTownReloadHome::Update()
{
    using E=ETownEditResult;
    if (FPlatformTime::Seconds()>Run->Until)
    {
        Test->AddError(FString::Printf(TEXT("Reload timed out at step %d"),Run->Step));
        return true;
    }
    UWorld* World=GEditor->PlayWorld;
    if (!World || !World->HasBegunPlay() || World->GetTimeSeconds()<.5f) return false;
    auto* Rooms=World->GetSubsystem<UTownRoomSubsystem>();
    if (Rooms->IsChangingRooms()) return false;
    auto* User=World->GetFirstPlayerController()->GetPawn<ATownPlayerCharacter>();
    auto* Saves=World->GetSubsystem<UTownOrchardSaveSubsystem>();
    auto* Layout=World->GetSubsystem<UTownDecorationSubsystem>();
    const FName Home(TEXT("Miso"));
    const FTownFurnishing Chair{TownItems::Chair,{0,0}};
    const auto Defaults=TownResidentInteriors::ForHome(Home);
    auto Reload=[&](UTownOrchardSave* Save)
    {
        TArray<uint8> Bytes;
        if (!UGameplayStatics::SaveGameToMemory(Save,Bytes)) return false;
        auto* Read=Cast<UTownOrchardSave>(UGameplayStatics::LoadGameFromMemory(Bytes));
        return Read && Saves->Restore(User,Read) && Saves->Restore(User,Read);
    };
    auto Matches=[&](bool bExtra)
    {
        const auto Pieces=Layout->Pieces(Home);
        int32 Visible=0;
        for (TActorIterator<ATownFurniture> It(World);It;++It)
            if (It->GetLevel()==Rooms->CurrentGrid()->GetLevel() && !It->IsActorBeingDestroyed()) ++Visible;
        for (const auto& Piece : Defaults) if (!Pieces.Contains(Piece)) return false;
        return Pieces.Num()==Defaults.Num()+int32(bExtra) && Visible==Pieces.Num() && Pieces.Contains(Chair)==bExtra;
    };
    switch (Run->Step++)
    {
    case 0:
    {
        World->GetSubsystem<UTownRoutineSubsystem>()->Stop();
        World->GetSubsystem<UTownNeighborSubsystem>()->OpenHome(User,Home);
        auto* Old=Saves->Capture(User);
        Old->SetVersion(12);
        Old->Island.Layout.Rooms.Add(Home,{{8,8},{Chair}});
        if (!Test->TestTrue(TEXT("Open a v12 room"),Reload(Old) && TownInteriorTest::Through(User,Home))) return true;
        return false;
    }
    case 1:
    {
        if (!Test->TestTrue(TEXT("Original single chair stays alone and belongs to the player"),
            Rooms->CurrentAddress()==Home && Layout->Pieces(Home)==TArray<FTownFurnishing>{Chair} &&
            !Layout->Snapshot().Rooms.FindChecked(Home).bUseResidentFurniture && Layout->Take(User,Chair.Cell)==E::Ok)) return true;
        auto* Empty=Saves->Capture(User);
        Empty->SetVersion(12);
        Empty->Island.Layout.Rooms.Add(Home,{{8,8},{}});
        Test->TestTrue(TEXT("Empty v12 room receives the full design once"),Reload(Empty) && Matches(false));
        Test->TestTrue(TEXT("No entry also restores defaults"),Reload(Saves->Capture(User)) && Matches(false));
        Test->TestTrue(TEXT("Only the chair is known"),User->FurnitureBook->Count()==1 && User->FurnitureBook->Knows(Chair.Item));
        const auto Slot=User->Inventory->FindSlot(Chair.Item);
        Test->TestTrue(TEXT("Personal chair can be added and rotated"),Layout->Place(User,Slot,Chair)==E::Ok &&
            Layout->Rotate(Chair.Cell)==E::Ok && Layout->At(Chair.Cell).Turns==1);
        for (int32 I=0;I<3;++I) Test->TestTrue(TEXT("Turn back"),Layout->Rotate(Chair.Cell)==E::Ok);
        auto* Mixed=Saves->Capture(User);
        const auto* Saved=Mixed->Island.Layout.Rooms.Find(Home);
        if (!Test->TestTrue(TEXT("Only player furniture saved"),Saved && Saved->bUseResidentFurniture &&
            Saved->Furniture==TArray<FTownFurnishing>{Chair})) return true;
        Test->TestTrue(TEXT("Reload a furnished room twice"),Reload(Mixed) && Matches(true) && User->FurnitureBook->Count()==1);
        Test->TestTrue(TEXT("Leave with extra chair"),TownInteriorTest::Through(User,NAME_None));
        return false;
    }
    case 2:
        Test->TestTrue(TEXT("Reload a closed room and revisit"),Reload(Saves->Capture(User)) && TownInteriorTest::Through(User,Home));
        return false;
    case 3:
    {
        Test->TestTrue(TEXT("Same room and just one chair to collect"),Matches(true) && Layout->Take(User,Chair.Cell)==E::Ok &&
            Layout->Take(User,Chair.Cell)==E::Empty && User->Inventory->Count(Chair.Item)==1);
        Test->TestTrue(TEXT("After collection only defaults return"),Reload(Saves->Capture(User)) && Matches(false) &&
            User->FurnitureBook->Count()==1);
        // A later design now overlaps the player's saved chair on the far half of a sofa.
        auto* Changed=Saves->Capture(User);
        const FTownFurnishing Personal{Chair.Item,{4,2}};
        Changed->Island.Layout.Rooms.Add(Home,{{8,8},{Personal},true});
        Test->TestTrue(TEXT("Keep the personal piece and omit the whole overlapping default"),Reload(Changed) &&
            Layout->At(Personal.Cell)==Personal && Layout->At({3,2}).Item.IsNone() &&
            Layout->Pieces(Home).Num()==Defaults.Num() && Layout->Take(User,Personal.Cell)==E::Ok && Matches(false));
        return true;
    }
    default: return true;
    }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTownResidentLayoutSave,"SubProject.Residents.InteriorSavePIE",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FTownResidentLayoutSave::RunTest(const FString& Parameters)
{
    FAutomationEditorCommonUtils::LoadMap(FPaths::ProjectContentDir()/TEXT("SubProject/Town/Orchard/L_Orchard.umap"));
    ADD_LATENT_AUTOMATION_COMMAND(FStartPIECommand(false));
    ADD_LATENT_AUTOMATION_COMMAND(FTownReloadHome(this,MakeShared<TownInteriorTest::FReload>()));
    ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
    return true;
}
#endif
#endif
