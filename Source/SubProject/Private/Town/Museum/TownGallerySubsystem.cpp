#include "Town/Museum/TownGallerySubsystem.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Level.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "Town/Environment/TownGrid.h"
#include "Town/Housing/TownRoomCamera.h"
#include "Town/Housing/TownRoomSubsystem.h"

void UTownGallerySubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
    Collection.InitializeDependency<UTownRoomSubsystem>()->OnEntered.AddUObject(this,&ThisClass::Dress);
}

void UTownGallerySubsystem::Deinitialize()
{
    if (auto* Rooms=GetWorld()->GetSubsystem<UTownRoomSubsystem>()) Rooms->OnEntered.RemoveAll(this);
    Super::Deinitialize();
}

void UTownGallerySubsystem::Dress(FName Address)
{
    const auto* Rooms=GetWorld()->GetSubsystem<UTownRoomSubsystem>();
    const auto* Grid=Rooms->CurrentGrid();
    FString Hall=Address.ToString();
    if (!Rooms->IsWing(Address) || !Grid || !Hall.RemoveFromStart(TEXT("Museum"))) return;
    // Without its walls the room keeps the view it was made with.
    auto* Mesh=LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/SubProject/Object/Building/Interiors/SM_Gallery%s.SM_Gallery%s"),*Hall,*Hall));
    ATownRoomCamera* Lens=nullptr;
    for (AActor* Actor : Grid->GetLevel()->Actors)
    {
        if (!IsValid(Actor)) continue;
        if (Actor->ActorHasTag(TEXT("Gallery"))) return;
        if (auto* Found=Cast<ATownRoomCamera>(Actor)) Lens=Found;
    }
    if (!Mesh || !Lens) return;
    FActorSpawnParameters Params;
    Params.OverrideLevel=Grid->GetLevel();
    Params.ObjectFlags|=RF_Transient;
    auto* Walls=GetWorld()->SpawnActor<AStaticMeshActor>(Grid->GetActorLocation(),FRotator(0,180,0),Params);
    if (!Walls) return;
    Walls->Tags.Add(TEXT("Gallery"));
    auto* Model=Walls->GetStaticMeshComponent();
    Model->SetMobility(EComponentMobility::Movable);
    Model->SetStaticMesh(Mesh);
    Model->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    // The room is lit from above and by the sun. Walls this tall would put half of the exhibits in the dark.
    Model->SetCastShadow(false);
    Lens->Exhibit(Grid->GetActorLocation());
}
