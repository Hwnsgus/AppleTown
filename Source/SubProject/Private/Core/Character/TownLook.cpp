#include "Core/Character/TownLook.h"
#include "Core/Character/TownBerthComponent.h"
#include "AbilitySystemComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/Audio/TownFeedback.h"
#include "Core/Character/TownCharacterBase.h"
#include "Core/GAS/TownInteractAbility.h"
#include "Core/GAS/TownRestAbility.h"
#include "Core/Interaction/TownFieldTools.h"
#include "Core/GAS/TownFieldAbility.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
FName PoseParent(FName Joint)
{
    if (Joint==TEXT("Eyes")) return TEXT("Head");
    if (Joint==TEXT("ForearmL")) return TEXT("ArmL");
    if (Joint==TEXT("ForearmR")) return TEXT("ArmR");
    if (Joint==TEXT("ShinL")) return TEXT("LegL");
    if (Joint==TEXT("ShinR")) return TEXT("LegR");
    if (Joint==TEXT("FootL")) return TEXT("ShinL");
    if (Joint==TEXT("FootR")) return TEXT("ShinR");
    return TEXT("Body");
}

void PreparePiece(UStaticMeshComponent& Piece,USceneComponent* Parent)
{
    Piece.SetupAttachment(Parent);
    Piece.SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Piece.SetCanEverAffectNavigation(false);
    Piece.SetGenerateOverlapEvents(false);
    Piece.SetBoundsScale(1.35f);
}
}

void FTownPoseManager::Create(ACharacter& Owner)
{
    for (const FName Name : TArray<FName>{TEXT("Body"),TEXT("Head"),TEXT("Eyes"),TEXT("ArmL"),TEXT("ArmR"),
        TEXT("LegL"),TEXT("LegR"),TEXT("WingL"),TEXT("WingR"),TEXT("Tail"),TEXT("Rod"),
        TEXT("ForearmL"),TEXT("ForearmR"),TEXT("ShinL"),TEXT("ShinR"),TEXT("FootL"),TEXT("FootR")})
    {
        auto* Piece = Owner.CreateDefaultSubobject<UStaticMeshComponent>(Name);
        USceneComponent* Parent = Name == TEXT("Body") ? Owner.GetRootComponent() :
            Parts.FindChecked(PoseParent(Name)).Get();
        PreparePiece(*Piece,Parent);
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
    bArticulated=Look->Parts.ContainsByPredicate([](const FTownPart& Part){ return Part.Joint==TEXT("ShinL"); });
    for (const auto& Pair : Parts)
    {
        if (Pair.Key==TEXT("Rod")) continue;
        auto* Mesh = Pair.Value.Get();
        const FTownPart* Art = Look->Parts.FindByPredicate([&](const auto& P) { return P.Joint == Pair.Key; });
        Mesh->SetStaticMesh(Art ? Art->Mesh.Get() : nullptr);
        if (!Art) continue;
        FVector Pivot=Art->Pivot;
        const FName Parent=PoseParent(Pair.Key);
        if (const auto* Base=Look->Parts.FindByPredicate([Parent](const FTownPart& P){ return P.Joint==Parent; }))
            Pivot-=Base->Pivot;
        if (Pair.Key==TEXT("Body"))
        {
            Pivot=Rest;
            Mesh->SetRelativeScale3D(FVector(Look->Scale));
        }
        Mesh->SetRelativeLocation(Pivot);
    }
    Parts.FindChecked(TEXT("Head"))->SetRelativeRotation(FRotator(7,0,0));
    Dress(Owner);
}

void FTownPoseManager::Wear(ACharacter& Owner, const FTownDress& Next)
{
    for (const auto& Piece : Worn.Pieces)
        if (auto* Mesh=Parts.FindRef(Piece.Joint).Get())
        {
            const FTownPart* Art=Profile ? Profile->Parts.FindByPredicate([&](const FTownPart& P){ return P.Joint==Piece.Joint; }) : nullptr;
            Mesh->EmptyOverrideMaterials();
            Mesh->SetStaticMesh(Art ? Art->Mesh.Get() : nullptr);
        }
    Worn=Next;
    Dress(Owner);
}

// Changes meshes and materials only. Every joint keeps its place and its motion.
void FTownPoseManager::Dress(ACharacter& Owner)
{
    // The profile may not be there yet. Apply comes back here.
    if (!Profile) return;
    static const FName Tint(TEXT("TintColor"));
    // One material for everything with the same color.
    TMap<TPair<UMaterialInterface*,FLinearColor>,UMaterialInstanceDynamic*> Paints;
    for (const auto& Piece : Worn.Pieces)
    {
        auto* Mesh=Parts.FindRef(Piece.Joint).Get();
        if (!Mesh)
        {
            // Made when first worn, so residents and plain players have none of these.
            Mesh=NewObject<UStaticMeshComponent>(&Owner,Piece.Joint,RF_Transient);
            PreparePiece(*Mesh,Parts.FindChecked(Piece.Joint==TEXT("Lids") ? TEXT("Eyes") : TEXT("Head")).Get());
            Mesh->RegisterComponent();
            Parts.Add(Piece.Joint,Mesh);
        }
        Mesh->EmptyOverrideMaterials();
        Mesh->SetStaticMesh(Piece.Mesh);
        for (int32 Slot=0;Piece.Mesh && Slot<FMath::Min(Piece.Tints.Num(),Mesh->GetNumMaterials());++Slot)
        {
            auto* Base=Mesh->GetMaterial(Slot);
            FLinearColor Neutral;
            if (!Base || !Base->GetVectorParameterValue(FMaterialParameterInfo(Tint),Neutral)) continue;
            auto*& Paint=Paints.FindOrAdd({Base,Piece.Tints[Slot]});
            if (!Paint)
            {
                Paint=UMaterialInstanceDynamic::Create(Base,Mesh);
                Paint->SetVectorParameterValue(Tint,Piece.Tints[Slot]);
            }
            Mesh->SetMaterial(Slot,Paint);
        }
    }
    Blink();
}

// Flat eyes would sink into a round face if they were pressed together, so a dress can bring lids. They stay and are only shown or hidden.
void FTownPoseManager::Blink()
{
    auto* Eyes=Parts.FindChecked(TEXT("Eyes")).Get();
    auto* Lids=Parts.FindRef(TEXT("Lids")).Get();
    const bool bLids=Lids && Lids->GetStaticMesh(),bShut=bLids && Lid<.8f;
    Eyes->SetRelativeScale3D(FVector(1,1,bLids ? 1.f : Lid));
    Eyes->SetVisibility(!bShut);
    if (Lids) Lids->SetVisibility(bShut);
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
    Run=FMath::FInterpTo(Run,FMath::Clamp((Rate-340.f)/190.f,0.f,1.f),Seconds,10.f);
    Walk=FMath::Fmod(Walk+Rate*Seconds*(.057f-.013f*Run),2*UE_PI);
    const float Stride=FMath::Sin(Walk)*Speed;
    const bool bFlying=Profile->bFlying;
    const bool bAsleep=ASC->HasMatchingGameplayTag(TownTags::Asleep);
    Sit=FMath::FInterpTo(Sit,ASC->HasMatchingGameplayTag(TownTags::Sitting)?1.f:0.f,Seconds,11.f);
    Lie=FMath::FInterpTo(Lie,ASC->HasMatchingGameplayTag(TownTags::Lying)?1.f:0.f,Seconds,11.f);
    const float Awake=1.f-FMath::Max(Sit,Lie);
    const float Breath=bAsleep ? FMath::Sin(Time*1.5f) : 0.f;
    const float Float=bFlying ? Awake*(5.f*FMath::Sin(Time*3.3f)+4.f) : 0.f;
    const bool bTalking=ASC->HasMatchingGameplayTag(TownTags::Talking);
    const auto* Bed=Owner.GetBerth();
    const bool bInBed=Bed && Bed->IsTaken();
    const int32 Tool=bInBed ? INDEX_NONE : TownFieldTools::Equipped(*ASC);
    const bool bEquipped=Tool!=INDEX_NONE;
    const bool bRod=!bInBed && ASC->HasMatchingGameplayTag(TownTags::Rod);
    const bool bFishing=ASC->HasMatchingGameplayTag(TownTags::Fishing);
    CastAngle=FMath::FInterpTo(CastAngle,bFishing?1.f:0.f,Seconds,8.f);
    auto At=[this](FName Name){return Parts.FindChecked(Name).Get();};
    StrokeTime=ASC->HasMatchingGameplayTag(TownTags::UsingTool) ? StrokeTime+Seconds : 0.f;
    const float Stroke=FMath::Square(FMath::Sin(StrokeTime*PI/.65f));
    const float Sweep=Tool==3 ? Stroke : 0.f;
    const float Lean=-4.f*Speed-8.f*Run-15.f*Stroke+11.f*Sweep;
    const float Bounce=bArticulated ? (4.5f*Run+1.8f)*Stride*Stride-.6f*Speed : 3.4f*FMath::Abs(Stride);
    FTransform Body(FRotator(Lean+90.f*Lie,3.4f*Stride,2.6f*Stride),Rest*(1.f-Lie)+FVector(62.f*Lie,0,Float+Bounce+Lie*(Breath-88.f)));
    if (bInBed) Berth=Bed->Pose();
    if (Berth)
    {
        // Seen in the bed, although the character still stands next to it.
        const float There=FMath::Max(Sit,Lie);
        if (!bInBed && There<.02f) Berth.Reset();
        else Body.Blend(Body,(Body*(*Berth)).GetRelativeTransform(Owner.GetActorTransform()),There);
    }
    At(TEXT("Body"))->SetRelativeLocationAndRotation(Body.GetLocation(),Body.GetRotation());
    At(TEXT("Head"))->SetRelativeRotation(FRotator(7.f+FMath::Sin(Time*(bTalking?7.f:2.1f))*(bTalking?4.f:1.6f)+(bAsleep ? -15.f*(1.f-Lie)+3.f*Breath : 0.f),
        -3.4f*Stride,1.75f*FMath::Sin(Time*1.9f)-2.f*Stride));
    Lid=bAsleep ? .09f : FMath::Clamp(FMath::Abs(FMath::Fmod(Time,3.87f)-.13f)*14.f,.09f,1.f);
    Blink();
    auto Limb=[&](float Side,FName Arm,FName Forearm,FName Leg,FName Shin,FName Foot)
    {
        const bool bHolding=Side>0 && bEquipped;
        const float Swing=Side*Stride*Awake;
        const float Shoulder=(28.f+12.f*Run)*Swing-17.f*Run;
        At(Arm)->SetRelativeRotation(FRotator(bHolding ? 26+31*CastAngle+28*Stroke : Shoulder,0,Side*2*FMath::Sin(Time*2.4f)));
        float Hip=82.f*Sit-31.f*Swing;
        if (bArticulated)
        {
            // The recovering foot folds behind the hip, then extends before contact.
            const float Recovery=FMath::Max(0.f,-Side*FMath::Cos(Walk))*Speed*Awake;
            const float Bend=(26.f+44.f*Run)*Recovery;
            Hip+=-Lean-13.f*Run*Swing+.61f*Bend;
            At(Shin)->SetRelativeRotation(FRotator(-Bend-78.f*Sit,0,0));
            At(Foot)->SetRelativeRotation(FRotator(-Hip-Lean+Bend*.82f+78.f*Sit,0,0));
            At(Forearm)->SetRelativeRotation(FRotator(bHolding ? 6.f : 7.f+42.f*Run+9.f*Swing,0,0));
        }
        At(Leg)->SetRelativeRotation(FRotator(Hip,0,0));
    };
    Limb(1,TEXT("ArmL"),TEXT("ForearmL"),TEXT("LegL"),TEXT("ShinL"),TEXT("FootL"));
    Limb(-1,TEXT("ArmR"),TEXT("ForearmR"),TEXT("LegR"),TEXT("ShinR"),TEXT("FootR"));
    auto* Rod=At(TEXT("Rod"));
    if (HeldTool!=Tool)
    {
        HeldTool=Tool;
        if (bEquipped)
        {
            const TCHAR* Asset=TownFieldTools::List()[Tool].Mesh;
            Rod->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,*FString::Printf(
                TEXT("/Game/SubProject/Object/Collectible/%s.%s"),Asset,Asset)));
        }
        Rod->SetVisibility(bEquipped);
    }
    if (bEquipped)
    {
        const float Cast=bRod ? CastAngle : 0.f;
        Rod->SetRelativeLocation(FVector(16+9*Cast+15*Stroke,34,45+10*Cast-10*Stroke+28*Sweep));
        // Tip the wide tools away from the head while keeping the grip in the palm.
        Rod->SetRelativeRotation(bRod ? FRotator(-18-42*Cast+2*FMath::Sin(Time*3),0,0) :
            FRotator(-28+2*FMath::Sin(Time*3)-96*Stroke+52*Sweep,35-39*Stroke-18*Sweep,32-26*Stroke));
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
    if (bLeft!=bLeftStep && Speed>.2f && Owner.IsPlayerControlled() && Owner.IsLocallyControlled() && !bFlying)
        World->GetSubsystem<UTownFeedback>()->Play(TEXT("Step"),bLeft?.94f:1.08f,.56f);
    bLeftStep=bLeft;
}
