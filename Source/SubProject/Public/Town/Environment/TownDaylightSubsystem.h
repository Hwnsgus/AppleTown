#pragma once

#include "Subsystems/WorldSubsystem.h"
#include "TownDaylightSubsystem.generated.h"

class APostProcessVolume;
class UDirectionalLightComponent;
class UPointLightComponent;
class USkyLightComponent;

// Presentation of the clock: sun, fill, sky and lamps. It never changes time or any game rule.
UCLASS()
class SUBPROJECT_API UTownDaylightSubsystem : public UWorldSubsystem
{
    GENERATED_BODY()
public:
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    virtual void OnWorldBeginPlay(UWorld& World) override;
    virtual void Deinitialize() override;

    void AddLamp(UPointLightComponent* Lamp);
    void RemoveLamp(UPointLightComponent* Lamp);
    bool AreLampsLit() const;
    // While this computer shows a place of its own instead of the village. The clock goes on.
    void HoldNoon(bool bHold);

private:
    TWeakObjectPtr<UDirectionalLightComponent> Sun;
    TWeakObjectPtr<UDirectionalLightComponent> Fill;
    TWeakObjectPtr<USkyLightComponent> Sky;
    TWeakObjectPtr<APostProcessVolume> Grade;
    TSet<TWeakObjectPtr<UPointLightComponent>> Lamps;
    FRotator SunRotation;
    FLinearColor SunColor;
    FLinearColor FillColor;
    float SunIntensity = 0;
    float FillIntensity = 0;
    float SkyIntensity = 0;
    FTimerHandle Timer;
    bool bNoon = false;
    void Prepare();
    void Apply();
};
