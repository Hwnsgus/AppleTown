#include "Object/Collectible/TownPond.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/Interaction/TownInteractionPoint.h"

ATownPond::ATownPond()
{
    Shore=CreateDefaultSubobject<UCapsuleComponent>(TEXT("Shore"));
    Shore->SetupAttachment(Model);
    Shore->InitCapsuleSize(195,208);
    Shore->SetRelativeLocation(FVector(0,0,67));
    Shore->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    Shore->SetCollisionResponseToAllChannels(ECR_Ignore);
    Shore->SetCollisionResponseToChannel(ECC_Pawn,ECR_Block);
    Model->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    Model->SetCollisionResponseToAllChannels(ECR_Ignore);
    Model->SetCollisionResponseToChannel(ECC_Camera,ECR_Block);
    Point->Action=ETownAction::Fish;
    Point->Radius=210;
    Point->SetRelativeLocation(FVector(0,0,60));
    Point->DisplayName=NSLOCTEXT("Town","Pond","수련 연못");
    Point->Prompt=NSLOCTEXT("Town","Prepare","낚시 준비");
}
