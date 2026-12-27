#include "Object/Building/TownDoor.h"
#include "Core/Interaction/TownInteractionPoint.h"

ATownDoor::ATownDoor()
{
    Point = CreateDefaultSubobject<UTownInteractionPoint>(TEXT("Door"));
    Point->SetupAttachment(GetRootComponent());
    Point->SetMobility(EComponentMobility::Static);
    Point->SetRelativeLocation(FVector(0,0,90));
    Point->Action = ETownAction::Door;
    Point->ReachLimit = 135.f;
    Point->Prompt = NSLOCTEXT("Town","Enter","들어가기");
}

FVector ATownDoor::Landing() const
{
    return Point->GetComponentLocation() + GetActorForwardVector() * (bPassage ? 54. : bExit ? 155. : 110.);
}
