#include "Town/Decoration/TownPathLayer.h"
#include "Engine/StaticMesh.h"

ATownPathLayer::ATownPathLayer()
{
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Surface")));
}

void ATownPathLayer::Display(FIntPoint Cell,UStaticMesh* Mesh,const FTransform& Pose)
{
    if (auto* Old=Tiles.Find(Cell))
    {
        if (Mesh && Old->Batch->GetStaticMesh()==Mesh)
        {
            Old->Batch->UpdateInstanceTransformById(Old->Id,Pose,true,true);
            return;
        }
        Old->Batch->RemoveInstanceById(Old->Id);
        Tiles.Remove(Cell);
    }
    if (!Mesh) return;
    auto& Batch=Batches.FindOrAdd(Mesh);
    if (!Batch)
    {
        Batch=NewObject<UInstancedStaticMeshComponent>(this);
        Batch->SetupAttachment(GetRootComponent());
        Batch->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Batch->SetGenerateOverlapEvents(false);
        Batch->SetCanEverAffectNavigation(false);
        Batch->SetCastShadow(false);
        Batch->SetStaticMesh(Mesh);
        Batch->SetRemoveSwap();
        Batch->RegisterComponent();
    }
    Tiles.Add(Cell,FTile{Batch.Get(),Batch->AddInstanceById(Pose,true)});
}

void ATownPathLayer::Clear()
{
    Tiles.Reset();
    for (auto& Entry : Batches) Entry.Value->ClearInstances();
}
