#include "Object/Furniture/TownFurniture.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/Interaction/TownInteractionPoint.h"
#include "Core/Inventory/TownItems.h"
#include "Engine/StaticMesh.h"
#include "Object/Furniture/TownLampLight.h"

ATownFurniture::ATownFurniture()
{
    Model=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Model"));
    SetRootComponent(Model);
    Model->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Model->SetGenerateOverlapEvents(false);
    Model->SetCanEverAffectNavigation(false);
    Body=CreateDefaultSubobject<UBoxComponent>(TEXT("FurnitureBody"));
    Body->SetupAttachment(Model);
    Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Body->SetCollisionResponseToAllChannels(ECR_Ignore);
    for (auto Channel : {ECC_Pawn,ECC_Visibility,ECC_Camera}) Body->SetCollisionResponseToChannel(Channel,ECR_Block);
    Body->SetGenerateOverlapEvents(false);
}

void ATownFurniture::Display(UStaticMesh* Mesh, const FTransform& Pose, UMaterialInterface* Finish)
{
    SetActorTransform(Pose);
    if (Model->GetStaticMesh()!=Mesh) Model->SetStaticMesh(Mesh);
    if (Finish) Model->SetMaterial(0,Finish);
    const auto Bounds=Mesh->GetBounds();
    const FVector Half=Bounds.BoxExtent;
    // Let the player walk up to a post instead of blocking its entire logical cell.
    const double Radius=Half.Z>105 ? 19. : 100.;
    Body->SetRelativeLocation(Bounds.Origin);
    Body->SetBoxExtent(FVector(FMath::Min(Half.X,Radius),FMath::Min(Half.Y,Radius),Half.Z));
    Body->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
}

void ATownFurniture::Equip(FName Item)
{
    Kind=Item;
    const int32 GlowHeight=Item==TownItems::Lamp ? 217 : Item==TownItems::Campfire ? 62 :
        Item==TownItems::TulipLight ? 135 : Item==TownItems::StarLantern ? 54 : Item==TownItems::FloorLight ? 32 : 0;
    if (GlowHeight)
    {
        auto* Light=NewObject<UTownLampLight>(this,TEXT("Glow"));
        Light->SetupAttachment(Model);
        Light->SetRelativeLocation(FVector(0,0,GlowHeight));
        if (Item==TownItems::FloorLight || Item==TownItems::StarLantern)
        {
            Light->SetIntensity(25.f);
            Light->SetAttenuationRadius(290.f);
        }
        if (Item==TownItems::Campfire) Light->SetLightColor(FColor(255,150,72));
        Light->RegisterComponent();
    }
    if (Item==TownItems::Bed || Item==TownItems::MoonBed)
    {
        auto* Point=NewObject<UTownInteractionPoint>(this,TEXT("Pillow"));
        Point->SetupAttachment(Model);
        Point->SetRelativeLocation(FVector(0,0,75));
        Point->Action=ETownAction::Sleep;
        Point->ReachLimit=175.f;
        Point->DisplayName=TownItems::Find(Item)->Name;
        Point->Prompt=NSLOCTEXT("Town","Sleep","잠자기");
        Point->RegisterComponent();
    }
    if (Item==TownItems::Workbench)
    {
        auto* Point=NewObject<UTownInteractionPoint>(this,TEXT("Worktop"));
        Point->SetupAttachment(Model);
        Point->SetRelativeLocation(FVector(0,0,88));
        Point->Action=ETownAction::Craft;
        Point->ReachLimit=175.f;
        Point->DisplayName=TownItems::Find(Item)->Name;
        Point->Prompt=NSLOCTEXT("Town","Craft","만들기");
        Point->RegisterComponent();
    }
}
