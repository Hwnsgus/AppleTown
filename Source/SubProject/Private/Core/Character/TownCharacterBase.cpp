#include "Core/Character/TownCharacterBase.h"
#include "Abilities/GameplayAbility.h"
#include "AbilitySystemComponent.h"
#include "Core/Character/TownBerthComponent.h"
#include "Core/Character/TownShownStateComponent.h"
#include "Core/Audio/TownFeedback.h"
#include "Core/GAS/TownAttributeSet.h"
#include "Core/Interaction/TownHostLineComponent.h"
#include "Core/GAS/TownInteractAbility.h"
#include "Core/GAS/TownRestAbility.h"
#include "Core/Interaction/TownGuestSubsystem.h"
#include "Core/Interaction/TownInteractionSubsystem.h"
#include "Engine/World.h"
#include "Core/Inventory/TownInventoryComponent.h"

ATownCharacterBase::ATownCharacterBase(const FObjectInitializer& Initializer) : Super(Initializer)
{
    PrimaryActorTick.bCanEverTick = true;
    Pose.Create(*this);
    Inventory = CreateDefaultSubobject<UTownInventoryComponent>(TEXT("Inventory"));
    AbilitySystem = CreateDefaultSubobject<UAbilitySystemComponent>(TEXT("AbilitySystem"));
    StartupAbilities.Add(UTownInteractAbility::StaticClass());
    Attributes = CreateDefaultSubobject<UTownAttributeSet>(TEXT("Attributes"));
    ShownState = CreateDefaultSubobject<UTownShownStateComponent>(TEXT("ShownState"));
    // A village has few people. A guest who comes late must find even those who are out of sight.
    bAlwaysRelevant = true;
}

UAbilitySystemComponent* ATownCharacterBase::GetAbilitySystemComponent() const
{
    return AbilitySystem;
}

FVector ATownCharacterBase::HeadSpot() const
{
    const FVector Place=Berth && Berth->IsTaken() ? Berth->Pose().GetLocation() : GetActorLocation();
    return Place+FVector(0,0,AbilitySystem->HasMatchingGameplayTag(TownTags::Lying) ? 40 : 95);
}

bool ATownCharacterBase::IsVisitor() const
{
    return GetLocalRole()<ROLE_Authority || (IsPlayerControlled() && !IsLocallyControlled());
}

void ATownCharacterBase::Tell(const FText& Message,FName Cue,FName Item) const
{
    if (!IsPlayerControlled()) return;
    if (IsLocallyControlled()) GetWorld()->GetSubsystem<UTownFeedback>()->Notify(Message,Cue,Item);
    else if (HostLine && HasAuthority()) HostLine->ClientTell(Message,Cue,Item);
}

void ATownCharacterBase::Hear(FName Cue,float Pitch,float Gain) const
{
    if (!IsPlayerControlled()) return;
    if (IsLocallyControlled()) GetWorld()->GetSubsystem<UTownFeedback>()->Play(Cue,Pitch,Gain);
    else if (HostLine && HasAuthority()) HostLine->ClientHear(Cue,Pitch,Gain);
}

void ATownCharacterBase::TellDoing(const FText& Message,FName Cue,FName Item) const
{
    if (HostLine && IsRemoteGuest()) HostLine->ClientTellDoing(Message,Cue,Item,GetWorld()->GetSubsystem<UTownGuestSubsystem>()->HeardFrom(*this));
    else Tell(Message,Cue,Item);
}

void ATownCharacterBase::HearDoing(FName Cue) const
{
    if (HostLine && IsRemoteGuest()) HostLine->ClientHearDoing(Cue,GetWorld()->GetSubsystem<UTownGuestSubsystem>()->HeardFrom(*this));
    else Hear(Cue);
}

void ATownCharacterBase::Face(const FVector& Direction)
{
    const FVector Flat=Direction.GetSafeNormal2D();
    if (Flat.IsNearlyZero()) return;
    SetActorRotation(Flat.Rotation());
    // Guests turn themselves, so the host has to ask.
    if (HostLine && IsRemoteGuest()) HostLine->ClientFace(Flat.Rotation().Yaw,GetWorld()->GetSubsystem<UTownGuestSubsystem>()->HeardFrom(*this));
}

void ATownCharacterBase::GatherCurrentMovement()
{
    Super::GatherCurrentMovement();
    const auto* Seat=GetAttachParentActor();
    if (!Seat || Seat->GetIsReplicated() || Seat->IsNameStableForNetworking()) return;
    // The engine offers no way to leave the attachment out.
    auto& Attachment=const_cast<FRepAttachment&>(GetAttachmentReplication());
    Attachment.AttachParent=nullptr;
    Attachment.AttachComponent=nullptr;
    FRepMovement Place=GetReplicatedMovement();
    Place.Location=FRepMovement::RebaseOntoZeroOrigin(GetActorLocation(),this);
    Place.Rotation=GetActorRotation();
    Place.LinearVelocity=Place.AngularVelocity=FVector::ZeroVector;
    Place.bRepPhysics=false;
    SetReplicatedMovement(Place);
}

void ATownCharacterBase::BeginPlay()
{
    Pose.Apply(*this,Look.LoadSynchronous());
    // Initialize before Blueprint BeginPlay, even for unpossessed residents.
    AbilitySystem->AddSpawnedAttribute(Attributes);
    AbilitySystem->InitAbilityActorInfo(this, this);
    if (HasAuthority())
    {
        for (const TSubclassOf<UGameplayAbility>& Ability : StartupAbilities)
        {
            if (Ability && !Ability->HasAnyClassFlags(CLASS_Abstract) &&
                !AbilitySystem->FindAbilitySpecFromClass(Ability))
            {
                AbilitySystem->GiveAbility(FGameplayAbilitySpec(Ability, 1));
            }
        }
    }
    Super::BeginPlay();
}

void ATownCharacterBase::PossessedBy(AController* NewController)
{
    Super::PossessedBy(NewController);
    AbilitySystem->InitAbilityActorInfo(this, this);
}

void ATownCharacterBase::UnPossessed()
{
    Super::UnPossessed();
    AbilitySystem->RefreshAbilityActorInfo();
}

void ATownCharacterBase::OnRep_Controller()
{
    Super::OnRep_Controller();
    AbilitySystem->InitAbilityActorInfo(this, this);
}

void ATownCharacterBase::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    if (auto* Manager = UWorld::GetSubsystem<UTownInteractionSubsystem>(GetWorld()))
    {
        Manager->RemoveUser(this);
    }
    AbilitySystem->CancelAllAbilities();
    Super::EndPlay(EndPlayReason);
    AbilitySystem->ClearActorInfo();
}

void ATownCharacterBase::OnConstruction(const FTransform& Transform)
{
    Super::OnConstruction(Transform);
    Pose.Apply(*this, Look.LoadSynchronous());
}

void ATownCharacterBase::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    Pose.Update(*this, DeltaSeconds);
}
