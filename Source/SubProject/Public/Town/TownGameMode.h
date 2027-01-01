#pragma once

#include "GameFramework/GameModeBase.h"
#include "TownGameMode.generated.h"

UCLASS()
class SUBPROJECT_API ATownGameMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    ATownGameMode();
    virtual void InitGame(const FString& MapName,const FString& Options,FString& ErrorMessage) override;
    virtual void PreLogin(const FString& Options,const FString& Address,const FUniqueNetIdRepl& UniqueId,FString& ErrorMessage) override;
    virtual FString InitNewPlayer(APlayerController* NewPlayer,const FUniqueNetIdRepl& UniqueId,const FString& Options,const FString& Portal=TEXT("")) override;
    virtual void StartPlay() override;
    virtual void PostLogin(APlayerController* NewPlayer) override;
    virtual void Logout(AController* Exiting) override;
    virtual void ChangeName(AController* Player,const FString& Name,bool bNameChange) override;
    virtual APawn* SpawnDefaultPawnFor_Implementation(AController* NewPlayer,AActor* StartSpot) override;
};
