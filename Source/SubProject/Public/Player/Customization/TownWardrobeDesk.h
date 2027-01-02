#pragma once

#include "Player/Customization/TownFittingDesk.h"
#include "Player/Customization/TownStyle.h"
#include "TownWardrobeDesk.generated.h"

// The wardrobe on the phone: this player's own outfits and hats. Until it is saved, only the model wears them.
// Tiles are TownClothes::Number, and Bare stands for no hat.
UCLASS()
class SUBPROJECT_API UTownWardrobeDesk : public UTownFittingDesk
{
    GENERATED_BODY()
public:
    static constexpr int32 PerPage=12;
    static constexpr int32 Bare=0;

    bool Open(ATownController* PC);
    virtual void Close() override;
    virtual void Click(FName Button) override;

    bool IsHats() const { return bHats; }
    const FTownStyle& Draft() const { return Wish; }
    bool IsChanged() const;
    // Everything of this kind that this player owns.
    TArray<int32> Tiles(bool bOfHats) const;
    TArray<int32> Shown() const;
    int32 Page() const { return FMath::Clamp(Sheet,0,Pages()-1); }
    int32 Pages() const;
    bool IsOn(int32 Tile) const;

protected:
    virtual FTownDress DressFor(int32 Tile) const override;
    virtual float Near() const override { return bHats ? .9f : 0.f; }
    virtual void Flip(int32 Direction) override;

private:
    FTownStyle Wish;
    bool bHats=false;
    int32 Sheet=0;

    FTownStyle With(int32 Tile) const;
    void OpenTab(bool bToHats);
    void Refresh();
    void Save();
};
