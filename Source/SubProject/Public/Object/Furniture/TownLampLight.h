#pragma once

#include "Components/PointLightComponent.h"
#include "TownLampLight.generated.h"

// The glow of one lamp. The daylight subsystem decides when it shines.
UCLASS()
class SUBPROJECT_API UTownLampLight : public UPointLightComponent
{
    GENERATED_BODY()
public:
    UTownLampLight();
protected:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
};
