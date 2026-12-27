#include "Core/Character/TownLook.h"
#include "AbilitySystemComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/Audio/TownFeedback.h"
#include "Core/Character/TownCharacterBase.h"
#include "Core/GAS/TownInteractAbility.h"
#include "Core/GAS/TownRestAbility.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "UObject/ConstructorHelpers.h"

void FTownPoseManager::Create(ACharacter& Owner)
{
    for (const FName Name : TArray<FName>{TEXT("Body"),TEXT("Head"),TEXT("Eyes"),TEXT("ArmL"),TEXT("ArmR"),
        TEXT("LegL"),TEXT("LegR"),TEXT("WingL"),TEXT("WingR"),TEXT("Tail"),TEXT("Rod")})
    {
        auto* Piece = Owner.CreateDefaultSubobject<UStaticMeshComponent>(Name);
        USceneComponent* Parent = Name == TEXT("Body") ? Owner.GetRootComponent() :
            Parts.FindChecked(Name==TEXT("Eyes") ? TEXT("Head") : TEXT("Body")).Get();
        Piece->SetupAttachment(Parent);
        Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Piece->SetCanEverAffectNavigation(false);
        Piece->SetGenerateOverlapEvents(false);
        Piece->SetBoundsScale(1.35f);
        Parts.Add(Name, Piece);
    }
    static ConstructorHelpers::FObjectFinder<UStaticMesh> RodMesh(TEXT("/Game/SubProject/Object/Collectible/SM_Rod.SM_Rod"));
    auto* Rod = Parts.FindChecked(TEXT("Rod")).Get();
    Rod->SetStaticMesh(RodMesh.Object);
    Rod->SetVisibility(false);
    Rod->SetRelativeLocation(FVector(13,36,45));
    Rod->SetRelativeRotation(FRotator(-17,0,0));
}

void FTownPoseManager::Apply(ACharacter& Owner, UTownLook* Look)
{
    if (!Look) return;
    Profile = Look;
    Phase = (Owner.GetUniqueID()%67)*.21f;
    Rest = FVector(0,0,-Owner.GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight());
    FVector Neck(0);
    for (const auto& P : Look->Parts)
        if (P.Joint == TEXT("Head")) Neck=P.Pivot;
    for (const auto& Pair : Parts)
    {
        if (Pair.Key==TEXT("Rod")) continue;
        auto* Mesh = Pair.Value.Get();
        const FTownPart* Art = Look->Parts.FindByPredicate([&](const auto& P) { return P.Joint == Pair.Key; });
        Mesh->SetStaticMesh(Art ? Art->Mesh.Get() : nullptr);
        if (!Art) continue;
        FVector Pivot=Art->Pivot;
        if (Pair.Key==TEXT("Eyes")) Pivot-=Neck;
        if (Pair.Key==TEXT("Body"))
        {
            Pivot=Rest;
            Mesh->SetRelativeScale3D(FVector(Look->Scale));
        }
        Mesh->SetRelativeLocation(Pivot);
    }
    Parts.FindChecked(TEXT("Head"))->SetRelativeRotation(FRotator(7,0,0));
}

FVector FTownPoseManager::RodTip() const
{
    return Parts.FindChecked(TEXT("Rod"))->GetComponentTransform().TransformPosition(FVector(12,0,135));
}

void FTownPoseManager::Update(ATownCharacterBase& Owner, float Seconds)
{
    if (!Profile) return;
    auto* ASC=Owner.GetAbilitySystemComponent();
    auto* World=Owner.GetWorld();
    const float Time=World->GetTimeSeconds()+Phase;
    const float Rate=Owner.GetVelocity().Size2D();
    Speed=FMath::FInterpTo(Speed,FMath::Clamp(Rate/305.f,0.f,1.f),Seconds,13.f);
    Walk=FMath::Fmod(Walk+Rate*Seconds*.057f,2*UE_PI);
    const float Stride=FMath::Sin(Walk)*Speed;
    const bool bFlying=Profile->bFlying;
    const bool bAsleep=ASC->HasMatchingGameplayTag(TownTags::Asleep);
    Sit=FMath::FInterpTo(Sit,ASC->HasMatchingGameplayTag(TownTags::Sitting)?1.f:0.f,Seconds,11.f);
    Lie=FMath::FInterpTo(Lie,ASC->HasMatchingGameplayTag(TownTags::Lying)?1.f:0.f,Seconds,11.f);
    const float Awake=1.f-FMath::Max(Sit,Lie);
    const float Breath=bAsleep ? FMath::Sin(Time*1.5f) : 0.f;
    const float Float=bFlying ? Awake*(5.f*FMath::Sin(Time*3.3f)+4.f) : 0.f;
    const bool bTalking=ASC->HasMatchingGameplayTag(TownTags::Talking);
    const bool bRod=ASC->HasMatchingGameplayTag(TownTags::Rod);
    const bool bFishing=ASC->HasMatchingGameplayTag(TownTags::Fishing);
    CastAngle=FMath::FInterpTo(CastAngle,bFishing?1.f:0.f,Seconds,8.f);
    auto At=[this](FName Name){return Parts.FindChecked(Name).Get();};
    At(TEXT("Body"))->SetRelativeLocation(Rest*(1.f-Lie)+FVector(62.f*Lie,0,Float+3.4f*FMath::Abs(Stride)+Lie*(Breath-88.f)));
    At(TEXT("Body"))->SetRelativeRotation(FRotator(-4.f*Speed+90.f*Lie,3.4f*Stride,2.6f*Stride));
    At(TEXT("Head"))->SetRelativeRotation(FRotator(7.f+FMath::Sin(Time*(bTalking?7.f:2.1f))*(bTalking?4.f:1.6f)+(bAsleep ? -15.f*(1.f-Lie)+3.f*Breath : 0.f),
        -3.4f*Stride,1.75f*FMath::Sin(Time*1.9f)-2.f*Stride));
    const float Blink=bAsleep ? .09f : FMath::Clamp(FMath::Abs(FMath::Fmod(Time,3.87f)-.13f)*14.f,.09f,1.f);
    At(TEXT("Eyes"))->SetRelativeScale3D(FVector(1,1,Blink));
    At(TEXT("ArmL"))->SetRelativeRotation(FRotator(bRod ? 26+31*CastAngle : 28*Stride,0,2*FMath::Sin(Time*2.4f)));
    At(TEXT("ArmR"))->SetRelativeRotation(FRotator(-28*Stride,0,0));
    At(TEXT("LegL"))->SetRelativeRotation(FRotator(-31*Stride+82*Sit,0,0));
    At(TEXT("LegR"))->SetRelativeRotation(FRotator(31*Stride+82*Sit,0,0));
    auto* Rod=At(TEXT("Rod"));
    if (Rod->IsVisible()!=bRod) Rod->SetVisibility(bRod);
    if (bRod)
    {
        Rod->SetRelativeLocation(FVector(16+9*CastAngle,34,45+10*CastAngle));
        Rod->SetRelativeRotation(FRotator(-18-42*CastAngle+2*FMath::Sin(Time*3),0,0));
    }
    if (bFlying)
    {
        const float Flap = 27*Awake*FMath::Sin(Time*17.f)+4*(1-Awake)*FMath::Sin(Time*2.f);
        At(TEXT("WingL"))->SetRelativeRotation(FRotator(0,Flap,0));
        At(TEXT("WingR"))->SetRelativeRotation(FRotator(0,-Flap,0));
    }
    else if (At(TEXT("Tail"))->GetStaticMesh())
        At(TEXT("Tail"))->SetRelativeRotation(FRotator(0,14*FMath::Sin(Time*3),0));
    const bool bLeft = FMath::Cos(Walk)>0;
    if (bLeft!=bLeftStep && Speed>.2f && Owner.IsPlayerControlled() && !bFlying)
        World->GetSubsystem<UTownFeedback>()->Play(TEXT("Step"),bLeft?.94f:1.08f,.56f);
    bLeftStep=bLeft;
}
