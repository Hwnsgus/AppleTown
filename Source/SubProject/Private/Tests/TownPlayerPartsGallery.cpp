// Offscreen comparison with DA_Pip. Only the temporary trial library is used.
#include "Player/Customization/TownStyleCatalog.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "AbilitySystemComponent.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/GAS/TownInteractAbility.h"
#include "Core/GAS/TownRestAbility.h"
#include "Core/Time/TownClockSubsystem.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "HAL/FileManager.h"
#include "Object/Building/TownDoor.h"
#include "Player/Character/TownPlayerCharacter.h"
#include "Player/UI/TownHUD.h"
#include "TimerManager.h"
#include "Town/Environment/TownGrid.h"
#include "Town/Housing/TownRoomSubsystem.h"
#include "UnrealClient.h"
#if WITH_EDITOR
#include "Engine/StaticMesh.h"
#include "ShaderCompiler.h"
#endif

namespace TownPlayerPartsGallery
{
using EKind=ETownStyleKind;
using FModel=ATownPlayerCharacter;

// Duplicate the default hat as a non-default choice so Dress uses every new joint.
FTownDress Trial(bool bHat,uint32 Skin=0xffc393,uint32 Hair=0x693a35,uint32 Top=0x257e87,uint32 Bottom=0x2c5c78)
{
    const FString Root=TEXT("/Game/SubProject/Player/CustomizationTrial/");
    TArray<FTownStyleOption> List;
    for (int32 I=0;I<int32(EKind::Count);++I)
    {
        auto& Part=List.Add_GetRef(TownStyles::Default(EKind(I)));
        if (!Part.Art.IsEmpty()) Part.Art=Root+Part.Art;
        if (!Part.Extra.IsEmpty()) Part.Extra=Root+Part.Extra;
    }
    const auto Dye=[&](EKind Kind,uint32 RGB)
    {
        List[int32(Kind)].Color=FColor(uint8(RGB>>16),uint8(RGB>>8),uint8(RGB));
    };
    Dye(EKind::Skin,Skin);
    Dye(EKind::HairColor,Hair);
    Dye(EKind::TopColor,Top);
    Dye(EKind::BottomColor,Bottom);
    auto Hat=List[int32(EKind::Hat)];
    Hat.Id=TEXT("Hat.Trial");
    if (!bHat) Hat.Art.Reset();
    FTownStyle Style;
    Style.At(EKind::Hat)=Hat.Id;
    List.Add(Hat);
    TownStyles::TestOptions()=MoveTemp(List);
    FTownDress Result=TownStyles::Dress(Style);
    TownStyles::TestOptions().Reset();
    return Result;
}

const TCHAR* const Names[]={TEXT("Front"),TEXT("Side"),TEXT("Back"),TEXT("Skin"),TEXT("Colors"),TEXT("Blink"),TEXT("Rest")};
constexpr int32 Count=UE_ARRAY_COUNT(Names);

void Shoot(UWorld* World,int32 Index,int32 Step)
{
    const auto Later=[=](int32 Next,int32 Stage,float Delay)
    {
        FTimerHandle Timer;
        World->GetTimerManager().SetTimer(Timer,FTimerDelegate::CreateWeakLambda(World,
            [=]{ Shoot(World,Next,Stage); }),Delay,false);
    };
    auto* PC=World->GetFirstPlayerController();
    auto* HUD=PC ? Cast<ATownHUD>(PC->GetHUD()) : nullptr;
    auto* Me=PC ? Cast<FModel>(PC->GetPawn()) : nullptr;
    auto* Rooms=World->GetSubsystem<UTownRoomSubsystem>();
    if (!Me || !HUD || HUD->IsLoadingVillage() || Rooms->IsChangingRooms()) { Later(Index,Step,.2f); return; }
    if (!Index && !Step)
    {
#if WITH_EDITOR
        // The iris uses a partial mask as well as fixed and fully tintable paint.
        const auto Sample=Trial(true);
        for (const auto& Piece : Sample.Pieces)
        {
            if (Piece.Joint!=TEXT("Eyes") || !Piece.Mesh) continue;
            TMap<FVector3f,FColor> Colors;
            Piece.Mesh->GetVertexColorData(Colors);
            TSet<uint8> Mask;
            for (const auto& Pair : Colors) Mask.Add(Pair.Value.A);
            for (uint8 Alpha : Mask) UE_LOG(LogTemp,Display,TEXT("PlayerParts eye alpha %d"),int32(Alpha));
            if (!Mask.Contains(0) || !Mask.Contains(255) || Mask.Num()<3)
                UE_LOG(LogTemp,Error,TEXT("Missing eye tint values"));
        }
#endif
        World->GetSubsystem<UTownClockSubsystem>()->SkipTo(ETownPhase::Afternoon);
        Me->SetActorHiddenInGame(true);
        HUD->bShowHUD=false;
    }
    const bool bInside=Index>=Count;
    const int32 Shot=Index%Count;
    const bool bPair=Shot<3,bBlink=Shot==5,bLying=Shot==6;
    TArray<FModel*> Models;
    for (TActorIterator<FModel> It(World);It;++It)
        if (It->Tags.Contains(TEXT("PartTrial"))) Models.Add(*It);
    if (Step)
    {
#if WITH_EDITOR
        if (GShaderCompilingManager && GShaderCompilingManager->IsCompiling()) { Later(Index,Step,.3f); return; }
#endif
        const auto* Found=Models.FindByPredicate([](FModel* Person){ return Person->Tags.Contains(TEXT("Right")); });
        if (!Found)
        {
            UE_LOG(LogTemp,Error,TEXT("Missing trial character"));
            FPlatformMisc::RequestExit(false);
            return;
        }
        auto* Right=*Found;
        if (bBlink && Step==1)
        {
            // Freeze a real blink from TownLook, beside an open eye.
            auto* Eyes=FindObject<UStaticMeshComponent>(Right,TEXT("Eyes"));
            // Lids take the place of the eyes, or these are pressed together.
            if (Eyes->IsVisible() && Eyes->GetRelativeScale3D().Z>.17) { Later(Index,Step,.001f); return; }
            Right->SetActorTickEnabled(false);
            Later(Index,2,.25f);
            return;
        }
        const FString Folder=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("PlayerParts"));
        IFileManager::Get().MakeDirectory(*Folder,true);
        const FString File=FString::Printf(TEXT("PlayerPartsGame%s%s%s.png"),bInside ? TEXT("In") : TEXT("Out"),Names[Shot],
            bPair && Step==3 ? TEXT("Control") : bPair && Step==5 ? TEXT("Empty") : TEXT(""));
        if (bPair && (Step==2 || Step==4))
        {
            // Identical camera and right-hand position for pixel measurements.
            if (Step==2) Right->Wear({});
            else Right->SetActorHiddenInGame(true);
            Later(Index,Step+1,.45f);
            return;
        }
        FScreenshotRequest::RequestScreenshot(Folder/File,false,false);
        if (bPair && Step<5) Later(Index,Step+1,.25f);
        else Later(Index+1,0,.25f);
        return;
    }
    for (auto* Person : Models) Person->Destroy();
    if (Index==2*Count)
    {
        UE_LOG(LogTemp,Display,TEXT("PlayerPartsGallery finished"));
        FPlatformMisc::RequestExit(false);
        return;
    }
    if (bInside && Rooms->CurrentAddress()!=TEXT("Player"))
    {
        for (TActorIterator<ATownDoor> Door(World);Door;++Door)
        {
            if (Door->Address!=TEXT("Player") || Door->bExit) continue;
            Me->SetActorLocationAndRotation(Door->Landing(),FRotator::ZeroRotator,false,nullptr,ETeleportType::TeleportPhysics);
            if (Me->GetAbilitySystemComponent()->TryActivateAbilityByClass(UTownInteractAbility::StaticClass()))
            {
                Later(Index,0,1.6f);
                return;
            }
        }
        UE_LOG(LogTemp,Error,TEXT("Cannot enter player's home"));
        FPlatformMisc::RequestExit(false);
        return;
    }

    TArray<FTownDress> Looks;
    if (bPair) Looks={{},Trial(true)};
    else if (Shot==3)
        for (uint32 Skin : {0xffc393,0xffdac2,0xe3a272,0x80472a,0x5e3320}) Looks.Add(Trial(false,Skin));
    else if (Shot==4)
        Looks={Trial(false,0xffc393,0x2c2633,0xd9584a,0x2c5c78),Trial(false,0xffc393,0xf2e4c9,0xe8b143,0x5f965c),
               Trial(false,0xffc393,0xea8ea2,0xf0e1c4,0x257e87)};
    else Looks={Trial(false,0x80472a),Trial(false,0x5e3320)};
    FVector Center=Me->GetActorLocation();
    if (bInside)
    {
        const FVector Floor=Rooms->CurrentGrid()->GetActorLocation();
        Center.X=Floor.X;
        Center.Y=Floor.Y;
    }
    else
    {
        // Open lawn by the west beach of the original island (-IslandSeed=0).
        Center.X=1700.;
        Center.Y=-3580.;
    }
    const double Gap=bPair ? 133. : 112.;
    const double Width=Shot==3 ? 620. : Shot==4 ? 383. : bBlink ? 250. : 398.;
    const double Yaw=Shot==1 ? 90. : Shot==2 ? 0. : 180.;
    for (int32 I=0;I<Looks.Num();++I)
    {
        if (Looks[I].Pieces.IsEmpty() && !(bPair && I==0))
        {
            UE_LOG(LogTemp,Error,TEXT("Import PlayerParts into CustomizationTrial first"));
            FPlatformMisc::RequestExit(false);
            return;
        }
        FActorSpawnParameters Params;
        Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
        const FVector Spot=Center+FVector(0,(I-(Looks.Num()-1)*.5)*Gap,bLying ? 40. : 0.);
        auto* Person=World->SpawnActor<FModel>(Spot,FRotator(0,Yaw,0),Params);
        Person->Tags.Add(TEXT("PartTrial"));
        if (I==Looks.Num()-1) Person->Tags.Add(TEXT("Right"));
        Person->SetActorEnableCollision(false);
        Person->GetCharacterMovement()->DisableMovement();
        Person->Wear(Looks[I]);
        if (bLying)
        {
            Person->GetAbilitySystemComponent()->AddLooseGameplayTag(TownTags::Lying);
            Person->GetAbilitySystemComponent()->AddLooseGameplayTag(TownTags::Asleep);
        }
        else if (!bBlink || !I) Person->SetActorTickEnabled(false);
    }
    const FRotator Angle(bLying ? -72 : -7,0,0);
    const double Distance=bLying ? 400. : 940.;
    const FVector Aim=Center+FVector(bLying ? 18. : 0.,0,bLying ? -41 : bBlink ? 30 : bPair ? 3 : -7);
    auto* Camera=World->SpawnActor<ACameraActor>(Aim-Angle.Vector()*Distance,Angle);
    Camera->GetCameraComponent()->SetFieldOfView(FMath::RadiansToDegrees(2.*FMath::Atan(Width*.5/Distance)));
    PC->SetViewTarget(Camera);
    Later(Index,1,1.f);
}

FAutoConsoleCommandWithWorld Gallery(TEXT("Town.PlayerPartsGallery"),TEXT("Compare trial parts with Pip outside and at home"),
    FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* World)
    {
        if (!GIsEditor && World && World->IsGameWorld() && World->GetMapName().EndsWith(TEXT("L_Orchard"))
            && FParse::Param(FCommandLine::Get(),TEXT("TownNoSave"))) Shoot(World,0,0);
    }));
}
#endif
