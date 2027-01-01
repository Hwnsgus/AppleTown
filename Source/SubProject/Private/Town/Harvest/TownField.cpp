#include "Town/Harvest/TownField.h"
#include "Core/Character/TownCharacterBase.h"
#include "Core/Time/TownClockSubsystem.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "Town/Decoration/TownDecorationSubsystem.h"
#include "Town/Housing/TownRoomSubsystem.h"

int32 TownField::Date(FDateTime Calendar)
{
    return Calendar.GetTicks()/ETimespan::TicksPerDay;
}

int32 TownField::Today(UWorld* World)
{
    return Date(World->GetSubsystem<UTownClockSubsystem>()->Calendar());
}

AActor* TownField::Show(UWorld* World,FVector At,const FString& Model)
{
    auto* Visual=World->SpawnActor<AStaticMeshActor>(At,FRotator::ZeroRotator);
    if (Visual)
    {
        Visual->SetMobility(EComponentMobility::Movable);
        Visual->SetActorEnableCollision(false);
        Change(Visual,Model);
    }
    return Visual;
}

void TownField::Change(AActor* Visual,const FString& Model)
{
    if (auto* Mesh=Cast<AStaticMeshActor>(Visual))
        Mesh->GetStaticMeshComponent()->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,
            *FString::Printf(TEXT("/Game/SubProject/Object/Collectible/%s.%s"),*Model,*Model)));
}

bool TownField::IsOutside(const ATownCharacterBase& User)
{
    const auto* Layout=User.GetWorld()->GetSubsystem<UTownDecorationSubsystem>();
    // The host may be indoors while a guest is at work outside.
    if (User.IsVisitor()) return User.GetWorld()->GetSubsystem<UTownRoomSubsystem>()->AddressOf(&User).IsNone();
    return Layout->IsAvailable() && !Layout->IsIndoors();
}

void TownField::Hide(TWeakObjectPtr<AActor> Visual)
{
    if (auto* Actor=Visual.Get()) Actor->Destroy();
}
