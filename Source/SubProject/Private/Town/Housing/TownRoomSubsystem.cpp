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
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Object/Building/TownDoor.h"
#include "Object/Building/TownDoorLeaf.h"
#include "TimerManager.h"
#include "Town/Environment/TownGrid.h"
#include "Town/Housing/TownRoomCamera.h"

namespace
{
constexpr float FadeSeconds = .18f;
// The front door swings open before the picture fades.
constexpr float DoorSeconds = .34f;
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

// From is the room next door the visitor comes from, or none for the street.
void FindShell(ULevel* Level, FName From, ATownGrid*& Grid, ATownDoor*& ExitDoor, ATownDoor*& Arrival, ACameraActor*& View)
{
    for (AActor* Actor : Level->Actors)
    {
        if (!IsValid(Actor)) continue;
        if (auto* Door = Cast<ATownDoor>(Actor); Door && (Door->bExit || Door->bPassage))
        {
            if (Door->bExit) ExitDoor = Door;
            if (From.IsNone() ? Door->bExit || !Arrival : Door->bPassage && Door->Address==From) Arrival = Door;
        }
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
    ATownDoor* Arrival = nullptr;
    ACameraActor* View = nullptr;
    FindShell(World.PersistentLevel, NAME_None, Grid, Out, Arrival, View);
    if (!Grid) return;
    if (Arrival && View)
    {
        // Support Play directly from any of the room maps in the editor.
        AddPreviewDaylight(World);
        Room = Grid;
        Exit = Out;
        Inside = TEXT("Preview");
        World.GetTimerManager().SetTimerForNextTick(FTimerDelegate::CreateWeakLambda(this,
            [this, Camera=TWeakObjectPtr<ACameraActor>(View)]
            {
                auto* PC=GetWorld()->GetFirstPlayerController();
                if (!PC || !Camera.IsValid()) return;
                PC->SetViewTarget(Camera.Get());
                if (auto* Lens=Cast<ATownRoomCamera>(Camera.Get()); Lens && Room.IsValid()) Lens->Follow(PC->GetPawn(),Room->GetActorLocation());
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
        for (auto* Mesh : ATownDoorLeaf::Art(**It)) DoorArt.AddUnique(Mesh);
    }
    for (TActorIterator<ATownDoor> It(&World); It; ++It)
        for (const FName Wing : It->Wings)
        {
            if (Wing.IsNone() || Origins.Contains(Wing))
            {
                UE_LOG(LogTemp,Warning,TEXT("Invalid or duplicate wing %s on %s"),*Wing.ToString(),*It->GetName());
                continue;
            }
            Origins.Add(Wing,FVector(0,36000.+RoomPitch*Origins.Num(),0));
            Wings.Add(Wing);
        }
}

ATownGrid* UTownRoomSubsystem::CurrentGrid() const
{
    return Inside.IsNone() ? Island.Get() : Room.Get();
}

FText UTownRoomSubsystem::RoomName() const
{
    return !Title.IsEmpty() ? Title : NSLOCTEXT("Town","Preview","실내");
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
    float Delay = 0.f;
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
        // The front doors stand on the island, passages only in the room somebody is in.
        if (Door->bPassage==Inside.IsNone() || Door->Address==Inside || !Origins.Contains(Door->Address) || Door->Interior.IsNull()) return false;
        FText Refusal;
        if (!Door->bPassage && Admit.IsBound() && !Admit.Execute(User,Door->Address,Refusal))
        {
            GetWorld()->GetSubsystem<UTownFeedback>()->Notify(Refusal,TEXT("Full"));
            ATownDoorLeaf::Rattle(*Door);
            return false;
        }
        bool bStarted = false;
        NextStream = ULevelStreamingDynamic::LoadLevelInstanceBySoftObjectPtr(GetWorld(),Door->Interior,
            Origins.FindChecked(Door->Address),FRotator::ZeroRotator,bStarted);
        if (!bStarted || !NextStream.IsValid())
        {
            Close(NextStream);
            GetWorld()->GetSubsystem<UTownFeedback>()->Notify(
                NSLOCTEXT("Town","NoHouse","문을 열 수 없어요."),TEXT("Full"));
            return false;
        }
        Next = Door->Address;
        NextTitle = Door->Point->DisplayName;
        if (!Door->bPassage)
        {
            ReturnPoint = Door->Landing();
            ReturnFacing = Door->GetActorRotation();
            Front = Door;
            // Held a little longer than the fade, so that nobody sees it close on the visitor.
            if (auto* Leaf = ATownDoorLeaf::Hold(*Door,DoorSeconds+FadeSeconds+.1f))
            {
                Leaf->Usher(*User);
                GetWorld()->GetSubsystem<UTownFeedback>()->Play(TEXT("Door"));
                Delay = DoorSeconds;
            }
        }
    }
    Visitor = User;
    bInTransit = true;
    User->GetCharacterMovement()->StopMovementImmediately();
    Deadline = GetWorld()->GetTimeSeconds()+10.;
    if (Delay>0.f) GetWorld()->GetTimerManager().SetTimer(Timer,this,&ThisClass::StartFade,Delay,false);
    else StartFade();
    return true;
}

void UTownRoomSubsystem::StartFade()
{
    const auto* PC = Visitor.IsValid() ? Cast<APlayerController>(Visitor->GetController()) : nullptr;
    if (PC && PC->PlayerCameraManager) PC->PlayerCameraManager->StartCameraFade(0,1,FadeSeconds,FadeColor,false,true);
    GetWorld()->GetTimerManager().SetTimer(Timer,this,&ThisClass::FinishTransfer,FadeSeconds,false);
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
    if (Next.IsNone())
    {
        LeaveToIsland(User,PC);
        return;
    }
    if (!NextStream.IsValid() || GetWorld()->GetTimeSeconds()>=Deadline ||
        NextStream->GetLevelStreamingState()==ELevelStreamingState::FailedToLoad)
    {
        FinishFade(false);
        return;
    }
    if (!NextStream->IsLevelVisible() || !NextStream->GetLoadedLevel())
    {
        GetWorld()->GetTimerManager().SetTimer(Timer,this,&ThisClass::FinishTransfer,.03f,false);
        return;
    }
    ATownGrid* Grid = nullptr;
    ATownDoor* Out = nullptr;
    ATownDoor* Arrival = nullptr;
    ACameraActor* View = nullptr;
    const FName From = Inside;
    FindShell(NextStream->GetLoadedLevel(),From,Grid,Out,Arrival,View);
    if (!Grid || !View || !Arrival)
    {
        FinishFade(false);
        return;
    }
    // Only one room is furnished at a time. A refused room gives the floor back to the one before.
    if (!From.IsNone()) OnVacateRoom.Broadcast();
    const FVector Before = User->GetActorLocation();
    const bool bFurnished = !FurnishRoom.IsBound() || FurnishRoom.Execute(Next,Grid);
    if (!bFurnished || !Arrive(User,Arrival->Landing(),From.IsNone() ? FRotator(0,180,0) : Arrival->GetActorRotation()))
    {
        if (bFurnished) OnVacateRoom.Broadcast();
        if (!From.IsNone())
        {
            if (Room.IsValid() && FurnishRoom.IsBound()) FurnishRoom.Execute(From,Room.Get());
            User->TeleportTo(Before,User->GetActorRotation());
            OnEntered.Broadcast(From);
        }
        FinishFade(false);
        return;
    }
    Close(Stream);
    Stream = NextStream;
    NextStream.Reset();
    Exit = Out;
    Room = Grid;
    Inside = Next;
    Title = NextTitle;
    PC->SetViewTarget(View);
    if (auto* Lens=Cast<ATownRoomCamera>(View)) Lens->Follow(User,Grid->GetActorLocation());
    OnEntered.Broadcast(Inside);
    FinishFade(true);
}

void UTownRoomSubsystem::LeaveToIsland(ATownCharacterBase* User,APlayerController* PC)
{
    if (!Arrive(User,ReturnPoint,ReturnFacing))
    {
        FinishFade(false);
        return;
    }
    PC->SetViewTarget(User);
    // It falls shut behind whoever has just come out.
    if (auto* Door = Front.Get(); Door && ATownDoorLeaf::Hold(*Door,FadeSeconds+.15f,true))
        GetWorld()->GetSubsystem<UTownFeedback>()->Play(TEXT("Door"),.92f);
    OnVacateRoom.Broadcast();
    Inside = NAME_None;
    Title = FText::GetEmpty();
    Room.Reset();
    Exit.Reset();
    Close(Stream);
    FinishFade(true);
}

void UTownRoomSubsystem::FinishFade(bool bSuccess)
{
    if (!bSuccess)
    {
        Close(NextStream);
        GetWorld()->GetSubsystem<UTownFeedback>()->Notify(
            NSLOCTEXT("Town","DoorFailed","지금은 이동할 수 없어요."),TEXT("Full"));
    }
    if (auto* PC=GetWorld()->GetFirstPlayerController(); PC && PC->PlayerCameraManager)
        PC->PlayerCameraManager->StartCameraFade(1,0,FadeSeconds,FadeColor);
    Visitor.Reset();
    Next = NAME_None;
    bInTransit = false;
}

void UTownRoomSubsystem::Close(TWeakObjectPtr<ULevelStreamingDynamic>& Level)
{
    if (auto* Old = Level.Get())
    {
        Old->SetShouldBeVisible(false);
        Old->SetShouldBeLoaded(false);
        Old->SetIsRequestingUnloadAndRemoval(true);
    }
    Level.Reset();
}

void UTownRoomSubsystem::Deinitialize()
{
    GetWorld()->GetTimerManager().ClearTimer(Timer);
    if (auto* Manager=GetWorld()->GetSubsystem<UTownInteractionSubsystem>()) Manager->UseDoor.Unbind();
    Origins.Reset();
    Wings.Reset();
    FurnishRoom.Unbind();
    OnVacateRoom.Clear();
    OnEntered.Clear();
    Super::Deinitialize();
}
