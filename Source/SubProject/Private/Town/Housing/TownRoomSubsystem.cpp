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
#include "Town/Housing/TownPassComponent.h"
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

UTownPassComponent* PassOf(const ATownCharacterBase* User)
{
    return User ? User->FindComponentByClass<UTownPassComponent>() : nullptr;
}

// Somebody may already be standing where the door leads. The next one comes in beside them, if there is room.
FVector BesideOthers(ATownCharacterBase& User,const FVector& Place,const FRotator& Facing)
{
    constexpr double Apart = 120.;
    auto& World = *User.GetWorld();
    const FVector Side = FRotationMatrix(Facing).GetUnitAxis(EAxis::Y)*Apart,Ahead = FRotationMatrix(Facing).GetUnitAxis(EAxis::X)*Apart;
    for (const FVector& Step : {FVector::ZeroVector,Side,-Side,Ahead,Ahead+Side,Ahead-Side})
    {
        FVector Spot = Place+Step;
        bool bFree = true;
        for (TActorIterator<ATownCharacterBase> It(&World); It && bFree; ++It)
            bFree = *It==&User || !It->IsPlayerControlled() || FVector::Dist(It->GetActorLocation(),Spot)>Apart-10.;
        if (!bFree) continue;
        if (Step.IsZero()) return Place;
        FHitResult Floor;
        const FVector Wanted = Spot;
        if (World.FindTeleportSpot(&User,Spot,Facing) && FVector::Dist(Spot,Wanted)<10. &&
            World.LineTraceSingleByChannel(Floor,Spot,Spot-FVector(0,0,130),ECC_Visibility)) return Spot;
    }
    return Place;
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
    bGuest = World.GetNetMode()==NM_Client;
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
        Preview = Grid;
        Inside = TEXT("Preview");
        World.GetTimerManager().SetTimerForNextTick(FTimerDelegate::CreateWeakLambda(this,
            [this, Camera=TWeakObjectPtr<ACameraActor>(View)]
            {
                auto* PC=GetWorld()->GetFirstPlayerController();
                if (!PC || !Camera.IsValid()) return;
                PC->SetViewTarget(Camera.Get());
                if (auto* Lens=Cast<ATownRoomCamera>(Camera.Get()); Lens && Preview.IsValid()) Lens->Follow(PC->GetPawn(),Preview->GetActorLocation());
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

ATownGrid* UTownRoomSubsystem::GridOf(FName Address) const
{
    if (Address.IsNone()) return Island.Get();
    if (const auto* Room = Open.Find(Address)) return Room->Grid.Get();
    return Address==Inside ? Preview.Get() : nullptr;
}

FName UTownRoomSubsystem::AddressOf(const ATownCharacterBase* User) const
{
    const auto* Stay = Stays.FindByPredicate([&](const FStay& Known){ return Known.User==User; });
    return Stay ? Stay->At : User && User->IsLocallyControlled() ? Inside : FName();
}

bool UTownRoomSubsystem::IsOccupied(FName Address) const
{
    return Stays.ContainsByPredicate([&](const FStay& Stay){ return Stay.At==Address && Stay.User.IsValid(); });
}

FText UTownRoomSubsystem::RoomName() const
{
    return !Title.IsEmpty() ? Title : NSLOCTEXT("Town","Preview","실내");
}

FText UTownRoomSubsystem::RoomTitle() const
{
    const auto* Grid = CurrentGrid();
    if (Inside.IsNone() || !Grid) return FText::GetEmpty();
    const FIntPoint Size = Grid->Dimensions;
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

UTownRoomSubsystem::FStay* UTownRoomSubsystem::StayOf(const ATownCharacterBase* User)
{
    return Stays.FindByPredicate([&](const FStay& Stay){ return Stay.User==User; });
}

UTownRoomSubsystem::FTrip* UTownRoomSubsystem::TripOf(const ATownCharacterBase* User)
{
    return Trips.FindByPredicate([&](const FTrip& Trip){ return Trip.User==User; });
}

ATownDoor* UTownRoomSubsystem::FrontOf(FName Address) const
{
    for (TActorIterator<ATownDoor> It(GetWorld()); It; ++It)
        if (!It->bExit && !It->bPassage && It->Address==Address) return *It;
    return nullptr;
}

bool UTownRoomSubsystem::Use(ATownCharacterBase* User, UTownInteractionPoint* Point)
{
    auto* Door = Cast<ATownDoor>(Point->GetOwner());
    if (!Door || Door->Point != Point || bGuest || !Cast<APlayerController>(User->GetController()) || TripOf(User)) return false;
    const FName At = AddressOf(User);
    const auto* Here = GridOf(At);
    // The front doors stand on the island, the others only count for whoever is in their room.
    const bool bIndoors = Door->bExit || Door->bPassage;
    if (bIndoors==At.IsNone() || (bIndoors && (!Here || Here->GetLevel()!=Door->GetLevel()))) return false;
    FTrip Trip;
    Trip.User = User;
    Trip.bAway = User->IsRemoteGuest();
    Trip.Deadline = GetWorld()->GetTimeSeconds()+(Trip.bAway ? 15. : 10.);
    if (Door->bExit)
    {
        if (!Island.IsValid())
        {
            UGameplayStatics::OpenLevel(GetWorld(),TEXT("/Game/SubProject/Town/Orchard/L_Orchard"));
            return true;
        }
    }
    else
    {
        if (Door->Address==At || !Origins.Contains(Door->Address) || Door->Interior.IsNull()) return false;
        FText Refusal;
        if (!Door->bPassage && Admit.IsBound() && !Admit.Execute(User,Door->Address,Refusal))
        {
            User->Tell(Refusal,TEXT("Full"));
            ATownDoorLeaf::Rattle(*Door);
            return false;
        }
        if (!OpenRoom(Door->Address,Door->Interior))
        {
            User->Tell(NSLOCTEXT("Town","NoHouse","문을 열 수 없어요."),TEXT("Full"));
            return false;
        }
        Trip.To = Door->Address;
        Trip.Title = Door->Point->DisplayName;
        if (!Door->bPassage) Trip.Front = Door;
    }
    if (!Trip.bAway)
    {
        SetOut(Trip);
        return true;
    }
    auto* Pass = PassOf(User);
    if (!Pass) return false;
    // The guest's own screen shows the way in. Everybody else only sees the door.
    if (Trip.Front.IsValid()) ATownDoorLeaf::Hold(*Door,DoorSeconds+FadeSeconds+.3f);
    FTownPass News = Pass->Get();
    Trip.Number = ++News.Trip;
    News.bMoving = true;
    News.To = Trip.To;
    Pass->Set(News);
    Trips.Add(Trip);
    GetWorld()->GetTimerManager().SetTimer(Watch,this,&ThisClass::Tend,.03f,true);
    return true;
}

bool UTownRoomSubsystem::OpenRoom(FName Address,const TSoftObjectPtr<UWorld>& Interior)
{
    if (Open.Contains(Address)) return true;
    const FVector* Origin = Origins.Find(Address);
    bool bStarted = false;
    FRoom Room;
    if (Origin) Room.Stream = ULevelStreamingDynamic::LoadLevelInstanceBySoftObjectPtr(GetWorld(),Interior,*Origin,FRotator::ZeroRotator,bStarted);
    if (!bStarted || !Room.Stream.IsValid())
    {
        Close(Room);
        return false;
    }
    Open.Add(Address,Room);
    return true;
}

UTownRoomSubsystem::EBuilt UTownRoomSubsystem::Build(FName Address)
{
    auto* Room = Open.Find(Address);
    const auto* Stream = Room ? Room->Stream.Get() : nullptr;
    if (!Stream || Room->bFailed || Stream->GetLevelStreamingState()==ELevelStreamingState::FailedToLoad) return EBuilt::Failed;
    if (Room->Grid.IsValid()) return EBuilt::Ready;
    if (!Stream->IsLevelVisible() || !Stream->GetLoadedLevel()) return EBuilt::Waiting;
    ATownGrid* Grid = nullptr;
    ATownDoor* Out = nullptr;
    ATownDoor* Arrival = nullptr;
    ACameraActor* View = nullptr;
    FindShell(Stream->GetLoadedLevel(),NAME_None,Grid,Out,Arrival,View);
    Room->bFailed = !Grid || !View || !Arrival || (FurnishRoom.IsBound() && !FurnishRoom.Execute(Address,Grid));
    if (Room->bFailed) return EBuilt::Failed;
    Room->Grid = Grid;
    return EBuilt::Ready;
}

void UTownRoomSubsystem::SetOut(const FTrip& Trip)
{
    auto* User = Trip.User.Get();
    Trips.Add(Trip);
    bInTransit = true;
    OnSetOut.Broadcast();
    User->GetCharacterMovement()->StopMovementImmediately();
    // Held a little longer than the fade, so that nobody sees it close on the visitor.
    auto* Leaf = Trip.Front.IsValid() ? ATownDoorLeaf::Hold(*Trip.Front,DoorSeconds+FadeSeconds+.1f) : nullptr;
    if (!Leaf)
    {
        StartFade();
        return;
    }
    Leaf->Usher(*User);
    User->Hear(TEXT("Door"));
    GetWorld()->GetTimerManager().SetTimer(Timer,this,&ThisClass::StartFade,DoorSeconds,false);
}

void UTownRoomSubsystem::StartFade()
{
    const auto* PC = GetWorld()->GetFirstPlayerController();
    if (PC && PC->PlayerCameraManager) PC->PlayerCameraManager->StartCameraFade(0,1,FadeSeconds,FadeColor,false,true);
    GetWorld()->GetTimerManager().SetTimer(Timer,this,&ThisClass::Darkened,FadeSeconds,false);
}

void UTownRoomSubsystem::Darkened()
{
    for (auto& Trip : Trips) if (!Trip.bAway) Trip.bReady = true;
    GetWorld()->GetTimerManager().SetTimer(Watch,this,&ThisClass::Tend,.03f,true);
    Tend();
}

void UTownRoomSubsystem::Tend()
{
    if (bGuest)
    {
        TendGuest();
        return;
    }
    for (int32 Index=Trips.Num()-1; Index>=0; --Index)
    {
        const FTrip Trip = Trips[Index];
        const auto* User = Trip.User.Get();
        bool bArrived = false;
        if (User && User->GetController() && GetWorld()->GetTimeSeconds()<Trip.Deadline)
        {
            if (!Trip.bReady) continue;
            const auto State = Trip.To.IsNone() ? EBuilt::Ready : Build(Trip.To);
            if (State==EBuilt::Waiting) continue;
            bArrived = State==EBuilt::Ready && Arrive(Trip);
        }
        Trips.RemoveAt(Index);
        End(Trip,bArrived);
    }
    // Somebody may have left the village from inside.
    Sweep();
    if (!Trips.IsEmpty()) return;
    const bool bGuests = Stays.ContainsByPredicate([](const FStay& Stay){ return Stay.User.IsValid() && Stay.User->IsRemoteGuest(); });
    if (bGuests) GetWorld()->GetTimerManager().SetTimer(Watch,this,&ThisClass::Tend,.25f,true);
    else GetWorld()->GetTimerManager().ClearTimer(Watch);
}

void UTownRoomSubsystem::TendGuest()
{
    auto* Pass = Trips.IsEmpty() ? nullptr : PassOf(Trips[0].User.Get());
    if (!Pass)
    {
        if (!Trips.IsEmpty()) FinishFade(false);
        Trips.Reset();
        GetWorld()->GetTimerManager().ClearTimer(Watch);
        return;
    }
    FTrip& Trip = Trips[0];
    const FTownPass News = Pass->Get();
    if (News.bMoving && News.Trip==Trip.Number)
    {
        if (!Trip.bReady || Trip.bAsked) return;
        const auto State = Trip.To.IsNone() ? EBuilt::Ready : Build(Trip.To);
        if (State==EBuilt::Waiting && GetWorld()->GetTimeSeconds()<Trip.Deadline) return;
        Trip.bAsked = true;
        Pass->ServerReady(Trip.Number,State==EBuilt::Ready);
        return;
    }
    const FTrip Done = Trip;
    Trips.Reset();
    End(Done,News.Trip==Done.Number && News.At==Done.To && Arrive(Done,&News));
    Sweep();
    if (News.bMoving) OnPass(*Pass);
}

void UTownRoomSubsystem::OnPass(UTownPassComponent& Pass)
{
    auto* User = Pass.User();
    const FTownPass& News = Pass.Get();
    if (!bGuest || !News.bMoving || !User || !User->IsLocallyControlled() || !Trips.IsEmpty()) return;
    FTrip Trip;
    Trip.User = User;
    Trip.Number = News.Trip;
    Trip.To = News.To;
    Trip.Deadline = GetWorld()->GetTimeSeconds()+12.;
    if (!Trip.To.IsNone())
    {
        ATownDoor* Door = Inside.IsNone() ? FrontOf(Trip.To) : nullptr;
        Trip.Front = Door;
        if (const auto* Here = CurrentGrid(); !Door && Here)
            for (AActor* Actor : Here->GetLevel()->Actors)
                if (auto* Passage = Cast<ATownDoor>(Actor); Passage && Passage->bPassage && Passage->Address==Trip.To) Door = Passage;
        // A room that cannot be opened is reported like one that cannot be built.
        if (Door && OpenRoom(Trip.To,Door->Interior)) Trip.Title = Door->Point->DisplayName;
    }
    SetOut(Trip);
}

void UTownRoomSubsystem::OnReady(UTownPassComponent& Pass,int32 Number,bool bBuilt)
{
    auto* Trip = TripOf(Pass.User());
    if (!Trip || !Trip->bAway || Trip->Number!=Number) return;
    if (bBuilt) Trip->bReady = true;
    else Trip->Deadline = 0.;
    Tend();
}

bool UTownRoomSubsystem::Arrive(const FTrip& Trip,const FTownPass* Decided)
{
    auto* User = Trip.User.Get();
    auto* Movement = User->GetCharacterMovement();
    FVector Place;
    FRotator Facing(0,180,0);
    if (Decided)
    {
        Place = Decided->Place;
        Facing.Yaw = Decided->Yaw;
    }
    else if (Trip.To.IsNone())
    {
        const auto* Stay = StayOf(User);
        if (!Stay) return false;
        Place = Stay->ReturnPoint;
        Facing = Stay->ReturnFacing;
    }
    else
    {
        const FName From = AddressOf(User);
        ATownGrid* Grid = nullptr;
        ATownDoor* Out = nullptr;
        ATownDoor* Arrival = nullptr;
        ACameraActor* View = nullptr;
        FindShell(GridOf(Trip.To)->GetLevel(),From,Grid,Out,Arrival,View);
        if (!Arrival) return false;
        Place = Arrival->Landing();
        if (!From.IsNone()) Facing = Arrival->GetActorRotation();
    }
    Movement->StopMovementImmediately();
    User->ConsumeMovementInputVector();
    if (!Decided) Place = BesideOthers(*User,Place,Facing);
    // The host has already found the free spot.
    if (!(Decided ? User->SetActorLocationAndRotation(Place,Facing,false,nullptr,ETeleportType::TeleportPhysics) : User->TeleportTo(Place,Facing))) return false;
    Movement->SetMovementMode(MOVE_Walking);
    return true;
}

void UTownRoomSubsystem::End(const FTrip& Trip,bool bArrived)
{
    auto* User = Trip.User.Get();
    if (bArrived)
    {
        if (Trip.To.IsNone()) Leave(*User,!Trip.bAway);
        else Enter(*User,Trip);
    }
    if (!Trip.bAway)
    {
        FinishFade(bArrived);
        return;
    }
    auto* Pass = PassOf(User);
    if (!Pass) return;
    FTownPass News = Pass->Get();
    News.bMoving = false;
    News.To = NAME_None;
    News.At = AddressOf(User);
    News.Place = User->GetActorLocation();
    News.Yaw = User->GetActorRotation().Yaw;
    Pass->Set(News);
}

void UTownRoomSubsystem::Enter(ATownCharacterBase& User,const FTrip& Trip)
{
    const bool bHere = !Trip.bAway;
    if (bHere && !Inside.IsNone()) OnVacateRoom.Broadcast();
    auto* Stay = StayOf(&User);
    if (!Stay)
    {
        Stay = &Stays.AddDefaulted_GetRef();
        Stay->User = &User;
    }
    Stay->At = Trip.To;
    if (const auto* Door = Trip.Front.Get())
    {
        Stay->Front = Trip.Front;
        Stay->ReturnPoint = Door->Landing();
        Stay->ReturnFacing = Door->GetActorRotation();
    }
    if (bHere)
    {
        Inside = Trip.To;
        Title = Trip.Title;
    }
    Sweep();
    auto& Room = Open.FindChecked(Trip.To);
    if (bHere)
    {
        ATownGrid* Grid = nullptr;
        ATownDoor* Out = nullptr;
        ATownDoor* Arrival = nullptr;
        ACameraActor* View = nullptr;
        FindShell(Room.Grid->GetLevel(),NAME_None,Grid,Out,Arrival,View);
        if (auto* PC = Cast<APlayerController>(User.GetController())) PC->SetViewTarget(View);
        if (auto* Lens = Cast<ATownRoomCamera>(View)) Lens->Follow(&User,Grid->GetActorLocation());
    }
    if (!Room.bOccupied)
    {
        Room.bOccupied = true;
        OnOccupied.Broadcast(Trip.To);
    }
    if (bHere) OnEntered.Broadcast(Inside);
}

void UTownRoomSubsystem::Leave(ATownCharacterBase& User,bool bHere)
{
    if (auto* PC = bHere ? Cast<APlayerController>(User.GetController()) : nullptr) PC->SetViewTarget(&User);
    // It falls shut behind whoever has just come out.
    const auto* Stay = StayOf(&User);
    if (auto* Door = Stay ? Stay->Front.Get() : nullptr; Door && ATownDoorLeaf::Hold(*Door,FadeSeconds+.15f,true) && bHere)
        User.Hear(TEXT("Door"),.92f);
    if (bHere)
    {
        OnVacateRoom.Broadcast();
        Inside = NAME_None;
        Title = FText::GetEmpty();
    }
    Stays.RemoveAll([&](const FStay& Known){ return Known.User==&User; });
    Sweep();
}

void UTownRoomSubsystem::Sweep()
{
    Stays.RemoveAll([](const FStay& Stay){ return !Stay.User.IsValid() || Stay.User->IsActorBeingDestroyed(); });
    TArray<FName> Empty;
    for (const auto& Pair : Open)
        if (!IsOccupied(Pair.Key) && !Trips.ContainsByPredicate([&](const FTrip& Trip){ return Trip.To==Pair.Key; })) Empty.Add(Pair.Key);
    for (const FName Address : Empty)
    {
        if (Open.FindChecked(Address).Grid.IsValid()) OnEmptied.Broadcast(Address);
        Close(Open.FindChecked(Address));
        Open.Remove(Address);
    }
}

void UTownRoomSubsystem::FinishFade(bool bSuccess)
{
    // A trip can be over before its door has opened. Nothing may darken the screen after that.
    GetWorld()->GetTimerManager().ClearTimer(Timer);
    if (!bSuccess) GetWorld()->GetSubsystem<UTownFeedback>()->Notify(
        NSLOCTEXT("Town","DoorFailed","지금은 이동할 수 없어요."),TEXT("Full"));
    if (auto* PC=GetWorld()->GetFirstPlayerController(); PC && PC->PlayerCameraManager)
        PC->PlayerCameraManager->StartCameraFade(1,0,FadeSeconds,FadeColor);
    bInTransit = false;
}

void UTownRoomSubsystem::Close(FRoom& Room)
{
    if (auto* Old = Room.Stream.Get())
    {
        Old->SetShouldBeVisible(false);
        Old->SetShouldBeLoaded(false);
        Old->SetIsRequestingUnloadAndRemoval(true);
    }
    Room.Stream.Reset();
}

void UTownRoomSubsystem::Deinitialize()
{
    GetWorld()->GetTimerManager().ClearTimer(Timer);
    GetWorld()->GetTimerManager().ClearTimer(Watch);
    if (auto* Manager=GetWorld()->GetSubsystem<UTownInteractionSubsystem>()) Manager->UseDoor.Unbind();
    Origins.Reset();
    Wings.Reset();
    Trips.Reset();
    Stays.Reset();
    Open.Reset();
    FurnishRoom.Unbind();
    OnOccupied.Clear();
    OnEmptied.Clear();
    OnVacateRoom.Clear();
    OnEntered.Clear();
    OnSetOut.Clear();
    Super::Deinitialize();
}
