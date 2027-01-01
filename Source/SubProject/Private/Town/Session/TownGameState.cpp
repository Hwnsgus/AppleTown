#include "Town/Session/TownGameState.h"
#include "Net/UnrealNetwork.h"

void ATownGameState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(ATownGameState,News);
    DOREPLIFETIME(ATownGameState,Field);
    DOREPLIFETIME(ATownGameState,Homes);
    DOREPLIFETIME(ATownGameState,Doors);
    DOREPLIFETIME(ATownGameState,Rest);
    DOREPLIFETIME(ATownGameState,Stall);
    DOREPLIFETIME(ATownGameState,Cafe);
    DOREPLIFETIME(ATownGameState,Store);
}
