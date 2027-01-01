#include "Object/Collectible/TownPickup.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/Audio/TownFeedback.h"
#include "Core/Interaction/TownInteractionPoint.h"
#include "Core/Inventory/TownItems.h"
#include "Engine/GameInstance.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Net/UnrealNetwork.h"

namespace
{
// Wildflower bouquets and scallop shells face +X in mesh space; turn 180 degrees to face the island camera.
float PickupBaseYaw(FName Id)
{
    return (Id == TownItems::Flower || Id == TownItems::Shell) ? 180.f : 0.f;
}
}

ATownPickup::ATownPickup()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.bStartWithTickEnabled = false;
    bReplicates = true;
    bAlwaysRelevant = true;
    SetNetUpdateFrequency(5.f);
    Hover = CreateDefaultSubobject<USphereComponent>(TEXT("Hover"));
    SetRootComponent(Hover);
    Hover->InitSphereRadius(20.f);
    Hover->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    Hover->SetCollisionResponseToAllChannels(ECR_Ignore);
    Hover->SetCollisionResponseToChannel(ECC_Camera,ECR_Block);
    Visual = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Visual"));
    Visual->SetupAttachment(Hover);
    Visual->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Point = CreateDefaultSubobject<UTownInteractionPoint>(TEXT("Pickup"));
    Point->SetupAttachment(Hover);
    Point->Action = ETownAction::Pickup;
    Point->bEnabled = false;
}

void ATownPickup::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(ATownPickup,Fall);
}

void ATownPickup::OnRep_Fall()
{
    // The landing itself is already on its way here.
    if (Item==Fall.Item || !TownItems::IsPickup(Fall.Item)) return;
    SetActorLocation(Fall.Origin);
    Release(Fall.Item,Fall.End,Fall.Delay,Fall.bLanded);
}

void ATownPickup::Release(FName Id, const FVector& End, float Delay, bool bInstant)
{
    const FTownItemSpec* Spec = TownItems::Find(Id);
    check(Spec);
    Item = Id;
    Origin = GetActorLocation();
    Destination = End;
    Age = -Delay;
    Flight = FMath::Sqrt(2.f * FMath::Max(0.f, float(Origin.Z - End.Z)) / 980.f) + .14f;
    Point->DisplayName = Spec->Name;
    Point->Prompt = FText::Format(NSLOCTEXT("Town", "Pick", "{0} 줍기"), Spec->Name);
    const FString Art = TownItems::IsFossil(Id) ? FString(TEXT("FossilCommon")) : Spec->Art.ToString();
    const FString Path = FString::Printf(TEXT("/Game/SubProject/Object/Collectible/SM_%s.SM_%s"),*Art,*Art);
    Visual->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,*Path));
    Visual->SetRelativeRotation(FRotator(0.f, PickupBaseYaw(Id), 0.f));
    if (HasAuthority()) Fall={Id,Origin,End,Delay,bInstant};
    if (bInstant) SetActorLocation(End);
    Point->bEnabled = bInstant;
    SetActorTickEnabled(!bInstant);
}

// With friends around, things fall down all over the island.
bool ATownPickup::IsWithinEarshot() const
{
    if (GetNetMode() == NM_Standalone) return true;
    const auto* PC = GetGameInstance() ? GetGameInstance()->GetFirstLocalPlayerController(GetWorld()) : nullptr;
    return PC && PC->GetPawn() && FVector::Dist2D(PC->GetPawn()->GetActorLocation(),Destination) < 1500.;
}

void ATownPickup::Tick(float Seconds)
{
    Super::Tick(Seconds);
    Age += Seconds;
    if (Age < 0.f) return;
    const float Fraction = FMath::Min(Age / Flight, 1.f);
    FVector P = FMath::Lerp(Origin,Destination,Fraction);
    P.Z += 490.f * Flight * Flight * Fraction * (1.f - Fraction);
    if (Age >= Flight)
    {
        if (Age - Seconds < Flight && IsWithinEarshot())
            GetWorld()->GetSubsystem<UTownFeedback>()->Play(TEXT("Land"), FMath::FRandRange(.93f,1.13f));
        const float Bounce = FMath::Clamp((Age-Flight)/.235f,0.f,1.f);
        P.Z += 27.f * Bounce * (1.f-Bounce);
        if (Bounce >= 1.f)
        {
            Point->bEnabled = true;
            Fall.bLanded = true;
            SetActorTickEnabled(false);
        }
    }
    SetActorLocation(P);
    Visual->SetRelativeRotation(FRotator(0.f, PickupBaseYaw(Item), 22.f*FMath::Sin(Fraction*UE_PI)));
}
