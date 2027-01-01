#include "Town/TownGameMode.h"
#include "Business/Cafe/TownCafeStaffSubsystem.h"
#include "Player/Input/TownController.h"
#include "Player/Character/TownPlayerCharacter.h"
#include "Player/UI/TownHUD.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/GameSession.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerState.h"
#include "NPC/Schedule/TownRoutineSubsystem.h"
#include "Town/Harvest/TownForageSubsystem.h"
#include "Town/Save/TownOrchardSave.h"
#include "Town/Session/TownGameState.h"
#include "Town/Session/TownSessionSubsystem.h"
#include "Town/Session/TownVisitSubsystem.h"

ATownGameMode::ATownGameMode()
{
    DefaultPawnClass = ATownPlayerCharacter::StaticClass();
    PlayerControllerClass = ATownController::StaticClass();
    HUDClass = ATownHUD::StaticClass();
    GameStateClass = ATownGameState::StaticClass();
}

void ATownGameMode::InitGame(const FString& MapName,const FString& Options,FString& ErrorMessage)
{
    Super::InitGame(MapName,Options,ErrorMessage);
    // Not up to the address somebody types. Spectators would be a way around the limit.
    GameSession->MaxPlayers=UTownSessionSubsystem::MaxPeople;
    GameSession->MaxSpectators=0;
}

void ATownGameMode::PreLogin(const FString& Options,const FString& Address,const FUniqueNetIdRepl& UniqueId,FString& ErrorMessage)
{
    Super::PreLogin(Options,Address,UniqueId,ErrorMessage);
    if (ErrorMessage.IsEmpty() && !GetGameInstance()->GetSubsystem<UTownSessionSubsystem>()->MayEnter(Options)) ErrorMessage=TEXT("Not welcome");
}

FString ATownGameMode::InitNewPlayer(APlayerController* NewPlayer,const FUniqueNetIdRepl& UniqueId,const FString& Options,const FString& Portal)
{
    GetGameInstance()->GetSubsystem<UTownSessionSubsystem>()->Remember(*NewPlayer,Options);
    return Super::InitNewPlayer(NewPlayer,UniqueId,Options,Portal);
}

void ATownGameMode::PostLogin(APlayerController* NewPlayer)
{
    if (NewPlayer->PlayerState)
    {
        // Until there is a way to choose a name. Whatever a computer sends along is not used.
        FString Name=TEXT("방장");
        TSet<FString> Used;
        for (const APlayerState* Other : GameState->PlayerArray)
            if (Other && Other!=NewPlayer->PlayerState) Used.Add(Other->GetPlayerName());
        for (int32 Number=1;!NewPlayer->IsLocalController() && (Number==1 || Used.Contains(Name));++Number)
            Name=FString::Printf(TEXT("손님 %d"),Number);
        Super::ChangeName(NewPlayer,Name,false);
    }
    Super::PostLogin(NewPlayer);
}

void ATownGameMode::ChangeName(AController* Player,const FString& Name,bool bNameChange)
{
    // The names above are the only ones.
}

APawn* ATownGameMode::SpawnDefaultPawnFor_Implementation(AController* NewPlayer,AActor* StartSpot)
{
    if (!StartSpot || !NewPlayer || NewPlayer->IsLocalController())
        return Super::SpawnDefaultPawnFor_Implementation(NewPlayer,StartSpot);
    // Guests arrive one after another at the same spot.
    const FVector Place=GetWorld()->GetSubsystem<UTownVisitSubsystem>()->Doorstep(StartSpot->GetActorLocation());
    return SpawnDefaultPawnAtTransform(NewPlayer,FTransform(FRotator(0,StartSpot->GetActorRotation().Yaw,0),Place));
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
