#include "Player/Character/TownPlayerCharacter.h"
#include "Engine/World.h"
#include "Player/Catalog/TownFurnitureBookComponent.h"
#include "Player/Catalog/TownFurnitureDiscoverySubsystem.h"
#include "Business/Cafe/TownCafeStockComponent.h"
#include "Business/Employment/TownStaffComponent.h"
#include "Business/Employment/TownWorkRecordComponent.h"
#include "Business/Startup/TownBusinessComponent.h"
#include "Business/Startup/TownLedgerComponent.h"
#include "AbilitySystemComponent.h"
#include "Camera/CameraComponent.h"
#include "Core/Character/TownBerthComponent.h"
#include "Core/Character/TownWalkComponent.h"
#include "Core/Crafting/TownCraftAbility.h"
#include "Core/Crafting/TownRecipeBookComponent.h"
#include "Core/GAS/TownRestAbility.h"
#include "Core/GAS/TownRunAbility.h"
#include "Core/GAS/TownFieldAbility.h"
#include "Core/Inventory/TownInventoryComponent.h"
#include "Core/Interaction/TownHostLineComponent.h"
#include "Core/Inventory/TownStorageComponent.h"
#include "Core/Wallet/TownWalletComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Player/Customization/TownStyleComponent.h"
#include "Player/Customization/TownWardrobeComponent.h"
#include "Player/Friendship/TownFriendshipComponent.h"
#include "Town/Decoration/TownEditPassComponent.h"
#include "Town/Housing/TownLoanComponent.h"
#include "Town/Housing/TownPassComponent.h"
#include "Town/Session/TownCardComponent.h"

ATownPlayerCharacter::ATownPlayerCharacter(const FObjectInitializer& Initializer)
    : Super(Initializer.SetDefaultSubobjectClass<UTownWalkComponent>(ACharacter::CharacterMovementComponentName))
{
    // A guest gets their abilities from the host. Residents keep theirs there.
    AbilitySystem->SetIsReplicated(true);
    AbilitySystem->SetReplicationMode(EGameplayEffectReplicationMode::Mixed);
    Look = TSoftObjectPtr<UTownLook>(FSoftObjectPath(TEXT("/Game/SubProject/Player/Character/Pip/DA_Pip.DA_Pip")));
    Friendship = CreateDefaultSubobject<UTownFriendshipComponent>(TEXT("Friendship"));
    Wallet = CreateDefaultSubobject<UTownWalletComponent>(TEXT("Wallet"));
    Recipes = CreateDefaultSubobject<UTownRecipeBookComponent>(TEXT("Recipes"));
    FurnitureBook = CreateDefaultSubobject<UTownFurnitureBookComponent>(TEXT("FurnitureBook"));
    Work = CreateDefaultSubobject<UTownWorkRecordComponent>(TEXT("Work"));
    Business = CreateDefaultSubobject<UTownBusinessComponent>(TEXT("Business"));
    Staff = CreateDefaultSubobject<UTownStaffComponent>(TEXT("Staff"));
    Ledger = CreateDefaultSubobject<UTownLedgerComponent>(TEXT("Ledger"));
    Shelf = CreateDefaultSubobject<UTownCafeStockComponent>(TEXT("Shelf"));
    Loan = CreateDefaultSubobject<UTownLoanComponent>(TEXT("Loan"));
    Storage = CreateDefaultSubobject<UTownStorageComponent>(TEXT("Storage"));
    HostLine = CreateDefaultSubobject<UTownHostLineComponent>(TEXT("HostLine"));
    Pass = CreateDefaultSubobject<UTownPassComponent>(TEXT("Pass"));
    EditPass = CreateDefaultSubobject<UTownEditPassComponent>(TEXT("EditPass"));
    Berth = CreateDefaultSubobject<UTownBerthComponent>(TEXT("Berth"));
    Card = CreateDefaultSubobject<UTownCardComponent>(TEXT("Card"));
    Style = CreateDefaultSubobject<UTownStyleComponent>(TEXT("Style"));
    Wardrobe = CreateDefaultSubobject<UTownWardrobeComponent>(TEXT("Wardrobe"));
    bUseControllerRotationYaw = false;
    GetCharacterMovement()->bOrientRotationToMovement = true;
    GetCharacterMovement()->RotationRate = FRotator(0, 660, 0);
    GetCharacterMovement()->MaxWalkSpeed = 340;
    StartupAbilities.Add(UTownFieldAbility::StaticClass());
    StartupAbilities.Add(UTownRunAbility::StaticClass());
    // Guests cannot give themselves an ability at the bench.
    StartupAbilities.Add(UTownCraftAbility::StaticClass());
    StartupAbilities.Add(UTownSitAbility::StaticClass());
    StartupAbilities.Add(UTownLieAbility::StaticClass());
    Boom = CreateDefaultSubobject<USpringArmComponent>(TEXT("FixedBoom"));
    Boom->SetupAttachment(GetRootComponent());
    Boom->SetUsingAbsoluteRotation(true);
    Boom->SetRelativeRotation(FRotator(-27.5, 0, 0));
    Boom->TargetArmLength = 1180;
    Boom->TargetOffset = FVector(0,0,46);
    Boom->bDoCollisionTest = false;
    TownCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("TownCamera"));
    TownCamera->SetupAttachment(Boom, USpringArmComponent::SocketName);
    TownCamera->FieldOfView = 72;
}

void ATownPlayerCharacter::BeginPlay()
{
    if (HasAuthority() && Inventory->Count(TownItems::Rod) == 0) Inventory->TryAdd(TownItems::Rod);
    Super::BeginPlay();
    GetWorld()->GetSubsystem<UTownFurnitureDiscoverySubsystem>()->Register(this);
}

void ATownPlayerCharacter::EndPlay(const EEndPlayReason::Type Reason)
{
    if (auto* Discovery=GetWorld()->GetSubsystem<UTownFurnitureDiscoverySubsystem>()) Discovery->Unregister(this);
    Super::EndPlay(Reason);
}
