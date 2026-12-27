#include "Town/Housing/TownRoomSubsystem.h"
#include "Camera/CameraActor.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/DirectionalLightComponent.h"
#include "Core/Audio/TownFeedback.h"
#include "Core/Character/TownCharacterBase.h"
#include "Core/Interaction/TownInteractionPoint.h"
#include "Core/Interaction/TownInteractionSubsystem.h"
#include "Engine/DirectionalLight.h"
#include "Engine/Level.h"
#include "Engine/LevelStreamingDynamic.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Object/Building/TownDoor.h"
#include "TimerManager.h"
#include "Town/Environment/TownGrid.h"

namespace
{
constexpr float FadeSeconds = .18f;
constexpr double RoomPitch = 6000.;
constexpr FLinearColor FadeColor(.054f,.102f,.099f);

void AddPreviewDaylight(UWorld& World)
{
    // The island supplies sunlight in normal play. An isolated editor room has no sky.
    for (TActorIterator<ADirectionalLight> It(&World); It; ++It) return;
    FActorSpawnParameters Params;
    Params.ObjectFlags |= RF_Transient;
    for (int32 Index=0; Index<2; ++Index)
    {
        const bool bKey=Index==0;
        auto* Lamp=World.SpawnActor<ADirectionalLight>(FVector(0,0,700),FRotator::ZeroRotator,Params);
        if (!Lamp) continue;
        Lamp->SetMobility(EComponentMobility::Movable);
        Lamp->SetActorRotation(bKey ? FRotator(-53,31,0) : FRotator(-24,-48,0));
        auto* Light=CastChecked<UDirectionalLightComponent>(Lamp->GetLightComponent());
        Light->SetForwardShadingPriority(bKey ? 2 : 0);
        Light->SetCastShadows(bKey);
        Light->SetLightSourceAngle(4.f);
        Light->SetAtmosphereSunLight(false);
        Light->SetIntensity(bKey ? 4.15f : 1.7f);
    }
}

void FindShell(ULevel* Level, ATownGrid*& Grid, ATownDoor*& ExitDoor, ACameraActor*& View)
{
    for (AActor* Actor : Level->Actors)
    {
        if (!IsValid(Actor)) continue;
        if (auto* Door = Cast<ATownDoor>(Actor); Door && Door->bExit) ExitDoor = Door;
        if (auto* Found = Cast<ATownGrid>(Actor)) Grid = Found;
        if (auto* Camera = Cast<ACameraActor>(Actor)) View = Camera;
    }
}

bool Arrive(ATownCharacterBase* User, const FVector& Location, const FRotator& Facing)
{
    User->GetCharacterMovement()->StopMovementImmediately();
    User->ConsumeMovementInputVector();
    if (!User->TeleportTo(Location,Facing)) return false;
    User->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
    return true;
}
}

void UTownRoomSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
    auto* Interactions = Collection.InitializeDependency<UTownInteractionSubsystem>();
    Interactions->UseDoor.BindUObject(this,&ThisClass::Use);
}

void UTownRoomSubsystem::OnWorldBeginPlay(UWorld& World)
{
    Super::OnWorldBeginPlay(World);
    ATownGrid* Grid = nullptr;
    ATownDoor* Out = nullptr;
    ACameraActor* View = nullptr;
    FindShell(World.PersistentLevel, Grid, Out, View);
    if (!Grid) return;
    if (Out && View)
    {
        // Support Play directly from any of the three room maps in the editor.
        AddPreviewDaylight(World);
        Room = Grid;
        Exit = Out;
        Inside = TEXT("Preview");
        World.GetTimerManager().SetTimerForNextTick(FTimerDelegate::CreateWeakLambda(this,
            [this, Camera=TWeakObjectPtr<ACameraActor>(View)]
            {
                if (auto* PC=GetWorld()->GetFirstPlayerController(); PC && Camera.IsValid())
                    PC->SetViewTarget(Camera.Get());
            }));
        return;
    }
    Island = Grid;
    // Distinct offsets keep the five instances of the shared resident layout isolated.
    // Reordering doors does not move saved items. Nothing writes these offsets to disk.
    for (TActorIterator<ATownDoor> It(&World); It; ++It)
    {
        if (It->bExit || It->Address.IsNone() || Origins.Contains(It->Address))
        {
            It->Point->bEnabled = false;
            UE_LOG(LogTemp,Warning,TEXT("Invalid or duplicate door address on %s"),*It->GetName());
            continue;
        }
        Origins.Add(It->Address,FVector(0,36000.+RoomPitch*Origins.Num(),0));
    }
}

ATownGrid* UTownRoomSubsystem::CurrentGrid() const
{
    return Inside.IsNone() ? Island.Get() : Room.Get();
}

FText UTownRoomSubsystem::RoomName() const
{
    return Entrance.IsValid() ? Entrance->Point->DisplayName : NSLOCTEXT("Town","Preview","실내");
}

FText UTownRoomSubsystem::RoomTitle() const
{
    if (Inside.IsNone() || !Room.IsValid()) return FText::GetEmpty();
    const FIntPoint Size = Room->Dimensions;
    return FText::Format(NSLOCTEXT("Town","RoomDimensions","{0}    {1} × {2}"),RoomName(),Size.X,Size.Y);
}

FName UTownRoomSubsystem::ToLocalPosition(FVector& Position) const
{
    for (const auto& Pair : Origins)
    {
        if (FVector::DistSquared2D(Pair.Value,Position) < FMath::Square(RoomPitch*.5))
        {
            Position -= Pair.Value;
            return Pair.Key;
        }
    }
    return NAME_None;
}

bool UTownRoomSubsystem::ToWorldPosition(FName Address, FVector& Position) const
{
    if (Address.IsNone()) return true;
    const FVector* Origin = Origins.Find(Address);
    if (!Origin || Position.SizeSquared2D() >= FMath::Square(RoomPitch*.5)) return false;
    Position += *Origin;
    return true;
}

bool UTownRoomSubsystem::Use(ATownCharacterBase* User, UTownInteractionPoint* Point)
{
    auto* Door = Cast<ATownDoor>(Point->GetOwner());
    auto* Controller = Cast<APlayerController>(User->GetController());
    if (!Door || !Controller || bInTransit || Door->Point != Point) return false;
    if (Door->bExit)
    {
        if (Door != Exit.Get() || Inside.IsNone()) return false;
        if (!Island.IsValid() && !Stream.IsValid())
        {
            UGameplayStatics::OpenLevel(GetWorld(),TEXT("/Game/SubProject/Town/Orchard/L_Orchard"));
            return true;
        }
    }
    else
    {
        if (!Inside.IsNone() || !Origins.Contains(Door->Address) || Door->Interior.IsNull()) return false;
        FText Refusal;
        if (Admit.IsBound() && !Admit.Execute(User,Door->Address,Refusal))
        {
            GetWorld()->GetSubsystem<UTownFeedback>()->Notify(Refusal,TEXT("Full"));
            return false;
        }
        bool bStarted = false;
        Stream = ULevelStreamingDynamic::LoadLevelInstanceBySoftObjectPtr(GetWorld(),Door->Interior,
            Origins.FindChecked(Door->Address),FRotator::ZeroRotator,bStarted);
        if (!bStarted || !Stream.IsValid())
        {
            CloseStream();
            GetWorld()->GetSubsystem<UTownFeedback>()->Notify(
                NSLOCTEXT("Town","NoHouse","문을 열 수 없어요."),TEXT("Full"));
            return false;
        }
        Entrance = Door;
        ReturnPoint = Door->Landing();
        ReturnFacing = Door->GetActorRotation();
    }
    Visitor = User;
    bInTransit = true;
    User->GetCharacterMovement()->StopMovementImmediately();
    if (Controller->PlayerCameraManager)
        Controller->PlayerCameraManager->StartCameraFade(0,1,FadeSeconds,FadeColor,false,true);
    Deadline = GetWorld()->GetTimeSeconds()+10.;
    GetWorld()->GetTimerManager().SetTimer(Timer,this,&ThisClass::FinishTransfer,FadeSeconds,false);
    return true;
}

void UTownRoomSubsystem::FinishTransfer()
{
    auto* User = Visitor.Get();
    auto* PC = User ? Cast<APlayerController>(User->GetController()) : nullptr;
    if (!PC)
    {
        FinishFade(false);
        return;
    }
    if (!Inside.IsNone())
    {
        if (!Arrive(User,ReturnPoint,ReturnFacing))
        {
            FinishFade(false);
            return;
        }
        PC->SetViewTarget(User);
        OnVacateRoom.Broadcast();
        Inside = NAME_None;
        Room.Reset();
        Exit.Reset();
        CloseStream();
        FinishFade(true);
        return;
    }
    if (!Stream.IsValid() || !Entrance.IsValid() || GetWorld()->GetTimeSeconds()>=Deadline ||
        Stream->GetLevelStreamingState()==ELevelStreamingState::FailedToLoad)
    {
        FinishFade(false);
        return;
    }
    if (!Stream->IsLevelVisible() || !Stream->GetLoadedLevel())
    {
        GetWorld()->GetTimerManager().SetTimer(Timer,this,&ThisClass::FinishTransfer,.03f,false);
        return;
    }
    ATownGrid* Grid = nullptr;
    ATownDoor* Out = nullptr;
    ACameraActor* View = nullptr;
    FindShell(Stream->GetLoadedLevel(),Grid,Out,View);
    if (!Grid || !View || !Out || (FurnishRoom.IsBound() && !FurnishRoom.Execute(Entrance->Address,Grid)))
    {
        FinishFade(false);
        return;
    }
    if (!Arrive(User,Out->Landing(),FRotator(0,180,0)))
    {
        OnVacateRoom.Broadcast();
        FinishFade(false);
        return;
    }
    Exit = Out;
    Room = Grid;
    Inside = Entrance->Address;
    PC->SetViewTarget(View);
    OnEntered.Broadcast(Inside);
    FinishFade(true);
}

void UTownRoomSubsystem::FinishFade(bool bSuccess)
{
    if (!bSuccess)
    {
        if (Inside.IsNone()) CloseStream();
        GetWorld()->GetSubsystem<UTownFeedback>()->Notify(
            NSLOCTEXT("Town","DoorFailed","지금은 이동할 수 없어요."),TEXT("Full"));
    }
    if (auto* PC=GetWorld()->GetFirstPlayerController(); PC && PC->PlayerCameraManager)
        PC->PlayerCameraManager->StartCameraFade(1,0,FadeSeconds,FadeColor);
    Visitor.Reset();
    bInTransit = false;
}

void UTownRoomSubsystem::CloseStream()
{
    if (auto* Level = Stream.Get())
    {
        Level->SetShouldBeVisible(false);
        Level->SetShouldBeLoaded(false);
        Level->SetIsRequestingUnloadAndRemoval(true);
    }
    Entrance.Reset();
    Stream.Reset();
}

void UTownRoomSubsystem::Deinitialize()
{
    GetWorld()->GetTimerManager().ClearTimer(Timer);
    if (auto* Manager=GetWorld()->GetSubsystem<UTownInteractionSubsystem>()) Manager->UseDoor.Unbind();
    Origins.Reset();
    FurnishRoom.Unbind();
    OnVacateRoom.Clear();
    OnEntered.Clear();
    Super::Deinitialize();
}
