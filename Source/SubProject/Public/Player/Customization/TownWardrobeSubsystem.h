#pragma once

#include "Player/Customization/TownClothes.h"
#include "Subsystems/WorldSubsystem.h"
#include "TownWardrobeSubsystem.generated.h"

class ATownCharacterBase;

// Whose clothes are whose. What somebody wears is always theirs, also in a save from before the shop:
// until then there was no way to change clothes, so what they wore is what they had been given.
UCLASS()
class SUBPROJECT_API UTownWardrobeSubsystem : public UWorldSubsystem
{
    GENERATED_BODY()
public:
    // Everything of theirs, also what this game does not know. This is what is saved.
    TArray<FTownOwnedCloth> Owned(const ATownCharacterBase& Player) const;
    bool Owns(const ATownCharacterBase& Player,const FTownCloth& Cloth) const;
    bool IsWorn(const ATownCharacterBase& Player,const FTownCloth& Cloth) const;
    void Restore(ATownCharacterBase& Player,const TArray<FTownOwnedCloth>& Saved) const;
    // Hangs up what is worn, before something else is put on.
    void Keep(ATownCharacterBase& Player) const;
    bool Receive(ATownCharacterBase& Player,const FTownCloth& Cloth,int32 Paid) const;
    // Null for what they are wearing, so nobody is ever left without clothes.
    const FTownOwnedCloth* Spare(const ATownCharacterBase& Player,const FTownCloth& Cloth) const;
    bool GiveAway(ATownCharacterBase& Player,const FTownCloth& Cloth) const;
};
