#include "Object/Collectible/TownFireworks.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"

ATownFireworks::ATownFireworks()
{
    Sparks=CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Sparks"));
    SetRootComponent(Sparks);
    Sparks->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Sparks->SetCastShadow(false);
}

void ATownFireworks::AddBurst(FVector Center)
{
    if (Bursts.IsEmpty())
    {
        Sparks->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Game/SubProject/Object/Collectible/SM_Ember.SM_Ember")));
        Sparks->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/SubProject/Core/Art/M_Firework.M_Firework")));
    }
    Bursts.Add(Center);
    for (int32 I=0;I<24;++I)
    {
        const FTransform Pose(FQuat::Identity,Center,FVector::ZeroVector);
        Poses.Add(Pose);
        Sparks->AddInstance(Pose);
    }
}

void ATownFireworks::Animate(double Time)
{
    for (int32 I=0;I<Bursts.Num();++I)
    {
        const float T=FMath::Fmod(Time+I*2.31,4.);
        for (int32 K=0;K<24;++K)
        {
            const float Angle=K*PI/12.f;
            const FVector Direction(.36f*FMath::Sin(3*Angle),FMath::Cos(Angle),FMath::Sin(Angle));
            const float U=FMath::Clamp(T-.75f,0.f,1.5f);
            const FVector Offset=Direction*(U*(K%2 ? 146 : 205))+FVector(0,0,FMath::Min(.75f,T)*420-86*U*U);
            const float Size=T<.75f ? (K==0 ? 1.35f : 0.f) : 2.1f*(1-U/1.5f);
            Poses[I*24+K]=FTransform(Direction.Rotation(),Bursts[I]+Offset,FVector(Size,Size*.58f,Size*.58f));
        }
    }
    if (!Poses.IsEmpty()) Sparks->BatchUpdateInstancesTransforms(0,Poses,false,true,true);
}
