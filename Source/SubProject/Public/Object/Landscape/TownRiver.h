#pragma once

#include "GameFramework/Actor.h"
#include "TownRiver.generated.h"

class ATownGrid;
struct FTownRiverCourse;

// The water, its banks, bridges and fishing spots along one course. Built from the pieces in ArtSource/River.blend.
UCLASS(NotPlaceable,Transient)
class SUBPROJECT_API ATownRiver : public AActor
{
    GENERATED_BODY()
public:
    ATownRiver();
    void Flow(const ATownGrid& Grid,const FTownRiverCourse& Course);

private:
    void Show(const TCHAR* Piece,const FTransform& Place);
    void Block(const FVector& Middle,const FRotator& Turn,const FVector& Half,bool bWalkable);
    void AddSpot(const FVector& Place);
};
