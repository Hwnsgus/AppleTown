#pragma once

#include "Core/Character/TownCharacterBase.h"
#include "TownNPCCharacter.generated.h"

UCLASS(Blueprintable)
class SUBPROJECT_API ATownNPCCharacter : public ATownCharacterBase
{
    GENERATED_BODY()

public:
    ATownNPCCharacter();

    // Unset characters keep the greeting on their TalkPoint and never leave their spot.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Resident")
    TObjectPtr<class UTownResidentData> Resident;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Resident")
    TObjectPtr<class UTownRoutineComponent> Routine;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Interaction")
    TObjectPtr<class UTownInteractionPoint> TalkPoint;

protected:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
};
