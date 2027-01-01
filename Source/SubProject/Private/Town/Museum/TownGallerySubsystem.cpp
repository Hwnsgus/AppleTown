#include "Town/Museum/TownGallerySubsystem.h"
#include "Algo/Find.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/Level.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "Misc/PackageName.h"
#include "Object/Building/TownDoor.h"
#include "Town/Environment/TownGrid.h"
#include "Town/Housing/TownRoomCamera.h"
#include "Town/Housing/TownRoomSubsystem.h"

namespace
{
enum class ERoomView { Follow, Fixed };
struct FGalleryRoom
{
    FName Address;
    const TCHAR* Mesh;
    ERoomView View;
};
const FGalleryRoom GalleryRooms[]={
    {TEXT("MuseumFruit"),  TEXT("SM_GalleryFruit"),  ERoomView::Follow},
    {TEXT("MuseumFish"),   TEXT("SM_GalleryFish"),   ERoomView::Follow},
    {TEXT("MuseumFossil"), TEXT("SM_GalleryFossil"), ERoomView::Follow},
    {TEXT("Museum"),       TEXT("SM_GalleryHub"),    ERoomView::Fixed},
    {TEXT("Boutique"),     TEXT("SM_GalleryBoutique"), ERoomView::Fixed},
    {TEXT("Office"),       TEXT("SM_GalleryOffice"), ERoomView::Fixed},
    {TEXT("Business"),     TEXT("SM_GalleryHall"),   ERoomView::Fixed},
};
}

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
    const auto* Room=Algo::FindBy(GalleryRooms,Address,&FGalleryRoom::Address);
    if (!Room || !Grid) return;
    ATownRoomCamera* Lens=nullptr;
    ATownDoor* Exit=nullptr;
    for (AActor* Actor : Grid->GetLevel()->Actors)
    {
        if (!IsValid(Actor)) continue;
        if (Actor->ActorHasTag(TEXT("Gallery"))) return;
        if (auto* Found=Cast<ATownRoomCamera>(Actor)) Lens=Found;
        if (auto* Door=Cast<ATownDoor>(Actor); Door && Door->bExit && !Door->bPassage) Exit=Door;
    }
    // An optional shell must never leave a new camera looking past the original room.
    const FString Package=FString::Printf(TEXT("/Game/SubProject/Object/Building/Interiors/%s"),Room->Mesh);
    if (!Lens || !FPackageName::DoesPackageExist(Package)) return;
    auto* Mesh=LoadObject<UStaticMesh>(nullptr,*(Package+TEXT(".")+Room->Mesh));
    if (!Mesh) return;
    FActorSpawnParameters Params;
    Params.OverrideLevel=Grid->GetLevel();
    Params.ObjectFlags|=RF_Transient;
    auto* Walls=GetWorld()->SpawnActor<AStaticMeshActor>(Grid->GetActorLocation(),FRotator(0,180,0),Params);
    if (!Walls) return;
    Walls->Tags.Add(TEXT("Gallery"));
    auto* Model=Walls->GetStaticMeshComponent();
    Model->SetMobility(EComponentMobility::Movable);
    Model->SetStaticMesh(Mesh);
    // Setting only the collision type is undone: a static mesh actor takes it from its mesh again.
    Model->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
    // The room is lit from above and by the sun. Walls this tall would put half of the exhibits in the dark.
    Model->SetCastShadow(false);
    if (Room->View==ERoomView::Fixed)
    {
        // The new mat replaces only the old steps and chevron. The door point remains usable.
        if (Exit) Exit->Model->SetHiddenInGame(true);
        Lens->FrameRoom(Grid->GetActorLocation());
    }
    else Lens->Exhibit(Grid->GetActorLocation());
}
