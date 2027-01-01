#include "Town/Environment/TownDaylightSubsystem.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkyLightComponent.h"
#include "Core/Time/TownClockSubsystem.h"
#include "Engine/DirectionalLight.h"
#include "Engine/PostProcessVolume.h"
#include "Engine/SkyLight.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "TimerManager.h"
#include "Town/Environment/TownGrid.h"
#include "Town/Housing/TownRoomSubsystem.h"

namespace
{
struct FSkyKey
{
    float Hour;
    float Pitch;
    float Yaw;
    float Sun;
    FLinearColor SunTint;
    float Fill;
    FLinearColor FillTint;
    FLinearColor Grade;
};

// Multipliers over the light authored in the map, so 10:00 to 15:00 keeps the original look.
// The painted sky is unlit. Only the grade can carry it into the night.
const FSkyKey Keys[]={
    { 0.f,-52.f, 31.f,.42f,{.46f,.62f,1.f},.62f,{.62f,.74f,1.f},{.40f,.50f,.80f}},
    { 4.5f,-52.f,31.f,.42f,{.46f,.62f,1.f},.62f,{.62f,.74f,1.f},{.40f,.50f,.80f}},
    { 6.f,-22.f, 58.f,.80f,{1.f,.74f,.60f},.80f,{.90f,.86f,1.f},{.92f,.80f,.82f}},
    { 8.f,-38.f, 45.f,.96f,{1.f,.92f,.82f},.95f,{1.f,1.f,1.f},{1.f,.96f,.92f}},
    {10.f,-53.f, 31.f,1.f,{1.f,1.f,1.f},1.f,{1.f,1.f,1.f},{1.f,1.f,1.f}},
    {15.f,-53.f, 31.f,1.f,{1.f,1.f,1.f},1.f,{1.f,1.f,1.f},{1.f,1.f,1.f}},
    {17.5f,-32.f, 2.f,1.f,{1.f,.80f,.56f},.90f,{1.f,.88f,.86f},{1.04f,.88f,.74f}},
    {19.f,-22.f,-14.f,.74f,{1.f,.58f,.40f},.80f,{.92f,.74f,.92f},{.96f,.70f,.66f}},
    {20.5f,-34.f, 8.f,.44f,{.66f,.60f,1.f},.70f,{.72f,.70f,1.f},{.62f,.56f,.80f}},
    {22.f,-52.f, 31.f,.42f,{.46f,.62f,1.f},.62f,{.62f,.74f,1.f},{.44f,.52f,.82f}},
    {24.f,-52.f, 31.f,.42f,{.46f,.62f,1.f},.62f,{.62f,.74f,1.f},{.40f,.50f,.80f}}};

FSkyKey Sample(float Hour)
{
    int32 Next=1;
    while (Next<UE_ARRAY_COUNT(Keys)-1 && Keys[Next].Hour<=Hour) ++Next;
    const auto& A=Keys[Next-1];
    const auto& B=Keys[Next];
    const float T=FMath::SmoothStep(0.f,1.f,FMath::Clamp((Hour-A.Hour)/(B.Hour-A.Hour),0.f,1.f));
    return {Hour,FMath::Lerp(A.Pitch,B.Pitch,T),FMath::Lerp(A.Yaw,B.Yaw,T),FMath::Lerp(A.Sun,B.Sun,T),
        FMath::Lerp(A.SunTint,B.SunTint,T),FMath::Lerp(A.Fill,B.Fill,T),FMath::Lerp(A.FillTint,B.FillTint,T),
        FMath::Lerp(A.Grade,B.Grade,T)};
}
}

void UTownDaylightSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
    Collection.InitializeDependency<UTownClockSubsystem>();
    Collection.InitializeDependency<UTownRoomSubsystem>();
}

void UTownDaylightSubsystem::OnWorldBeginPlay(UWorld& World)
{
    Super::OnWorldBeginPlay(World);
    // Subsystems begin in no fixed order. Wait until the island grid and its lights are registered.
    World.GetTimerManager().SetTimerForNextTick(this,&ThisClass::Prepare);
}

void UTownDaylightSubsystem::Prepare()
{
    UWorld& World=*GetWorld();
    auto* Rooms=World.GetSubsystem<UTownRoomSubsystem>();
    // Room previews and the prototype map keep their fixed light.
    if (!Rooms->CurrentGrid() || !Rooms->CurrentAddress().IsNone()) return;
    for (TActorIterator<ADirectionalLight> It(&World);It;++It)
    {
        auto* Light=Cast<UDirectionalLightComponent>(It->GetLightComponent());
        if (!Light) continue;
        (Light->CastShadows ? Sun : Fill)=Light;
    }
    for (TActorIterator<ASkyLight> It(&World);It;++It) Sky=It->GetLightComponent();
    for (TActorIterator<APostProcessVolume> It(&World);It;++It)
        if (It->bUnbound) Grade=*It;
    if (!Sun.IsValid() || !Fill.IsValid() || !Sky.IsValid() || !Grade.IsValid())
    {
        UE_LOG(LogTemp,Warning,TEXT("The island keeps its fixed light: it needs two directional lights, a skylight and an unbound grade"));
        return;
    }
    SunRotation=Sun->GetComponentRotation();
    SunColor=Sun->GetLightColor();
    SunIntensity=Sun->Intensity;
    FillColor=Fill->GetLightColor();
    FillIntensity=Fill->Intensity;
    SkyIntensity=Sky->Intensity;
    World.GetSubsystem<UTownClockSubsystem>()->OnSkipped.AddWeakLambda(this,[this](double){ Apply(); });
    Rooms->OnEntered.AddWeakLambda(this,[this](FName){ Apply(); });
    // The address is cleared right after this event, so look again on the next frame.
    Rooms->OnVacateRoom.AddWeakLambda(this,[this]
    {
        GetWorld()->GetTimerManager().SetTimerForNextTick(this,&ThisClass::Apply);
    });
    World.GetTimerManager().SetTimer(Timer,this,&ThisClass::Apply,.5f,true,0.f);
}

void UTownDaylightSubsystem::Deinitialize()
{
    GetWorld()->GetTimerManager().ClearTimer(Timer);
    Lamps.Reset();
    Super::Deinitialize();
}

bool UTownDaylightSubsystem::AreLampsLit() const
{
    const float Hour=GetWorld()->GetSubsystem<UTownClockSubsystem>()->Hour();
    return Hour>=18.f || Hour<6.f;
}

void UTownDaylightSubsystem::AddLamp(UPointLightComponent* Lamp)
{
    Lamps.Add(Lamp);
    Lamp->SetVisibility(AreLampsLit());
}

void UTownDaylightSubsystem::RemoveLamp(UPointLightComponent* Lamp) { Lamps.Remove(Lamp); }

void UTownDaylightSubsystem::HoldNoon(bool bHold)
{
    bNoon=bHold;
    Apply();
}

void UTownDaylightSubsystem::Apply()
{
    if (!Sun.IsValid() || !Fill.IsValid() || !Sky.IsValid() || !Grade.IsValid()) return;
    auto Look=Sample(bNoon ? 12.f : GetWorld()->GetSubsystem<UTownClockSubsystem>()->Hour());
    if (!bNoon && !GetWorld()->GetSubsystem<UTownRoomSubsystem>()->CurrentAddress().IsNone())
    {
        // Houses have their own warm light. Evenings stay noticeable without making a room hard to furnish.
        const auto Day=Sample(12.f);
        constexpr float Warm=.68f;
        Look.Pitch=Day.Pitch;
        Look.Yaw=Day.Yaw;
        Look.Sun=FMath::Lerp(Look.Sun,Day.Sun,Warm);
        Look.Fill=FMath::Lerp(Look.Fill,Day.Fill,Warm);
        Look.SunTint=FMath::Lerp(Look.SunTint,FLinearColor(1.f,.95f,.86f),Warm);
        Look.FillTint=FMath::Lerp(Look.FillTint,Day.FillTint,Warm);
        Look.Grade=FMath::Lerp(Look.Grade,Day.Grade,Warm);
    }
    Sun->SetWorldRotation(FRotator(Look.Pitch,Look.Yaw,SunRotation.Roll));
    Sun->SetIntensity(SunIntensity*Look.Sun);
    Sun->SetLightColor(SunColor*Look.SunTint);
    Fill->SetIntensity(FillIntensity*Look.Fill);
    Fill->SetLightColor(FillColor*Look.FillTint);
    Sky->SetIntensity(SkyIntensity*FMath::Lerp(.7f,1.f,Look.Sun));
    auto& Settings=Grade->Settings;
    Settings.bOverride_ColorGain=true;
    Settings.ColorGain=FVector4(Look.Grade.R,Look.Grade.G,Look.Grade.B,1.);
    const bool bLit=AreLampsLit();
    for (const auto& Weak : Lamps)
        if (auto* Lamp=Weak.Get(); Lamp && Lamp->IsVisible()!=bLit) Lamp->SetVisibility(bLit);
}
