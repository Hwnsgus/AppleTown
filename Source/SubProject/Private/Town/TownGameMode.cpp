#include "Town/TownGameMode.h"
#include "Business/Cafe/TownCafeStaffSubsystem.h"
#include "Player/Input/TownController.h"
#include "Player/Character/TownPlayerCharacter.h"
#include "Player/UI/TownHUD.h"
#include "Engine/World.h"
#include "NPC/Schedule/TownRoutineSubsystem.h"
#include "Town/Harvest/TownForageSubsystem.h"
#include "Town/Save/TownOrchardSave.h"

ATownGameMode::ATownGameMode()
{
    DefaultPawnClass = ATownPlayerCharacter::StaticClass();
    PlayerControllerClass = ATownController::StaticClass();
    HUDClass = ATownHUD::StaticClass();
}

void ATownGameMode::StartPlay()
{
    Super::StartPlay();
    if (auto* Controller = GetWorld()->GetFirstPlayerController())
        GetWorld()->GetSubsystem<UTownOrchardSaveSubsystem>()->Start(Controller->GetPawn<ATownCharacterBase>());
    // After the save, so nothing is scattered twice and residents wake up to the right hour and the player's furniture.
    if (GIsAutomationTesting) return;
    GetWorld()->GetSubsystem<UTownForageSubsystem>()->Start();
    GetWorld()->GetSubsystem<UTownRoutineSubsystem>()->Start();
    GetWorld()->GetSubsystem<UTownCafeStaffSubsystem>()->Start();
}
