// Close-up in-game gallery and material verification for realistic collectibles.
#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "AbilitySystemComponent.h"
#include "Business/Startup/TownBusinessSubsystem.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/Art/TownIndoorFinish.h"
#include "Core/GAS/TownInteractAbility.h"
#include "Core/Inventory/TownInventoryComponent.h"
#include "Core/Inventory/TownItems.h"
#include "Core/Time/TownClockSubsystem.h"
#include "Core/Wallet/TownWalletComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "HAL/FileManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Misc/AutomationTest.h"
#include "Misc/Paths.h"
#include "Object/Building/TownCounter.h"
#include "Object/Building/TownDoor.h"
#include "Object/Collectible/TownFireworks.h"
#include "Object/Collectible/TownPickup.h"
#include "Player/Catalog/TownFurnitureBookComponent.h"
#include "Player/Character/TownPlayerCharacter.h"
#include "Player/Input/TownController.h"
#include "Player/UI/TownHUD.h"
#include "TimerManager.h"
#include "Town/Decoration/TownDecorationSubsystem.h"
#include "Town/Environment/TownGrid.h"
#include "Town/Harvest/TownField.h"
#include "Town/Harvest/TownHarvestSubsystem.h"
#include "Town/Housing/TownRoomSubsystem.h"
#include "Town/Museum/TownExhibit.h"
#include "Town/Museum/TownMuseumSubsystem.h"
#include "UnrealClient.h"
#if WITH_EDITOR
#include "ShaderCompiler.h"
#endif

namespace TownRealFindsGallery
{
struct FState
{
    TWeakObjectPtr<ACameraActor> Camera;
    TArray<TWeakObjectPtr<AActor>> Props;
    TWeakObjectPtr<ATownFireworks> Fireworks;
    FVector Clearing = FVector::ZeroVector;
};

FState GState;

void ClearProps()
{
    for (const auto& Weak : GState.Props)
        if (auto* Actor = Weak.Get()) Actor->Destroy();
    GState.Props.Reset();
    if (auto* FW = GState.Fireworks.Get()) FW->Destroy();
    GState.Fireworks.Reset();
}

void LookAt(UWorld* World, ATownController* PC, const FVector& Target, const FVector& Offset, float Fov = 45.f)
{
    auto* Cam = GState.Camera.Get();
    if (!Cam)
    {
        Cam = World->SpawnActor<ACameraActor>(Target + Offset, (-Offset).Rotation());
        GState.Camera = Cam;
    }
    Cam->SetActorLocationAndRotation(Target + Offset, (-Offset).Rotation());
    Cam->GetCameraComponent()->SetFieldOfView(Fov);
    PC->SetViewTarget(Cam);
}

void Stage(UWorld* World, int32 Step)
{
    using namespace TownItems;
    auto* PC = Cast<ATownController>(World->GetFirstPlayerController());
    auto* User = PC ? PC->GetPawn<ATownPlayerCharacter>() : nullptr;
    auto* HUD = PC ? Cast<ATownHUD>(PC->GetHUD()) : nullptr;
    const auto Later = [World, Step](float Delay, bool Repeat = false)
    {
        FTimerHandle Handle;
        World->GetTimerManager().SetTimer(Handle, FTimerDelegate::CreateWeakLambda(World, [World, Step, Repeat]
            { Stage(World, Repeat ? Step : Step + 1); }), Delay, false);
    };
    if (!User || !HUD)
    {
        UE_LOG(LogTemp, Error, TEXT("RealFindsGallery has no player"));
        FPlatformMisc::RequestExit(false);
        return;
    }
#if WITH_EDITOR
    if (GShaderCompilingManager && GShaderCompilingManager->IsCompiling()) { Later(.4f, true); return; }
#endif
    if (HUD->IsLoadingVillage()) { Later(.3f, true); return; }

    auto* Rooms = World->GetSubsystem<UTownRoomSubsystem>();
    auto* Layout = World->GetSubsystem<UTownDecorationSubsystem>();
    auto* Museum = World->GetSubsystem<UTownMuseumSubsystem>();
    auto* Clock = World->GetSubsystem<UTownClockSubsystem>();
    const auto Press = [&] { User->GetAbilitySystemComponent()->TryActivateAbilityByClass(UTownInteractAbility::StaticClass()); };
    const auto Stand = [&](FVector Place, float Yaw = 180.f)
    {
        Place.Z = 92.f;
        User->SetActorLocationAndRotation(Place, FRotator(0.f, Yaw, 0.f), false, nullptr, ETeleportType::TeleportPhysics);
    };
    const auto Door = [&](FName Address, bool bPassage)
    {
        for (TActorIterator<ATownDoor> It(World); It; ++It)
            if (!It->bExit && It->bPassage == bPassage && It->Address == Address)
                Stand(It->Landing(), It->GetActorRotation().Yaw + 180.f);
    };
    const auto At = [&](FName Address) { return !Rooms->IsChangingRooms() && Rooms->CurrentAddress() == Address; };
    const auto Snap = [&](const TCHAR* Name, bool bShowUI = false)
    {
        const auto Folder = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("RealFindsGallery"));
        IFileManager::Get().MakeDirectory(*Folder, true);
        FScreenshotRequest::RequestScreenshot(Folder / (FString(Name) + TEXT(".png")), bShowUI, false);
        Later(.6f);
    };

    const FName Hall = UTownMuseumSubsystem::Hall;
    const FName Fruits = TEXT("MuseumFruit");
    const FName Fossils = TEXT("MuseumFossil");

    switch (Step)
    {
    case 0:
    {
        ClearProps();
        GState.Camera.Reset();
        Clock->StartAt(FDateTime(2032, 5, 6, 11));
        auto* Grid = Layout->IslandGrid();
        FIntPoint Center(64, 58);
        for (int32 Y = 48; Y < 72; ++Y)
        {
            bool bFound = false;
            for (int32 X = 52; X < 78; ++X)
            {
                bool bClear = true;
                for (int32 I = -2; I <= 2 && bClear; ++I)
                    for (int32 J = -2; J <= 2 && bClear; ++J)
                        bClear = Layout->FreeSoil({X + I, Y + J});
                if (bClear) { Center = {X, Y}; bFound = true; break; }
            }
            if (bFound) break;
        }
        GState.Clearing = Grid ? Grid->CellCenter(Center) : FVector(0.f, 0.f, 0.f);
        // 1. Ground collectibles spawned via ATownPickup using TownForageSubsystem's normal random yaw range (-40..+40)
        const FName Ground[] = {Flower, Shell, Stone, Branch};
        const float ForageYaws[] = {-18.f, 14.f, -22.f, 16.f};
        auto* Harvest = World->GetSubsystem<UTownHarvestSubsystem>();
        for (int32 I = 0; I < 4; ++I)
        {
            const FVector Pos = GState.Clearing + FVector(0.f, (I - 1.5f) * 56.f, 12.f);
            if (auto* Drop = Harvest->SpawnItem(Ground[I], Pos, Pos, 0.f, true))
            {
                Drop->SetActorRotation(FRotator(0.f, ForageYaws[I], 0.f));
                GState.Props.Add(Drop);
            }
        }
        HUD->bShowHUD = false;
        LookAt(World, PC, GState.Clearing + FVector(0.f, 0.f, 15.f), FVector(-245.f, 0.f, 118.f), 48.f);
        Later(1.5f);
        break;
    }
    case 1: Snap(TEXT("OutdoorGround")); break;
    case 2:
    {
        ClearProps();
        // 2. Five seasonal collectibles floating outdoors at TownNetSubsystem scale (1.4x)
        const TCHAR* SeasonMeshes[] = {TEXT("SM_Snowflake"), TEXT("SM_Petal"), TEXT("SM_MapleLeaf"), TEXT("SM_GinkgoLeaf"), TEXT("SM_Ember")};
        for (int32 I = 0; I < 5; ++I)
        {
            const FVector Pos = GState.Clearing + FVector(0.f, (I - 2.f) * 36.f, 74.f);
            if (auto* Model = TownField::Show(World, Pos, SeasonMeshes[I]))
            {
                Model->SetActorScale3D(FVector(1.4f));
                Model->SetActorRotation(FRotator(8.f, 172.f, 10.f * (I % 2 ? 1 : -1)));
                GState.Props.Add(Model);
            }
        }
        LookAt(World, PC, GState.Clearing + FVector(0.f, 0.f, 74.f), FVector(-245.f, 0.f, 34.f), 46.f);
        Later(1.2f);
        break;
    }
    case 3: Snap(TEXT("OutdoorSeasons")); break;
    case 4:
    {
        // 3. Summer evening ember glow + fireworks spark compatibility check
        Clock->StartAt(FDateTime(2032, 7, 15, 20));
        GState.Fireworks = World->SpawnActor<ATownFireworks>();
        if (GState.Fireworks.IsValid())
        {
            GState.Fireworks->AddBurst(GState.Clearing + FVector(120.f, 0.f, 40.f));
            GState.Fireworks->Animate(1.1f);
        }
        LookAt(World, PC, GState.Clearing + FVector(0.f, 76.f, 74.f), FVector(-115.f, 0.f, 18.f), 42.f);
        Later(1.2f);
        break;
    }
    case 5: Snap(TEXT("OutdoorEmberNight")); break;
    case 6:
    {
        ClearProps();
        Clock->StartAt(FDateTime(2032, 5, 6, 11));
        // 4. Five realistic beetles in outdoor sunlight
        const TCHAR* BeetleMeshes[] = {TEXT("SM_RhinoBeetle"), TEXT("SM_StagBeetle"), TEXT("SM_LonghornBeetle"), TEXT("SM_JewelBeetle"), TEXT("SM_FlowerBeetle")};
        for (int32 I = 0; I < 5; ++I)
        {
            const FVector Pos = GState.Clearing + FVector(0.f, (I - 2.f) * 42.f, 10.f);
            if (auto* Model = TownField::Show(World, Pos, BeetleMeshes[I]))
            {
                Model->SetActorRotation(FRotator(0.f, 215.f, 0.f));
                GState.Props.Add(Model);
            }
        }
        LookAt(World, PC, GState.Clearing + FVector(0.f, 0.f, 10.f), FVector(-180.f, 0.f, 185.f), 48.f);
        Later(1.2f);
        break;
    }
    case 7: Snap(TEXT("OutdoorBeetles")); break;
    case 8:
    {
        ClearProps();
        if (auto* Cam = GState.Camera.Get()) Cam->Destroy();
        GState.Camera.Reset();
        PC->SetViewTarget(User);
        // Donate everything so all museum plinths display their real models
        Museum->Restore(UTownMuseumSubsystem::Wanted());
        Door(Hall, false);
        Press();
        Later(2.f);
        break;
    }
    case 9:
    {
        if (!At(Hall)) { Later(.3f, true); return; }
        User->SetActorHiddenInGame(true);
        // 5. Museum central hall ground material plinths (Flower and Shell close-up; Branch and Stone logged)
        FVector RightSum = FVector::ZeroVector;
        int32 RightCount = 0;
        for (TActorIterator<ATownExhibit> It(World); It; ++It)
        {
            if (UTownMuseumSubsystem::SectionOf(It->Item) == TEXT("Material") && It->Model->IsVisible())
            {
                if (It->Item == Flower || It->Item == Shell)
                {
                    RightSum += It->Model->Bounds.Origin;
                    ++RightCount;
                }
                UE_LOG(LogTemp, Display, TEXT("Hall exhibit %s at %s mat0=%s"),
                    *It->Item.ToString(), *It->Model->Bounds.Origin.ToString(), *GetNameSafe(It->Model->GetMaterial(0)));
            }
        }
        const FVector Aim = RightCount > 0 ? RightSum / RightCount : Rooms->CurrentGrid()->GetActorLocation() + FVector(0.f, 0.f, 95.f);
        LookAt(World, PC, Aim, FVector(-185.f, 0.f, 75.f), 50.f);
        Later(1.2f);
        break;
    }
    case 10: Snap(TEXT("MuseumHallGround")); break;
    case 11:
    {
        User->SetActorHiddenInGame(false);
        if (auto* Cam = GState.Camera.Get()) Cam->Destroy();
        GState.Camera.Reset();
        PC->SetViewTarget(User);
        Door(Fossils, true);
        Press();
        Later(2.f);
        break;
    }
    case 12:
    {
        if (!At(Fossils)) { Later(.3f, true); return; }
        // 6. Museum Fossil wing close-ups: Fossils + Amber + Beetles using exact mesh bounds origins
        TArray<FVector> FossilPts;
        for (TActorIterator<ATownExhibit> It(World); It; ++It)
        {
            if (!It->Model->IsVisible()) continue;
            if (It->Item == FossilAmmonite || It->Item == FossilTrilobite || It->Item == FossilFish || It->Item == FossilLeaf)
            {
                FossilPts.Add(It->Model->Bounds.Origin);
                UE_LOG(LogTemp, Display, TEXT("Fossil exhibit %s at %s slots=%d mat0=%s"),
                    *It->Item.ToString(), *It->Model->Bounds.Origin.ToString(), It->Model->GetNumMaterials(), *GetNameSafe(It->Model->GetMaterial(0)));
            }
        }
        FVector Aim = Rooms->CurrentGrid()->GetActorLocation() + FVector(0.f, 0.f, 65.f);
        if (!FossilPts.IsEmpty())
        {
            Aim = FVector::ZeroVector;
            for (const FVector& P : FossilPts) Aim += P;
            Aim /= FossilPts.Num();
        }
        LookAt(World, PC, Aim, FVector(-290.f, -80.f, 165.f), 52.f);
        Later(1.2f);
        break;
    }
    case 13: Snap(TEXT("MuseumFossils")); break;
    case 14:
    {
        // Tight close-up of FossilAmber (2-slot translucent shell + inner insect)
        FVector AmberPos = Rooms->CurrentGrid()->GetActorLocation();
        for (TActorIterator<ATownExhibit> It(World); It; ++It)
            if (It->Item == FossilAmber && It->Model->IsVisible()) { AmberPos = It->Model->Bounds.Origin; break; }
        LookAt(World, PC, AmberPos, FVector(-76.f, -22.f, 28.f), 36.f);
        Later(1.f);
        break;
    }
    case 15: Snap(TEXT("MuseumAmberClose")); break;
    case 16:
    {
        // Close-up of FossilEgg, FossilFish, and FossilLeaf brightness comparison next to dinosaur skull
        FVector EggPos = Rooms->CurrentGrid()->GetActorLocation();
        for (TActorIterator<ATownExhibit> It(World); It; ++It)
            if (It->Item == FossilEgg && It->Model->IsVisible()) { EggPos = It->Model->Bounds.Origin; break; }
        LookAt(World, PC, EggPos + FVector(0.f, 20.f, 10.f), FVector(-145.f, -30.f, 55.f), 46.f);
        Later(1.f);
        break;
    }
    case 17: Snap(TEXT("MuseumEggClose")); break;
    case 18:
    {
        // Close-up of FossilFish and FossilAmmonite side-by-side
        FVector FishPos = Rooms->CurrentGrid()->GetActorLocation();
        FVector AmmoPos = FishPos;
        for (TActorIterator<ATownExhibit> It(World); It; ++It)
        {
            if (It->Item == FossilFish && It->Model->IsVisible()) FishPos = It->Model->Bounds.Origin;
            if (It->Item == FossilAmmonite && It->Model->IsVisible()) AmmoPos = It->Model->Bounds.Origin;
        }
        LookAt(World, PC, (FishPos + AmmoPos) * 0.5f, FVector(-220.f, 0.f, 95.f), 48.f);
        Later(1.f);
        break;
    }
    case 19: Snap(TEXT("MuseumFishAmmonite")); break;
    case 20:
    {
        // Close-up of realistic beetle exhibits on one side of MuseumFossil
        FVector BeetlePos = Rooms->CurrentGrid()->GetActorLocation();
        for (TActorIterator<ATownExhibit> It(World); It; ++It)
            if (It->Item == StagBeetle && It->Model->IsVisible()) { BeetlePos = It->Model->Bounds.Origin; break; }
        LookAt(World, PC, BeetlePos, FVector(-86.f, 20.f, 68.f), 42.f);
        Later(1.f);
        break;
    }
    case 21: Snap(TEXT("MuseumBeetles")); break;
    case 22:
    {
        if (auto* Cam = GState.Camera.Get()) Cam->Destroy();
        GState.Camera.Reset();
        PC->SetViewTarget(User);
        Door(Hall, true);
        Press();
        Later(2.f);
        break;
    }
    case 23:
    {
        if (!At(Hall)) { Later(.3f, true); return; }
        Door(Fruits, true);
        Press();
        Later(2.f);
        break;
    }
    case 24:
    {
        if (!At(Fruits)) { Later(.3f, true); return; }
        // 7. Museum Fruit wing: close-up of seasonal exhibits (Snowflake and Petal on adjacent plinths)
        FVector SeasonPos = Rooms->CurrentGrid()->GetActorLocation();
        int32 Count = 0;
        FVector Sum = FVector::ZeroVector;
        for (TActorIterator<ATownExhibit> It(World); It; ++It)
            if ((It->Item == Snowflake || It->Item == Petal) && It->Model->IsVisible())
            {
                Sum += It->Model->Bounds.Origin;
                ++Count;
            }
        if (Count > 0) SeasonPos = Sum / Count;
        LookAt(World, PC, SeasonPos, FVector(-145.f, 220.f, 95.f), 50.f);
        Later(1.2f);
        break;
    }
    case 25: Snap(TEXT("MuseumSeasons")); break;
    case 26:
    {
        // Return to Hall, exit to island, then enter own shop to shoot Flower and Shell on ATownCounter
        if (auto* Cam = GState.Camera.Get()) Cam->Destroy();
        GState.Camera.Reset();
        PC->SetViewTarget(User);
        Door(Hall, true);
        Press();
        Later(2.f);
        break;
    }
    case 27:
    {
        if (!At(Hall)) { Later(.3f, true); return; }
        for (TActorIterator<ATownDoor> It(World); It; ++It)
            if (It->bExit) Stand(It->Landing() - It->GetActorForwardVector() * 60.f, It->GetActorRotation().Yaw + 180.f);
        Press();
        Later(2.f);
        break;
    }
    case 28:
    {
        if (!At(NAME_None)) { Later(.3f, true); return; }
        User->Wallet->Restore(2000);
        Door(UTownBusinessSubsystem::Hall, false);
        Press();
        Later(2.5f);
        break;
    }
    case 29:
    {
        if (!At(UTownBusinessSubsystem::Hall)) { Later(.3f, true); return; }
        auto* Shop = World->GetSubsystem<UTownBusinessSubsystem>();
        Shop->Found(User, TEXT("Sundries"), TEXT("반짝 잡화점"));
        Later(.6f);
        break;
    }
    case 30:
    {
        auto* Interior = Layout->RoomFinish();
        auto* FlowerMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/SubProject/Object/Collectible/SM_Flower.SM_Flower"));
        auto* ShellMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/SubProject/Object/Collectible/SM_Shell.SM_Shell"));
        auto* ClothMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/SubProject/Object/Collectible/SM_Cloth.SM_Cloth"));
        FVector CounterAim = Rooms->CurrentGrid()->GetActorLocation() + FVector(0.f, 0.f, 95.f);
        FVector CounterEyeOffset = FVector(135.f, 0.f, 65.f);
        for (TActorIterator<ATownCounter> It(World); It; ++It)
        {
            It->SetGoods(0, FlowerMesh, Interior);
            It->SetGoods(1, ShellMesh, Interior);
            It->SetGoods(2, ClothMesh, Interior);
            CounterAim = It->GetActorTransform().TransformPosition(FVector(10.f, 0.f, 96.f));
            CounterEyeOffset = It->GetActorTransform().TransformVector(FVector(135.f, 0.f, 68.f));
            break;
        }
        User->SetActorHiddenInGame(true);
        LookAt(World, PC, CounterAim, CounterEyeOffset, 46.f);
        Later(1.2f);
        break;
    }
    case 31: Snap(TEXT("ShopCounterFinds")); break;
    case 32:
    {
        User->SetActorHiddenInGame(false);
        // 8. Bag and Catalog UI icons for the new realistic collectibles
        HUD->bShowHUD = true;
        if (auto* Book = User->FindComponentByClass<UTownFurnitureBookComponent>())
            for (const FName Item : UTownMuseumSubsystem::Wanted()) Book->Discover(Item);
        for (int32 I = User->Inventory->Capacity - 1; I >= 0; --I)
            while (!User->Inventory->GetSlot(I).IsEmpty() && User->Inventory->GetSlot(I).Item != Rod)
                User->Inventory->RemoveAt(I);
        const FName Sample[] = {
            FossilAmmonite, FossilTrilobite, FossilFish, FossilAmber,
            RhinoBeetle, StagBeetle, LonghornBeetle, JewelBeetle, FlowerBeetle,
            Snowflake, Petal, MapleLeaf, GinkgoLeaf, Ember,
            Flower, Shell, Stone, Branch
        };
        for (const FName Item : Sample) User->Inventory->TryAdd(Item, 1);
        PC->ToggleBag();
        Later(.6f);
        break;
    }
    case 33: Snap(TEXT("BagIcons"), true); break;
    case 34:
    {
        PC->ToggleBag();
        PC->ToggleCatalog();
        PC->ClickBag(FName(TEXT("CatalogChapter"), 4)); // Fossil
        Later(.5f);
        break;
    }
    case 35: Snap(TEXT("CatalogFossils"), true); break;
    case 36:
    {
        PC->ClickBag(FName(TEXT("CatalogChapter"), 6)); // Season
        Later(.5f);
        break;
    }
    case 37: Snap(TEXT("CatalogSeasons"), true); break;
    case 38:
    {
        PC->ClickBag(FName(TEXT("CatalogChapter"), 7)); // Insect
        Later(.5f);
        break;
    }
    case 39: Snap(TEXT("CatalogBeetles"), true); break;
    case 40:
    {
        PC->ClickBag(FName(TEXT("CatalogChapter"), 5)); // Material
        Later(.5f);
        break;
    }
    case 41: Snap(TEXT("CatalogMaterials"), true); break;
    default:
        UE_LOG(LogTemp, Display, TEXT("RealFindsGallery finished"));
        FPlatformMisc::RequestExit(false);
    }
}

FAutoConsoleCommandWithWorld Gallery(TEXT("Town.RealFindsGallery"), TEXT("Capture realistic collectibles outdoors, in museum, and in UI"),
    FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* World)
    {
        if (GIsEditor || !World || World->WorldType != EWorldType::Game || !World->GetMapName().EndsWith(TEXT("L_Orchard")) ||
            !FParse::Param(FCommandLine::Get(), TEXT("TownNoSave"))) return;
        Stage(World, 0);
    }));
}

#if WITH_EDITOR
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTownRealFindsMaterialsTest, "SubProject.Museum.RealFindsMaterials",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FTownRealFindsMaterialsTest::RunTest(const FString& Parameters)
{
    auto* Orchard = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/SubProject/Core/Art/M_Orchard.M_Orchard"));
    auto* Interior = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/SubProject/Core/Art/M_Interior.M_Interior"));
    TestNotNull(TEXT("M_Orchard loaded"), Orchard);
    TestNotNull(TEXT("M_Interior loaded"), Interior);

    const TCHAR* Meshes[] = {
        TEXT("SM_Rose0"), TEXT("SM_Rose1"), TEXT("SM_Rose2"),
        TEXT("SM_FossilAmmonite"), TEXT("SM_FossilTrilobite"), TEXT("SM_FossilFish"), TEXT("SM_FossilLeaf"),
        TEXT("SM_FossilTooth"), TEXT("SM_FossilFootprint"), TEXT("SM_FossilEgg"), TEXT("SM_FossilAmber"),
        TEXT("SM_RhinoBeetle"), TEXT("SM_StagBeetle"), TEXT("SM_LonghornBeetle"), TEXT("SM_JewelBeetle"), TEXT("SM_FlowerBeetle"),
        TEXT("SM_Snowflake"), TEXT("SM_Petal"), TEXT("SM_MapleLeaf"), TEXT("SM_GinkgoLeaf"), TEXT("SM_Ember"),
        TEXT("SM_Flower"), TEXT("SM_Shell"), TEXT("SM_Stone"), TEXT("SM_Branch")
    };
    for (const TCHAR* Name : Meshes)
    {
        auto* Mesh = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/SubProject/Object/Collectible/%s.%s"), Name, Name));
        if (!TestNotNull(FString(Name) + TEXT(" loaded"), Mesh)) continue;
        const int32 ExpectedSlots = FCString::Strcmp(Name, TEXT("SM_FossilAmber")) == 0 ? 2 : 1;
        TestEqual(FString(Name) + TEXT(" slot count"), Mesh->GetStaticMaterials().Num(), ExpectedSlots);
        for (int32 Slot = 0; Slot < Mesh->GetStaticMaterials().Num(); ++Slot)
        {
            UMaterialInterface* Mat = Mesh->GetMaterial(Slot);
            TestTrue(FString::Printf(TEXT("%s slot %d uses RealFinds material"), Name, Slot), Mat && Mat != Orchard && Mat != Interior);
            float Horizon = -1.f;
            const bool bHasHorizon = Mat && Mat->GetScalarParameterValue(FMaterialParameterInfo(TEXT("Horizon")), Horizon);
            TestTrue(FString::Printf(TEXT("%s slot %d has Horizon=1"), Name, Slot), bHasHorizon && FMath::IsNearlyEqual(Horizon, 1.f));
        }
    }

    // Verify ATownExhibit and ATownCounter indoor material switching and override cleanup on mesh change.
    UWorld* World = UWorld::CreateWorld(EWorldType::None, false);
    if (!TestNotNull(TEXT("Transient world created"), World)) return false;

    auto* Exhibit = World->SpawnActor<ATownExhibit>();
    Exhibit->Item = TownItems::FossilAmber;
    Exhibit->Show(true);
    TestEqual(TEXT("Amber exhibit has 2 slots"), Exhibit->Model->GetNumMaterials(), 2);
    for (int32 Slot = 0; Slot < 2; ++Slot)
    {
        auto* MID = Cast<UMaterialInstanceDynamic>(Exhibit->Model->GetMaterial(Slot));
        float Horizon = -1.f;
        TestTrue(FString::Printf(TEXT("Amber exhibit slot %d disables horizon"), Slot),
            MID && MID->GetScalarParameterValue(FMaterialParameterInfo(TEXT("Horizon")), Horizon) && FMath::IsNearlyEqual(Horizon, 0.f));
    }

    // Switch exhibit to a vertex-color item (Apple): must use M_Interior with no leftover overrides.
    Exhibit->Item = TownItems::Apple;
    Exhibit->Show(true);
    TestEqual(TEXT("Apple exhibit keeps M_Interior"), Exhibit->Model->GetMaterial(0), Interior);
    TestEqual(TEXT("No leftover second override on Apple"), Exhibit->Model->OverrideMaterials.Num(), 1);

    // Switch back to a textured collectible: must restore textured material with Horizon=0.
    Exhibit->Item = TownItems::FossilAmmonite;
    Exhibit->Show(true);
    {
        auto* MID = Cast<UMaterialInstanceDynamic>(Exhibit->Model->GetMaterial(0));
        float Horizon = -1.f;
        TestTrue(TEXT("Ammonite exhibit uses textured DMI with Horizon=0"),
            MID && MID->Parent != Interior && MID->GetScalarParameterValue(FMaterialParameterInfo(TEXT("Horizon")), Horizon) && FMath::IsNearlyEqual(Horizon, 0.f));
    }

    // Verify ATownCounter::SetGoods preserves textured Flower/Shell while applying Interior to BreadLoaf.
    auto* Counter = World->SpawnActor<ATownCounter>();
    auto* FlowerMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/SubProject/Object/Collectible/SM_Flower.SM_Flower"));
    auto* BreadMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/SubProject/Business/Startup/SM_BreadLoaf.SM_BreadLoaf"));
    if (TestNotNull(TEXT("FlowerMesh"), FlowerMesh) && TestNotNull(TEXT("BreadMesh"), BreadMesh))
    {
        UStaticMeshComponent* Good0 = nullptr;
        for (UActorComponent* Comp : Counter->GetComponents())
            if (auto* MeshComp = Cast<UStaticMeshComponent>(Comp); MeshComp && MeshComp->GetFName() == FName(TEXT("Good"), 1))
                { Good0 = MeshComp; break; }
        if (TestNotNull(TEXT("Counter Good0"), Good0))
        {
            Counter->SetGoods(0, FlowerMesh, Interior);
            auto* FlowerMID = Cast<UMaterialInstanceDynamic>(Good0->GetMaterial(0));
            float Horizon = -1.f;
            TestTrue(TEXT("Counter Flower keeps textured material with Horizon=0"),
                FlowerMID && FlowerMID->GetScalarParameterValue(FMaterialParameterInfo(TEXT("Horizon")), Horizon) && FMath::IsNearlyEqual(Horizon, 0.f));

            Counter->SetGoods(0, BreadMesh, Interior);
            TestEqual(TEXT("Counter Bread uses M_Interior"), Good0->GetMaterial(0), Interior);

            // Empty Finish must leave mesh on its default material with no overrides.
            Counter->SetGoods(0, FlowerMesh, nullptr);
            TestEqual(TEXT("Counter with null Finish clears overrides"), Good0->OverrideMaterials.Num(), 0);
        }
    }

    // Verify ATownPickup turns Flower and Shell visual 180 degrees while keeping Stone at 0.
    auto* Pickup = World->SpawnActor<ATownPickup>();
    auto* PickupVisual = Pickup ? Pickup->FindComponentByClass<UStaticMeshComponent>() : nullptr;
    if (TestNotNull(TEXT("Pickup visual"), PickupVisual))
    {
        Pickup->Release(TownItems::Flower, FVector::ZeroVector, 0.f, true);
        TestTrue(TEXT("Flower pickup visual turns 180"), FMath::IsNearlyEqual(PickupVisual->GetRelativeRotation().Yaw, 180.f, 0.1f));
        Pickup->Release(TownItems::Shell, FVector::ZeroVector, 0.f, true);
        TestTrue(TEXT("Shell pickup visual turns 180"), FMath::IsNearlyEqual(PickupVisual->GetRelativeRotation().Yaw, 180.f, 0.1f));
        Pickup->Release(TownItems::Stone, FVector::ZeroVector, 0.f, true);
        TestTrue(TEXT("Stone pickup visual stays 0"), FMath::IsNearlyEqual(PickupVisual->GetRelativeRotation().Yaw, 0.f, 0.1f));
    }

    World->DestroyWorld(false);
    return true;
}
#endif
#endif
