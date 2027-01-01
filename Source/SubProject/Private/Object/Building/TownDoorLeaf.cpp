#include "Object/Building/TownDoorLeaf.h"
#include "Components/StaticMeshComponent.h"
#include "Core/Character/TownCharacterBase.h"
#include "Core/Interaction/TownInteractionPoint.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Object/Building/TownDoor.h"

namespace
{
constexpr float OpenSeconds=.24f;
constexpr float CloseSeconds=.4f;
constexpr float RattleSeconds=.42f;
constexpr float WideOpen=104.f;

// Where build_doors.py cut the door out of each model: how far forward, how high, and how wide it is.
FVector DoorOf(const FString& Model)
{
    if (Model==TEXT("SM_Acorn") || Model==TEXT("SM_BomiHouse") || Model==TEXT("SM_LumiHouse")) return FVector(179,96,15);
    if (Model.EndsWith(TEXT("Front"))) return FVector(178,107,12);
    return FVector(162,96,18);
}
}

ATownDoorLeaf::ATownDoorLeaf()
{
    PrimaryActorTick.bCanEverTick=true;
    Building=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Building"));
    SetRootComponent(Building);
    Leaf=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Leaf"));
    Leaf->SetupAttachment(Building);
    for (auto* Part : {Building.Get(),Leaf.Get()}) Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

TArray<UStaticMesh*> ATownDoorLeaf::Art(const ATownDoor& Door)
{
    const auto* Model=Door.bExit || Door.bPassage ? nullptr : Door.Model->GetStaticMesh().Get();
    TArray<UStaticMesh*> Found;
    if (!Model) return Found;
    for (const TCHAR* Part : {TEXT("Open"),TEXT("Door")})
    {
        const FString Name=Model->GetName()+Part;
        if (auto* Mesh=LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/SubProject/Object/Building/%s.%s"),*Name,*Name)))
            Found.Add(Mesh);
    }
    return Found;
}

FVector ATownDoorLeaf::Step(const ATownDoor& Door)
{
    return Door.Point->GetComponentLocation()+Door.GetActorForwardVector()*24.;
}

ATownDoorLeaf* ATownDoorLeaf::Find(const ATownDoor& Door)
{
    for (TActorIterator<ATownDoorLeaf> It(Door.GetWorld());It;++It)
        if (It->Front==&Door && !It->IsActorBeingDestroyed()) return *It;
    return nullptr;
}

ATownDoorLeaf* ATownDoorLeaf::Get(ATownDoor& Door)
{
    if (auto* Here=Find(Door)) return Here;
    const auto Parts=Art(Door);
    if (Parts.Num()<2) return nullptr;
    FActorSpawnParameters Params;
    Params.ObjectFlags|=RF_Transient;
    Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    auto* Made=Door.GetWorld()->SpawnActor<ATownDoorLeaf>(StaticClass(),Door.GetActorTransform(),Params);
    if (!Made) return nullptr;
    Made->Front=&Door;
    Made->Building->SetStaticMesh(Parts[0]);
    Made->Leaf->SetStaticMesh(Parts[1]);
    const FVector Place=DoorOf(Door.Model->GetStaticMesh()->GetName());
    Made->Side=Parts[1]->GetBounds().Origin.Y<0 ? -1.f : 1.f;
    Made->Leaf->SetRelativeLocation(FVector(Place.X,-Made->Side*Place.Y*.5,Place.Z));
    Made->Pose();
    Door.Model->SetVisibility(false);
    return Made;
}

ATownDoorLeaf* ATownDoorLeaf::Hold(ATownDoor& Door,float Seconds,bool bOpenAlready)
{
    auto* Here=Get(Door);
    if (!Here) return nullptr;
    Here->CloseAt=FMath::Max(Here->CloseAt,Door.GetWorld()->GetTimeSeconds()+Seconds);
    if (bOpenAlready)
    {
        Here->Open=1;
        Here->Pose();
    }
    return Here;
}

void ATownDoorLeaf::Rattle(ATownDoor& Door)
{
    if (auto* Here=Get(Door)) Here->StillAt=Door.GetWorld()->GetTimeSeconds()+RattleSeconds;
}

bool ATownDoorLeaf::IsHeldOpen() const { return GetWorld()->GetTimeSeconds()<CloseAt; }
bool ATownDoorLeaf::IsRattling() const { return Open<=0 && GetWorld()->GetTimeSeconds()<StillAt; }

void ATownDoorLeaf::Usher(ATownCharacterBase& Guest)
{
    Guests.AddUnique(&Guest);
}

void ATownDoorLeaf::Tick(float Seconds)
{
    Super::Tick(Seconds);
    const auto* House=Front.Get();
    const double Now=GetWorld()->GetTimeSeconds();
    if (!House)
    {
        Destroy();
        return;
    }
    const bool bHeld=IsHeldOpen();
    Open=FMath::Clamp(Open+Seconds/(bHeld ? OpenSeconds : -CloseSeconds),0.f,1.f);
    if (!bHeld) Guests.Reset();
    const FVector Goal=Step(*House);
    for (int32 Index=Guests.Num()-1;Index>=0;--Index)
    {
        auto* Guest=Guests[Index].Get();
        const FVector Way=Guest ? (Goal-Guest->GetActorLocation())*FVector(1,1,0) : FVector::ZeroVector;
        // Arrived, or already taken somewhere else.
        if (!Guest || Way.Size()<12. || Way.Size()>400.) Guests.RemoveAtSwap(Index);
        else Guest->AddMovementInput(Way.GetSafeNormal(),1.f,true);
    }
    if (!bHeld && Open<=0 && Now>=StillAt)
    {
        Destroy();
        return;
    }
    Pose();
}

void ATownDoorLeaf::Pose()
{
    float Angle=WideOpen*FMath::SmoothStep(0.f,1.f,Open);
    const double Left=StillAt-GetWorld()->GetTimeSeconds();
    if (Open<=0 && Left>0) Angle=3.4f*FMath::Abs(FMath::Sin(Left/RattleSeconds*UE_PI*3.));
    Leaf->SetRelativeRotation(FRotator(0,-Side*Angle,0));
}

void ATownDoorLeaf::EndPlay(const EEndPlayReason::Type Reason)
{
    if (auto* House=Front.Get()) House->Model->SetVisibility(true);
    Super::EndPlay(Reason);
}
