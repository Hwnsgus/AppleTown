#include "Town/Museum/TownExhibit.h"
#include "Components/StaticMeshComponent.h"
#include "Core/Interaction/TownInteractionPoint.h"
#include "Core/Inventory/TownItems.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInterface.h"
#include "Town/Museum/TownMuseumSubsystem.h"

#define LOCTEXT_NAMESPACE "TownMuseum"

ATownExhibit::ATownExhibit()
{
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Stand")));
    Model=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Model"));
    Model->SetupAttachment(GetRootComponent());
    Model->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Point=CreateDefaultSubobject<UTownInteractionPoint>(TEXT("Point"));
    Point->SetupAttachment(GetRootComponent());
    Point->SetRelativeLocation(FVector(0,0,15));
    Point->Action=ETownAction::Look;
    Point->ReachLimit=150.f;
    Point->Prompt=LOCTEXT("Look","구경하기");
}

void ATownExhibit::BeginPlay()
{
    Super::BeginPlay();
    GetWorld()->GetSubsystem<UTownMuseumSubsystem>()->Join(this);
}

void ATownExhibit::EndPlay(const EEndPlayReason::Type Reason)
{
    if (auto* Museum=UWorld::GetSubsystem<UTownMuseumSubsystem>(GetWorld())) Museum->Leave(this);
    Super::EndPlay(Reason);
}

void ATownExhibit::Show(bool bDonated)
{
    const auto* Spec=TownItems::Find(Item);
    Model->SetVisibility(bDonated && Spec);
    if (!bDonated || !Spec)
    {
        Point->DisplayName=LOCTEXT("Empty","빈 전시대");
        Point->Dialogue=LOCTEXT("EmptyHint","아직 주인을 기다리는 자리예요. 무엇이 놓이게 될까요?");
        return;
    }
    Point->DisplayName=Spec->Name;
    Point->Dialogue=Spec->Description;
    const FString Name=TEXT("SM_")+Spec->Art.ToString();
    auto* Mesh=LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/SubProject/Object/Collectible/%s.%s"),*Name,*Name));
    Model->SetStaticMesh(Mesh);
    if (!Mesh) return;
    const auto Bounds=Mesh->GetBounds();
    const float Scale=HalfSize/FMath::Max(1.f,float(Bounds.BoxExtent.GetMax()));
    Model->SetRelativeScale3D(FVector(Scale));
    Model->SetRelativeLocation(FVector(0,0,-(Bounds.Origin.Z-Bounds.BoxExtent.Z)*Scale));
    if (auto* Finish=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/SubProject/Core/Art/M_Interior.M_Interior"))) Model->SetMaterial(0,Finish);
}
#undef LOCTEXT_NAMESPACE
