#include "Core/Character/TownCharacterBase.h"
#include "Abilities/GameplayAbility.h"
#include "AbilitySystemComponent.h"
#include "Core/GAS/TownAttributeSet.h"
#include "Core/GAS/TownInteractAbility.h"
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
}

UAbilitySystemComponent* ATownCharacterBase::GetAbilitySystemComponent() const
{
    return AbilitySystem;
}

bool ATownCharacterBase::IsVisitor() const
{
    return GetLocalRole()<ROLE_Authority || (IsPlayerControlled() && !IsLocallyControlled());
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
