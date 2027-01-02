#pragma once

#include "Player/Customization/TownFittingDesk.h"
#include "Player/Customization/TownStyle.h"
#include "TownBoutiqueDesk.generated.h"

enum class ETownClothResult : uint8;
class UTownServiceManager;

// This player's side of the counter in the clothes shop: what hangs there, trying it on, and what they bring back.
// Trades belong to UTownBoutiqueSubsystem. Tiles are TownClothes::Number.
UCLASS()
class SUBPROJECT_API UTownBoutiqueDesk : public UTownFittingDesk
{
    GENERATED_BODY()
public:
    static constexpr int32 PerPage=8;

    // In the middle of a talk with the shopkeeper. The talk goes on when the page closes.
    bool Open(ATownController* PC,bool bSell);
    virtual void Close() override;
    virtual void Click(FName Button) override;
    // Ends the talk as well.
    void Leave();

    bool IsSelling() const { return bSelling; }
    // Today's display, or everything this player owns.
    TArray<int32> Tiles() const;
    TArray<int32> Shown() const;
    int32 Page() const { return FMath::Clamp(Sheet,0,Pages()-1); }
    int32 Pages() const;
    int32 Picked() const { return Chosen; }
    const FTownStyle& Draft() const { return Wish; }
    const FText& Words() const { return Speech; }
    bool IsOwned(int32 Tile) const;
    bool IsWorn(int32 Tile) const;
    // Whether the chosen one could be bought or sold now.
    ETownClothResult State() const;

protected:
    virtual FTownDress DressFor(int32 Tile) const override;
    virtual bool IsFace(int32 Tile) const override;
    virtual float Near() const override { return IsFace(Chosen) ? .9f : 0.f; }
    virtual void Flip(int32 Direction) override;
    virtual bool MayStay() const override;
    virtual void Look() override;

private:
    FTownStyle Wish;
    FText Speech;
    TArray<int32> Rack;
    bool bSelling=false;
    int32 Chosen=0;
    // The one the host has been asked for.
    int32 Asked=0;
    int32 Sheet=0;

    UTownServiceManager* Keeper() const;
    void Say(FName Topic);
    void Pick(int32 Tile);
    void Refresh();
    void Trade();
    void Wear();
};
