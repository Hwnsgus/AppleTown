#include "Object/Landscape/TownRiver.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/Interaction/TownInteractionPoint.h"
#include "Engine/StaticMesh.h"
#include "Town/Environment/TownGrid.h"
#include "Town/Environment/TownIslandPlan.h"

namespace TownRiver
{
constexpr double HalfWidth=165, DeckHeight=12;
}

ATownRiver::ATownRiver()
{
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Spring")));
}

void ATownRiver::Flow(const ATownGrid& Grid,const FTownRiverCourse& Course)
{
    using C=FTownRiverCourse;
    const double Cell=Grid.TileCm;
    // Cell corners in world space, from cells along the flow and across it.
    const auto At=[&](double Along,double Across)
    {
        const FVector2D Corner=Course.bEastward ? FVector2D(Course.Start+Along,Across) : FVector2D(Across,Course.Start+Along);
        return Grid.GetActorTransform().TransformPosition(
            FVector(Grid.Dimensions.Y*.5-Corner.Y,Corner.X-Grid.Dimensions.X*.5,0)*Cell);
    };
    const FVector Down=(At(1,0)-At(0,0)).GetSafeNormal(),Aside=(At(0,1)-At(0,0)).GetSafeNormal();
    const FRotator Turn=Down.Rotation();
    // The pieces drift to their own right. Mirror them for the other side.
    const double Right=FVector::DotProduct(Turn.RotateVector(FVector::RightVector),Aside);
    const int32 Reaches=Course.Line.Num()-1;
    for (int32 I=0;I<Reaches;++I)
    {
        const int32 Shift=Course.Line[I+1]-Course.Line[I];
        Show(*FString::Printf(TEXT("RiverReach%d"),FMath::Abs(Shift)),
            FTransform(Turn,At(I*C::Reach,Course.Line[I]),FVector(1,Shift*Right<0 ? -1 : 1,1)));
        const bool bBridge=Course.Bridges.Contains(I);
        const auto Wall=[&](double From,double To)
        {
            double Slope;
            const double A=I*C::Reach+From,B=I*C::Reach+To;
            const FVector Head=At(A,Course.Middle(A,Slope)),Tail=At(B,Course.Middle(B,Slope));
            // The pieces of a bend overlap so their corners leave no gap.
            Block((Head+Tail)*.5+FVector(0,0,100),(Tail-Head).Rotation(),
                FVector((Tail-Head).Size()*.5+(Shift ? 14 : 0),TownRiver::HalfWidth,100),false);
        };
        if (bBridge)
        {
            Wall(0,C::BridgeFrom);
            Wall(C::BridgeTo,C::Reach);
            const FVector Middle=At(I*C::Reach+(C::BridgeFrom+C::BridgeTo)*.5,Course.Line[I]);
            Show(TEXT("Bridge"),FTransform(Turn,Middle));
            Block(Middle+FVector(0,0,TownRiver::DeckHeight*.5),Turn,
                FVector((C::BridgeTo-C::BridgeFrom)*.5*Cell,238,TownRiver::DeckHeight*.5),true);
        }
        else for (int32 Part=0;Part<4;++Part) Wall(Part*2,Part*2+2);
        for (const double Along : {1.3,4.,6.7})
        {
            if (bBridge && Along==4.) continue;
            double Slope;
            AddSpot(At(I*C::Reach+Along,Course.Middle(I*C::Reach+Along,Slope)));
        }
    }
    Show(TEXT("RiverMouth"),FTransform((-Down).Rotation(),At(0,Course.Line[0])));
    Show(TEXT("RiverMouth"),FTransform(Turn,At(Reaches*C::Reach,Course.Line.Last())));
}

void ATownRiver::Show(const TCHAR* Piece,const FTransform& Place)
{
    auto* Mesh=LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/SubProject/Object/Landscape/SM_%s.SM_%s"),Piece,Piece));
    if (!ensureMsgf(Mesh,TEXT("Missing river piece %s"),Piece)) return;
    auto* Part=NewObject<UStaticMeshComponent>(this);
    Part->SetMobility(EComponentMobility::Static);
    Part->SetStaticMesh(Mesh);
    Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    // The horizon bends the vertices away from these bounds.
    Part->SetBoundsScale(1.55f);
    Part->SetWorldTransform(Place);
    Part->RegisterComponent();
    AddInstanceComponent(Part);
}

void ATownRiver::Block(const FVector& Middle,const FRotator& Turn,const FVector& Half,bool bWalkable)
{
    auto* Box=NewObject<UBoxComponent>(this);
    Box->SetMobility(EComponentMobility::Static);
    Box->InitBoxExtent(Half);
    Box->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    Box->SetCollisionResponseToAllChannels(ECR_Ignore);
    Box->SetCollisionResponseToChannel(ECC_Pawn,ECR_Block);
    // Dropped things come to rest on the deck.
    if (bWalkable) Box->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
    Box->SetWorldLocationAndRotation(Middle,Turn);
    Box->RegisterComponent();
    AddInstanceComponent(Box);
}

void ATownRiver::AddSpot(const FVector& Place)
{
    auto* Spot=NewObject<UTownInteractionPoint>(this);
    Spot->Action=ETownAction::Fish;
    Spot->Radius=170;
    Spot->DisplayName=NSLOCTEXT("Town","River","강");
    Spot->Prompt=NSLOCTEXT("Town","PrepareRiver","강낚시 준비");
    Spot->SetWorldLocation(Place+FVector(0,0,60));
    Spot->RegisterComponent();
    AddInstanceComponent(Spot);
}
