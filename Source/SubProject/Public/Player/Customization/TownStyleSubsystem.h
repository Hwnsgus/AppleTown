#pragma once

#include "Subsystems/WorldSubsystem.h"
#include "TownStyleSubsystem.generated.h"

class ATownCharacterBase;
struct FTownStyle;
struct FTownStyleOption;

// What players look like. A player chooses on their own computer, the save keeps it, and their card shows it to the host,
// who lets everybody see what is in the list.
UCLASS()
class SUBPROJECT_API UTownStyleSubsystem : public UWorldSubsystem
{
    GENERATED_BODY()
public:
    // What the player on this computer has chosen.
    static FTownStyle Chosen(const ATownCharacterBase* Player);
    // From the save, already on the way to somebody else's island.
    void Restore(ATownCharacterBase& Player,const FTownStyle& Saved) const;
    // False when something is not in the list or is not theirs. Nothing changes then.
    bool Choose(ATownCharacterBase& Player,const FTownStyle& Style) const;
    // Once, for somebody who has just moved to a new island and has no clothes of their own yet.
    void GiveFirstClothes(ATownCharacterBase& Player) const;
    // Everybody has the face they like. Hats and clothes have to be their own, a shape in just these colors.
    bool MayWear(const ATownCharacterBase& Player,const FTownStyle& Style) const;
    // For one line alone: clothes are theirs when they own anything with it.
    bool MayWear(const ATownCharacterBase& Player,const FTownStyleOption& Option) const;

    // On the host's computer, from a guest's card.
    void Accept(ATownCharacterBase& User,const FTownStyle& Wish) const;
};
