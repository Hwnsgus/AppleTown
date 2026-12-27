#include "NPC/Character/TownNPCCharacter.h"
#include "Core/GAS/TownRestAbility.h"
#include "Core/Interaction/TownInteractionPoint.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "NPC/Personality/TownResidentData.h"
#include "NPC/Schedule/TownRoutineComponent.h"
#include "NPC/TownNeighborSubsystem.h"

ATownNPCCharacter::ATownNPCCharacter()
{
    Look = TSoftObjectPtr<UTownLook>(FSoftObjectPath(TEXT("/Game/SubProject/NPC/Character/Miso/DA_Miso.DA_Miso")));
    TalkPoint = CreateDefaultSubobject<UTownInteractionPoint>(TEXT("TalkPoint"));
    TalkPoint->SetupAttachment(GetRootComponent());
    TalkPoint->Action = ETownAction::Talk;
    TalkPoint->DisplayName = NSLOCTEXT("Town", "Resident", "주민");
    TalkPoint->Dialogue = NSLOCTEXT("Town", "Greeting", "안녕! 오늘은 어디로 놀러 가?");
    TalkPoint->Prompt = NSLOCTEXT("TownInteraction", "Talk", "대화하기");
    Routine = CreateDefaultSubobject<UTownRoutineComponent>(TEXT("Routine"));
    StartupAbilities.Add(UTownSitAbility::StaticClass());
    StartupAbilities.Add(UTownLieAbility::StaticClass());
    bUseControllerRotationYaw = false;
    GetCharacterMovement()->bOrientRotationToMovement = true;
    GetCharacterMovement()->RotationRate = FRotator(0,420,0);
    GetCharacterMovement()->MaxAcceleration = 900;
}

void ATownNPCCharacter::BeginPlay()
{
    if (Resident)
    {
        TalkPoint->DisplayName = Resident->DisplayName;
        if (!Resident->Look.IsNull()) Look = Resident->Look;
    }
    Super::BeginPlay();
    if (auto* Neighbors = GetWorld()->GetSubsystem<UTownNeighborSubsystem>()) Neighbors->Join(this);
}

void ATownNPCCharacter::EndPlay(const EEndPlayReason::Type Reason)
{
    if (auto* Neighbors = UWorld::GetSubsystem<UTownNeighborSubsystem>(GetWorld())) Neighbors->Leave(this);
    Super::EndPlay(Reason);
}
