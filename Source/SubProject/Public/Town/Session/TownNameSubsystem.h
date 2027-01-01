#pragma once

#include "Subsystems/WorldSubsystem.h"
#include "Town/Session/TownCardComponent.h"
#include "TownNameSubsystem.generated.h"

class AController;
class APlayerController;
class APlayerState;
class ATownCharacterBase;

// What everybody on the island is called. Each player chooses a name for the game, the host checks it and tells it to all.
// The names of accounts and computers are never used. It also receives the cards of guests, and passes on the look written there.
UCLASS()
class SUBPROJECT_API UTownNameSubsystem : public UWorldSubsystem
{
    GENERATED_BODY()
public:
    static constexpr int32 Limit = 10;
    // Without line breaks, invisible characters and spaces at the ends, and never too long. Empty when nothing is left.
    static FString Clean(const FString& Typed);

    // What the player on this computer has chosen. Empty until they have been asked.
    static FString Chosen(const ATownCharacterBase* Player);
    // From the save, already on the way to somebody else's island.
    void Restore(ATownCharacterBase& Player,const FString& Saved);
    bool Choose(ATownCharacterBase& Player,const FString& Typed);
    // A guest has arrived and shows their card.
    void Introduce(ATownCharacterBase& Player) const;

    // The name everybody sees.
    static FString NameOf(const ATownCharacterBase* User);

    // On the host's computer. A guest has a number until their card arrives.
    void Welcome(APlayerController& Player);
    void Farewell(const AController& Player);
    void OnShown(ATownCharacterBase& User,const FTownCard& Card);
    // A message for everybody except the one it is about.
    void TellOthers(const ATownCharacterBase* About,const FText& Message) const;

private:
    // Those whose arrival has been announced.
    TSet<TWeakObjectPtr<const APlayerState>> Known;
    struct FShown
    {
        FTownCard Wish;
        double Next = 0;
        bool bDue = false;
    };
    TMap<TWeakObjectPtr<ATownCharacterBase>,FShown> Shown;
    void Take(ATownCharacterBase& User);
    void Accept(APlayerState& State,const FString& Wish,bool bHost) const;
    void Announce(const APlayerState* State);
};
