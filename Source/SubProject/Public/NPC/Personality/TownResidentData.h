#pragma once

#include "Engine/DataAsset.h"
#include "TownResidentData.generated.h"

class UTownLook;

// The template shared by every design. It selects a daily routine, a walking pace and a manner of speaking.
UENUM(BlueprintType)
enum class ETownPersonality : uint8
{
    Any, Lazy, Diligent, Chatty, Grumpy, Shy
};

// One neighbour. A new face needs one of these assets, a character in the map and a home address.
UCLASS(BlueprintType)
class SUBPROJECT_API UTownResidentData : public UDataAsset
{
    GENERATED_BODY()
public:
    // Written to saves. Never rename it after release.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Resident")
    FName Id;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Resident")
    FText DisplayName;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Resident")
    ETownPersonality Personality = ETownPersonality::Lazy;

    // Address of this resident's front door.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Resident")
    FName Address;

    // Optional. Unset keeps the look chosen on the placed character.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Resident")
    TSoftObjectPtr<UTownLook> Look;
};
