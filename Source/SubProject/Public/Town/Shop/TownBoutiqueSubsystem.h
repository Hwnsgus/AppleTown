#pragma once

#include "Player/Customization/TownClothes.h"
#include "Subsystems/WorldSubsystem.h"
#include "TownBoutiqueSubsystem.generated.h"

class ATownCharacterBase;

enum class ETownClothResult : uint8
{
    Ok,
    // Not at the counter.
    Closed,
    // Not on display today. It may have been there a moment ago.
    Gone,
    Owned, Poor,
    // Cannot be sold while it is worn.
    Worn,
    Missing, PurseFull,
    // The host's shop has been asked. The answer comes as a notice.
    Asked
};

// The clothes shop: what hangs there today, and buying and selling. The display follows from the island and the day alone,
// and everybody may have one of each piece, so nothing about it is saved and nobody is in anybody's way.
UCLASS()
class SUBPROJECT_API UTownBoutiqueSubsystem : public UWorldSubsystem
{
    GENERATED_BODY()
public:
    // Provisional.
    static constexpr int32 Outfits=3;
    static constexpr int32 Hats=2;

    virtual void Initialize(FSubsystemCollectionBase& Collection) override;

    // Outfits first. Every shape of the list hangs there once before any comes back.
    static TArray<FTownCloth> DisplayFor(int32 Seed,int32 Day);
    TArray<FTownCloth> Display() const;
    static FText Reason(ETownClothResult Result);

    // Talking to whoever sells clothes.
    bool IsTrading(ATownCharacterBase* User) const;
    ETownClothResult CheckBuy(ATownCharacterBase* User,const FTownCloth& Cloth) const;
    ETownClothResult Buy(ATownCharacterBase* User,const FTownCloth& Cloth);
    ETownClothResult CheckSell(ATownCharacterBase* User,const FTownCloth& Cloth) const;
    // Changes nothing on the island, so guests do it without asking.
    ETownClothResult Sell(ATownCharacterBase* User,const FTownCloth& Cloth);

private:
    ETownClothResult Receive(ATownCharacterBase& User,const FTownCloth& Cloth) const;
};
