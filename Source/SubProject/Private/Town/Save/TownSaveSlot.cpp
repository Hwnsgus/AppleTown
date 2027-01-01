#include "Town/Save/TownSaveSlot.h"
#include "Kismet/GameplayStatics.h"
#include "Town/Save/TownOrchardSave.h"

bool FTownSaveSlot::Exists() const
{
    return !Name.IsEmpty() && UGameplayStatics::DoesSaveGameExist(Name,0);
}

UTownOrchardSave* FTownSaveSlot::Read() const
{
    return Cast<UTownOrchardSave>(UGameplayStatics::LoadGameFromSlot(Name,0));
}

bool FTownSaveSlot::Write(UTownOrchardSave* Data) const
{
    return !Name.IsEmpty() && UGameplayStatics::SaveGameToSlot(Data,Name,0);
}

bool FTownSaveSlot::Preserve(int32 Number) const
{
    TArray<uint8> Original,Copy;
    if (!UGameplayStatics::LoadDataFromSlot(Original,Name,0)) return false;
    for (int32 Try=1;Try<100;++Try)
    {
        FString Target=FString::Printf(TEXT("%s_v%d"),*Name,Number);
        if (Try>1) Target+=FString::Printf(TEXT("_%d"),Try);
        if (UGameplayStatics::DoesSaveGameExist(Target,0))
        {
            // The same file was already copied, for example when the game closed right after.
            if (UGameplayStatics::LoadDataFromSlot(Copy,Target,0) && Copy==Original) return true;
            continue;
        }
        return UGameplayStatics::SaveDataToSlot(Original,Target,0) &&
            UGameplayStatics::LoadDataFromSlot(Copy,Target,0) && Copy==Original;
    }
    return false;
}
