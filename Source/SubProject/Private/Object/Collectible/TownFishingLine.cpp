#include "Object/Collectible/TownFishingLine.h"
#include "Components/StaticMeshComponent.h"
#include "Core/Character/TownCharacterBase.h"
#include "Core/Inventory/TownItems.h"
#include "Engine/StaticMesh.h"
#include "Net/UnrealNetwork.h"
#include "UObject/ConstructorHelpers.h"

ATownFishingLine::ATownFishingLine()
{
    PrimaryActorTick.bCanEverTick = true;
    bReplicates = true;
    bAlwaysRelevant = true;
    PrimaryActorTick.TickGroup = TG_PostPhysics;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
    auto Make = [this](FName Name,UStaticMesh* Mesh)
    {
        auto* Part = CreateDefaultSubobject<UStaticMeshComponent>(Name);
        Part->SetupAttachment(RootComponent);
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetGenerateOverlapEvents(false);
        Part->SetCastShadow(false);
        Part->SetStaticMesh(Mesh);
        Part->SetVisibility(false);
        return Part;
    };
    static ConstructorHelpers::FObjectFinder<UStaticMesh> FloatMesh(TEXT("/Game/SubProject/Object/Collectible/SM_Bobber.SM_Bobber"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> RingMesh(TEXT("/Game/SubProject/Object/Collectible/SM_Ripple.SM_Ripple"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> LineMesh(TEXT("/Game/SubProject/Object/Collectible/SM_Line.SM_Line"));
    Float = Make(TEXT("Float"),FloatMesh.Object);
    String = Make(TEXT("Thread"),LineMesh.Object);
    Ripple = Make(TEXT("Ripple"),RingMesh.Object);
    CatchMesh = Make(TEXT("Fish"),nullptr);
}

void ATownFishingLine::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(ATownFishingLine,Cast);
}

void ATownFishingLine::OnRep_Cast()
{
    if (!Cast.Angler) return;
    if (!Fisher.IsValid()) CastFrom(Cast.Angler,Cast.Water);
    if (Cast.bBite && BiteTime<0.f) Tug();
    if (!Cast.Fish.IsNone() && !bReturning) Reel(Cast.Fish);
}

void ATownFishingLine::Finish()
{
    if (HasAuthority()) { Destroy(); return; }
    SetActorHiddenInGame(true);
    SetActorTickEnabled(false);
}

void ATownFishingLine::CastFrom(ATownCharacterBase* Angler, const FVector& Water)
{
    if (HasAuthority()) Cast={Angler,Water};
    Fisher = Angler;
    Start = Angler->RodTip();
    Surface = Water;
    Float->SetWorldLocation(Start);
    Float->SetVisibility(true);
    Float->SetWorldScale3D(FVector(1.25));
    Ripple->SetWorldLocation(Surface);
}

void ATownFishingLine::Tug()
{
    if (HasAuthority()) Cast.bBite = true;
    BiteTime = Age;
}

void ATownFishingLine::Reel(FName Fish)
{
    const auto* Spec = TownItems::Find(Fish);
    if (!Spec || !Fisher.IsValid()) { Finish(); return; }
    if (HasAuthority()) Cast.Fish = Fish;
    bReturning = true;
    Start = Surface;
    Age = 0;
    Float->SetVisibility(false);
    String->SetVisibility(false);
    const auto Path = FString::Printf(TEXT("/Game/SubProject/Object/Collectible/SM_%s.SM_%s"),
        *Spec->Art.ToString(),*Spec->Art.ToString());
    CatchMesh->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,*Path));
    CatchMesh->SetWorldLocation(Start);
    CatchMesh->SetWorldScale3D(FVector(1.3));
    CatchMesh->SetVisibility(true);
}

void ATownFishingLine::Tick(float Seconds)
{
    Super::Tick(Seconds);
    auto* Angler = Fisher.Get();
    if (!Angler)
    {
        if (HasAuthority()) Destroy();
        return;
    }

    Age += Seconds;
    constexpr float Flight = .54f;
    const bool bBite = BiteTime >= 0.f;
    const float Phase = bBite ? Age-BiteTime : Age-Flight;
    const float Ring = bReturning ? Age*2.2f : FMath::Frac(Phase*(bBite ? 2.6f : 1.14f));
    Ripple->SetVisibility((bReturning || Age>=Flight) && Ring<1.f);
    Ripple->SetWorldScale3D(FVector(.24f+Ring*1.14f,.24f+Ring*1.14f,1.f));
    if (bReturning)
    {
        constexpr float Time = .86f;
        if (Age>=Time) { Finish(); return; }
        const float T = Age/Time;
        FVector Pos = FMath::Lerp(Start,Angler->GetActorLocation()+FVector(0,0,8),T);
        Pos.Z += 490.f*Age*(Time-Age);
        CatchMesh->SetWorldLocationAndRotation(Pos,FRotator(0,180,42*FMath::Sin(T*10)));
        CatchMesh->SetWorldScale3D(FVector(1.3f*FMath::Clamp((1-T)*6,0.f,1.f)));
        return;
    }
    FVector Bob = Surface;
    if (Age<Flight)
    {
        Bob = FMath::Lerp(Start,Surface,Age/Flight);
        Bob.Z += 490.f*Age*(Flight-Age);
    }
    else
    {
        Bob.Z += bBite ? -2.8+5.6*FMath::Sin(Phase*22) : 2.2+1.5*FMath::Sin(Phase*4);
    }
    Float->SetWorldLocationAndRotation(Bob,FRotator(0,0,bBite ? 14*FMath::Sin(Phase*17) : 0));
    const FVector Tip = Angler->RodTip();
    const FVector Delta = Bob+FVector(0,0,14)-Tip;
    String->SetWorldLocationAndRotation(Tip+Delta*.5,FRotationMatrix::MakeFromZ(Delta).Rotator());
    String->SetWorldScale3D(FVector(1,1,Delta.Size()/100));
    String->SetVisibility(true);
}
