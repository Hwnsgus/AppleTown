#pragma once

#include "Subsystems/WorldSubsystem.h"
#include "TownFurnitureDiscoverySubsystem.generated.h"

class ATownCharacterBase;
class UTownFurnitureBookComponent;

// Binds each player's own bag to their book, including non-persistent room previews.
UCLASS()
class SUBPROJECT_API UTownFurnitureDiscoverySubsystem : public UWorldSubsystem
{
    GENERATED_BODY()
public:
    void Register(ATownCharacterBase* Player);
    void Unregister(ATownCharacterBase* Player);
private:
    void Received(FName Item,TWeakObjectPtr<UTownFurnitureBookComponent> Book);
};
