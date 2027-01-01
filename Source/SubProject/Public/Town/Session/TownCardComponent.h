#pragma once

#include "Components/ActorComponent.h"
#include "TownCardComponent.generated.h"

// How one person wants to be seen by others. Whatever else belongs to that, their look for example, travels the same way:
// kept with the person, shown to the host on arrival and after every change, and checked there.
USTRUCT()
struct SUBPROJECT_API FTownCard
{
    GENERATED_BODY()
    UPROPERTY()
    FString Name;
};

// The card of one player. It only keeps and carries it. UTownNameSubsystem reads it on both sides.
UCLASS()
class SUBPROJECT_API UTownCardComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    UTownCardComponent();
    // As the player has written it. Empty on the host's copy of a guest.
    const FTownCard& Get() const { return Card; }
    void Write(const FTownCard& Next) { Card=Next; }

    UFUNCTION(Server,Reliable)
    void ServerShow(const FTownCard& Shown);

private:
    FTownCard Card;
};
