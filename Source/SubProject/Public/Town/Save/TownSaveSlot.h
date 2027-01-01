#pragma once

#include "CoreMinimal.h"

class UTownOrchardSave;

// One save file on disk. Knows nothing about the village in it.
struct SUBPROJECT_API FTownSaveSlot
{
    void Open(const FString& Slot) { Name=Slot; }
    const FString& GetName() const { return Name; }

    bool Exists() const;
    // Null when the file is not a save of this game.
    UTownOrchardSave* Read() const;
    bool Write(UTownOrchardSave* Data) const;
    // Copies the file as it is to "<name>_v<number>" before a newer version replaces it. Never replaces another copy.
    bool Preserve(int32 Number) const;

private:
    FString Name;
};
