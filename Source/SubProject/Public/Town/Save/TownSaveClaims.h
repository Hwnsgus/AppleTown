#pragma once

#include "Subsystems/GameInstanceSubsystem.h"
#include "TownSaveClaims.generated.h"

// Two windows on one computer never write the same save file. Each keeps its own name until it closes.
UCLASS()
class SUBPROJECT_API UTownSaveClaims : public UGameInstanceSubsystem
{
    GENERATED_BODY()
public:
    // The file itself, or "<slot>_2" and so on while another window has it. Empty when none is free.
    FString Claim(const FString& Slot);
    virtual void Deinitialize() override;
private:
    TMap<FString,FString> Names;
    TArray<TPair<FString,TSharedPtr<FSystemWideCriticalSection>>> Locks;
};
