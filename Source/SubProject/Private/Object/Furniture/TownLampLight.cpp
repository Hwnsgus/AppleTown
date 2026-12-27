#include "Object/Furniture/TownLampLight.h"
#include "Engine/World.h"
#include "Town/Environment/TownDaylightSubsystem.h"

UTownLampLight::UTownLampLight()
{
    IntensityUnits=ELightUnits::Candelas;
    Intensity=95.f;
    LightColor=FColor(255,196,118);
    AttenuationRadius=620.f;
    SourceRadius=18.f;
    CastShadows=false;
    SetVisibleFlag(false);
}

void UTownLampLight::BeginPlay()
{
    Super::BeginPlay();
    if (auto* Daylight=UWorld::GetSubsystem<UTownDaylightSubsystem>(GetWorld())) Daylight->AddLamp(this);
}

void UTownLampLight::EndPlay(const EEndPlayReason::Type Reason)
{
    if (auto* Daylight=UWorld::GetSubsystem<UTownDaylightSubsystem>(GetWorld())) Daylight->RemoveLamp(this);
    Super::EndPlay(Reason);
}
