#pragma once

#include "Subsystems/WorldSubsystem.h"
#include "TownGallerySubsystem.generated.h"

// Turns a museum wing into a place to look at things: tall walls and a foyer around the room, and a low view along it.
// Everything is added to the streamed room while the screen is dark, so the edited levels stay as they are.
UCLASS()
class SUBPROJECT_API UTownGallerySubsystem : public UWorldSubsystem
{
    GENERATED_BODY()
public:
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    virtual void Deinitialize() override;

private:
    void Dress(FName Address);
};
