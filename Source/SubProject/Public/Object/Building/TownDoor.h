#pragma once

#include "Object/TownScenery.h"
#include "TownDoor.generated.h"

// Exterior doors identify an address and an editable level. Inside, the door points back outside.
UCLASS()
class SUBPROJECT_API ATownDoor : public ATownScenery
{
    GENERATED_BODY()
public:
    ATownDoor();

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Door")
    TObjectPtr<class UTownInteractionPoint> Point;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Door")
    FName Address;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Door")
    TSoftObjectPtr<UWorld> Interior;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Door")
    bool bExit = false;

    UFUNCTION(BlueprintPure, Category="Door")
    FVector Landing() const;
};
