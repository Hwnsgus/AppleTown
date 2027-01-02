// Check the shipped options, including real walking, blinking and sleeping, in a disposable game.
#include "Player/Customization/TownStyleCatalog.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "AbilitySystemComponent.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/StaticMeshComponent.h"
#include "Core/GAS/TownInteractAbility.h"
#include "Core/GAS/TownRestAbility.h"
#include "Core/Inventory/TownInventoryComponent.h"
#include "Core/Inventory/TownItems.h"
#include "Core/Time/TownClockSubsystem.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "HAL/FileManager.h"
#include "Object/Building/TownDoor.h"
#include "Player/Character/TownPlayerCharacter.h"
#include "Player/UI/TownHUD.h"
#include "TimerManager.h"
#include "Town/Decoration/TownDecorationSubsystem.h"
#include "Town/Environment/TownGrid.h"
#include "Town/Housing/TownRoomSubsystem.h"
#include "UnrealClient.h"
#if WITH_EDITOR
#include "Engine/StaticMesh.h"
#include "Misc/FileHelper.h"
#include "ShaderCompiler.h"
#include "StaticMeshResources.h"
#endif

namespace TownFinalParts
{
using EKind=ETownStyleKind;
using FModel=ATownPlayerCharacter;

#if WITH_EDITOR
// Compare these LOD0 render vertices with the corresponding Blender corners after the FBX axis change.
void Normals(const FString& Folder)
{
    TSet<FString> Written;
    for (const auto& Option : TownStyles::Options())
    {
        if (Option.Kind!=EKind::Eyes && Option.Kind!=EKind::Mouth) continue;
        FTownStyle Style;
        Style.At(Option.Kind)=Option.Id;
        for (const auto& Part : TownStyles::Dress(Style).Pieces)
        {
            if (!Part.Mesh || (Part.Joint!=TEXT("Eyes") && Part.Joint!=TEXT("Mouth") && Part.Joint!=TEXT("Lids"))) continue;
            const FString File=Folder/(Part.Mesh->GetName()+TEXT(".txt"));
            if (Written.Contains(File)) continue;
            Written.Add(File);
            const auto& Buffers=Part.Mesh->GetRenderData()->LODResources[0].VertexBuffers;
            FString Data;
            for (uint32 I=0;I<Buffers.PositionVertexBuffer.GetNumVertices();++I)
            {
                const auto P=Buffers.PositionVertexBuffer.VertexPosition(I);
                const auto N=Buffers.StaticMeshVertexBuffer.VertexTangentZ(I);
                Data+=FString::Printf(TEXT("%.6f %.6f %.6f %.6f %.6f %.6f\n"),P.X,P.Y,P.Z,N.X,N.Y,N.Z);
            }
            FFileHelper::SaveStringToFile(Data,*File,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
        }
    }
}
#endif

void Frame(ACameraActor& Camera,FVector Target,double Width,double Pitch=-7.,double Distance=940.)
{
    const FRotator Angle(Pitch,0,0);
    Camera.SetActorLocationAndRotation(Target-Angle.Vector()*Distance,Angle);
    Camera.GetCameraComponent()->SetFieldOfView(FMath::RadiansToDegrees(2.*FMath::Atan(Width*.5/Distance)));
}

const TCHAR* const Rows[]={TEXT("FacesA"),TEXT("FacesB"),TEXT("Berets"),TEXT("Hem"),TEXT("First"),TEXT("Blink"),TEXT("Crown")};
constexpr int32 Count=UE_ARRAY_COUNT(Rows);

FTownStyle Face(int32 Number)
{
    FTownStyle Style;
    Style.Hat=TEXT("Hat.None");
    for (EKind Kind : {EKind::Eyes,EKind::Mouth,EKind::Skin})
    {
        int32 Index=0;
        for (const auto& Option : TownStyles::Options())
            if (Option.Kind==Kind && Index++==Number) Style.At(Kind)=Option.Id;
    }
    return Style;
}

void LineUp(UWorld* World,ACameraActor& Camera,FVector Center,int32 Row)
{
    const int32 Number=Row<2 ? 4 : Row==3 ? 3 : Row==5 ? 2 : Row==6 ? 1 : 6;
    FRandomStream Chance(20270102);
    for (int32 I=0;I<Number;++I)
    {
        FTownStyle Style;
        if (Row<2) Style=Face(I+Row*4);
        if (Row==2)
        {
            int32 Index=0;
            for (const auto& Option : TownStyles::Options())
                if (Option.Kind==EKind::HatColor && Index++==I) Style.HatColor=Option.Id;
        }
        if (Row==3) Style.TopColor=TEXT("TopColor.Oat");
        if (Row==4) Style=TownStyles::FirstClothes({},Chance);
        if (Row==5) { Style.Skin=TEXT("Skin.Espresso"); Style.Hat=TEXT("Hat.None"); }
        const FVector Spot=Center+FVector(0,(I-(Number-1)*.5)*111.,0);
        FActorSpawnParameters Params;
        Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
        auto* Person=World->SpawnActor<FModel>(Spot,FRotator(0,Row==3 ? 180.-90.*I : 180.,0),Params);
        Person->Tags.Add(TEXT("StyleModel"));
        Person->SetActorEnableCollision(false);
        Person->GetCharacterMovement()->DisableMovement();
        Person->Wear(TownStyles::Dress(Style));
        if (Row==5 && I==1) Person->Tags.Add(TEXT("Blink"));
        else Person->SetActorTickEnabled(false);
    }
    if (Row==6) Frame(Camera,Center+FVector(0,0,82),214.,-63.,480.);
    else Frame(Camera,Center+FVector(0,0,Row==5 ? 30 : Row==3 ? 2 : 4),Row==3 ? 415. : Number*111.+30.);
}

void Shoot(UWorld* World,bool bHome,int32 Row,int32 Step)
{
    if (World->GetTimeSeconds()>120.)
    {
        UE_LOG(LogTemp,Error,TEXT("FinalParts timed out on row %d"),Row);
        FPlatformMisc::RequestExit(false);
        return;
    }
    const auto Later=[=](int32 Next,int32 Stage,float Delay)
    {
        FTimerHandle Timer;
        World->GetTimerManager().SetTimer(Timer,FTimerDelegate::CreateWeakLambda(World,
            [=]{ Shoot(World,bHome,Next,Stage); }),Delay,false);
    };
    auto* PC=World->GetFirstPlayerController();
    auto* HUD=PC ? Cast<ATownHUD>(PC->GetHUD()) : nullptr;
    auto* Me=PC ? PC->GetPawn<FModel>() : nullptr;
    auto* Rooms=World->GetSubsystem<UTownRoomSubsystem>();
    if (!Me || !HUD || HUD->IsLoadingVillage() || Rooms->IsChangingRooms()) { Later(Row,Step,.2f); return; }
#if WITH_EDITOR
    if (GShaderCompilingManager && GShaderCompilingManager->IsCompiling()) { Later(Row,Step,.3f); return; }
#endif
    const FString Folder=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("FinalParts"));
    const auto Snap=[&](const FString& Name)
    {
        FScreenshotRequest::RequestScreenshot(Folder/(FString(bHome ? TEXT("PlayerFinalIn") : TEXT("PlayerFinalOut"))+Name+TEXT(".png")),false,false);
    };
    const auto Interact=[&]{ return Me->GetAbilitySystemComponent()->TryActivateAbilityByClass(UTownInteractAbility::StaticClass()); };
    if (Row==-1)
    {
        IFileManager::Get().MakeDirectory(*Folder,true);
#if WITH_EDITOR
        if (!bHome) Normals(Folder);
#endif
        World->GetSubsystem<UTownClockSubsystem>()->SkipTo(ETownPhase::Afternoon);
        HUD->bShowHUD=false;
        if (bHome)
        {
            for (TActorIterator<ATownDoor> Door(World);Door;++Door)
                if (Door->Address==TEXT("Player") && !Door->bExit)
                {
                    Me->SetActorLocationAndRotation(Door->Landing(),FRotator::ZeroRotator,false,nullptr,ETeleportType::TeleportPhysics);
                    Interact();
                    break;
                }
        }
        Later(0,0,2.f);
        return;
    }
    if (bHome && Rooms->CurrentAddress()!=TEXT("Player"))
    {
        UE_LOG(LogTemp,Error,TEXT("FinalParts could not enter the house"));
        FPlatformMisc::RequestExit(false);
        return;
    }
    FVector Center=Me->GetActorLocation();
    const FVector Floor=bHome ? Rooms->CurrentGrid()->GetActorLocation() : FVector(1700,-3580,0);
    Center.X=Floor.X;
    Center.Y=Floor.Y;
    if (!Row && !Step && FParse::Param(FCommandLine::Get(),TEXT("PortraitsOnly")))
    {
        PC->SetViewTarget(World->SpawnActor<ACameraActor>());
        Row=2;
    }
    if (Row<2)
    {
        // Follow a walking player first with the gameplay view, then at the decorator's maximum distance.
        constexpr int32 Frames=16;
        const int32 FrameIndex=Step%Frames,Number=Step/Frames;
        if (!FrameIndex)
        {
            Me->Wear(TownStyles::Dress(Face(Number)));
            Me->GetCharacterMovement()->StopMovementImmediately();
            Me->SetActorLocationAndRotation(Center+FVector(100,0,0),FRotator(0,180,0),false,nullptr,ETeleportType::TeleportPhysics);
            if (Row && !Step) PC->SetViewTarget(World->SpawnActor<ACameraActor>());
        }
        if (Row)
        {
            auto* Camera=CastChecked<ACameraActor>(PC->GetViewTarget());
            const double Distance=bHome ? 2240. : 1580.;
            Frame(*Camera,Me->GetActorLocation()+FVector(0,0,36),2.*Distance*FMath::Tan(FMath::DegreesToRadians(31.)),-27.5,Distance);
        }
        if (FrameIndex>=8)
        {
            const auto Name=FString::Printf(TEXT("%s%d_%02d"),Row ? TEXT("Far") : TEXT("Walk"),Number+1,FrameIndex-7);
            const auto* Eyes=FindObject<UStaticMeshComponent>(Me,TEXT("Eyes"));
            FVector2D Screen;
            PC->ProjectWorldLocationToScreen(Eyes->Bounds.Origin,Screen);
            UE_LOG(LogTemp,Display,TEXT("FinalParts %s speed %.1f camera %s eyes %s open %d"),*Name,Me->GetVelocity().Size(),
                *PC->PlayerCameraManager->GetCameraLocation().ToCompactString(),*Screen.ToString(),int32(Eyes->IsVisible()));
            Snap(Name);
        }
        Me->AddMovementInput(FVector(-1,FrameIndex<12 ? .12 : -.12,0),1,true);
        if (Step+1<Frames*8) Later(Row,Step+1,.001f);
        else Later(Row+1,0,.2f);
        return;
    }
    auto* Camera=CastChecked<ACameraActor>(PC->GetViewTarget());
    if (Row<Count+2)
    {
        const int32 Index=Row-2;
        if (!Step)
        {
            Me->SetActorHiddenInGame(true);
            for (TActorIterator<FModel> It(World);It;++It) if (It->Tags.Contains(TEXT("StyleModel"))) It->Destroy();
            if (!bHome) Center.Y-=170.;
            LineUp(World,*Camera,Center,Index);
            Later(Row,1,.75f);
            return;
        }
        if (Index==5 && Step==1)
        {
            for (TActorIterator<FModel> It(World);It;++It)
                if (It->Tags.Contains(TEXT("Blink")) && FindObject<UStaticMeshComponent>(*It,TEXT("Lids"))->IsVisible())
                {
                    It->SetActorTickEnabled(false);
                    Later(Row,2,.25f);
                    return;
                }
            Later(Row,1,.001f);
            return;
        }
        Snap(Rows[Index]);
        Later(Row+1,0,.2f);
        return;
    }
    if (!Step)
    {
        for (TActorIterator<FModel> It(World);It;++It) if (It->Tags.Contains(TEXT("StyleModel"))) It->Destroy();
        Me->SetActorHiddenInGame(false);
        FTownStyle Style;
        Style.Skin=TEXT("Skin.Espresso");
        Style.Hat=TEXT("Hat.None");
        Me->Wear(TownStyles::Dress(Style));
        // Another visitor keeps the host asleep on the actual bed instead of skipping immediately to the next day.
        World->SpawnActor<APlayerController>();
        Me->Inventory->TryAdd(TownItems::Bed);
        const FIntPoint Cell=bHome ? FIntPoint(2,2) : FIntPoint(55,50);
        auto* Layout=World->GetSubsystem<UTownDecorationSubsystem>();
        const FVector Place=Layout->ActiveGrid()->CellCenter(Cell)+FVector(-50,-110,92);
        Me->SetActorLocationAndRotation(Place,FRotator(0,90,0),false,nullptr,ETeleportType::TeleportPhysics);
        if (Layout->Place(Me,Me->Inventory->FindSlot(TownItems::Bed),{TownItems::Bed,Cell,0})!=ETownEditResult::Ok || !Interact())
            UE_LOG(LogTemp,Error,TEXT("FinalParts could not use bed"));
        Later(Row,1,1.5f);
        return;
    }
    if (Step==1)
    {
        if (!Me->GetAbilitySystemComponent()->HasMatchingGameplayTag(TownTags::Asleep) ||
            !FindObject<UStaticMeshComponent>(Me,TEXT("Lids"))->IsVisible())
            UE_LOG(LogTemp,Error,TEXT("FinalParts not asleep with lids visible"));
        Frame(*Camera,FindObject<UStaticMeshComponent>(Me,TEXT("Head"))->Bounds.Origin-FVector(45,0,0),442.,-76.,510.);
        Later(Row,2,.7f);
        return;
    }
    if (Step==2) { Snap(TEXT("Bed")); Later(Row,3,.3f); return; }
    UE_LOG(LogTemp,Display,TEXT("FinalParts finished"));
    FPlatformMisc::RequestExit(false);
}

FAutoConsoleCommandWithWorldAndArgs Gallery(TEXT("Town.FinalPartsGallery"),TEXT("Check the official parts outside or at home"),
    FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args,UWorld* World)
    {
        if (!GIsEditor && World && World->IsGameWorld() && World->GetMapName().EndsWith(TEXT("L_Orchard"))
            && FParse::Param(FCommandLine::Get(),TEXT("TownNoSave"))) Shoot(World,Args.Contains(TEXT("home")),-1,0);
    }));
}
#endif
