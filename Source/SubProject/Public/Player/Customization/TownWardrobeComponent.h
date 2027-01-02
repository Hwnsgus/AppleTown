#pragma once

#include "Components/ActorComponent.h"
#include "Player/Customization/TownClothes.h"
#include "TownWardrobeComponent.generated.h"

// The hats and outfits one player owns. Only their own computer knows them.
UCLASS(ClassGroup=(Town), meta=(BlueprintSpawnableComponent))
class SUBPROJECT_API UTownWardrobeComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    FSimpleMulticastDelegate OnChanged;

    const TArray<FTownOwnedCloth>& Get() const { return Pieces; }
    const FTownOwnedCloth* Find(const FTownCloth& Cloth) const;
    // False when it hangs there already.
    bool Add(const FTownCloth& Cloth,int32 Paid);
    bool Remove(const FTownCloth& Cloth);
    // Things this game does not know are kept, for the day they are in the list again.
    void Restore(const TArray<FTownOwnedCloth>& Saved);

private:
    UPROPERTY()
    TArray<FTownOwnedCloth> Pieces;
};
