#include "Town/Museum/TownExhibit.h"
#include "Components/StaticMeshComponent.h"
#include "Core/Art/TownIndoorFinish.h"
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

void ATownExhibit::Show(bool bOpen)
{
    const auto* Spec=TownItems::Find(Item);
    bOpen=bOpen && (Spec || !Section.IsNone());
    Model->SetVisibility(bOpen);
    if (!bOpen)
    {
        Point->DisplayName=Section.IsNone() ? LOCTEXT("Empty","빈 전시대") : LOCTEXT("EmptyBase","커다란 받침");
        Point->Dialogue=!Section.IsNone() ? LOCTEXT("BaseHint","이 방의 수집품을 모두 모으면 아주 큰 것이 놓일 거예요.") :
            Item.IsNone() ? LOCTEXT("FreeHint","다음에 발견될 수집품을 위해 비워 둔 자리예요.") :
            LOCTEXT("EmptyHint","아직 주인을 기다리는 자리예요. 무엇이 놓이게 될까요?");
        return;
    }
    Point->DisplayName=Spec ? Spec->Name : Title;
    Point->Dialogue=Spec ? Spec->Description : Story;
    UStaticMesh* Mesh=Display;
    if (!Mesh && Spec)
    {
        const FString Name=TEXT("SM_")+Spec->Art.ToString();
        Mesh=LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/SubProject/Object/Collectible/%s.%s"),*Name,*Name));
    }
    Model->EmptyOverrideMaterials();
    Model->SetStaticMesh(Mesh);
    if (!Mesh) return;
    if (!Display)
    {
        // Seen from above, an upright fish would only show its back.
        const FRotator Lean(Item.ToString().StartsWith(TEXT("Fish.")) ? 45 : 0,0,0);
        const float Scale=HalfSize/FMath::Max(1.f,float(Mesh->GetBounds().BoxExtent.GetMax()));
        const auto Bounds=Mesh->GetBounds().TransformBy(FTransform(Lean));
        Model->SetRelativeRotation(Lean);
        Model->SetRelativeScale3D(FVector(Scale));
        Model->SetRelativeLocation(FVector(0,0,-(Bounds.Origin.Z-Bounds.BoxExtent.Z)*Scale));
    }
    auto* Finish=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/SubProject/Core/Art/M_Interior.M_Interior"));
    TownIndoorFinish::Apply(*Model,Mesh,Finish);
}
#undef LOCTEXT_NAMESPACE
