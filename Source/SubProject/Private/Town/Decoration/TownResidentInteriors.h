#pragma once

#include "Core/Inventory/TownItems.h"
#include "Town/Decoration/TownDecorationTypes.h"

namespace TownResidentInteriors
{
// Anchors count from the back left. A quarter turn faces left, three face right.
inline TConstArrayView<FTownFurnishing> ForHome(FName Address)
{
    using namespace TownItems;
    // Afternoon tea with room for company.
    static const FTownFurnishing Miso[]={
        {Sofa,{3,2}}, {Table,{3,4}}, {Chair,{1,4},3}, {Chair,{5,4},1},
        {CoffeeCart,{2,0}}, {TeaShelf,{4,0}}, {Citrus,{1,0}}, {Bed,{7,0}}, {Nightstand,{6,0}},
        {Gramophone,{0,3}}, {BakeryCase,{0,6}}, {Planter,{6,6}}, {TulipLight,{7,5}}};
    // A tidy sorting station, a writing desk and a workshop.
    static const FTownFurnishing Toto[]={
        {Chair,{2,3}}, {Desk,{2,4},2}, {Cubby,{2,0}}, {Cubby,{4,0}},
        {Workbench,{0,2},3}, {Stool,{1,2}}, {Shelf,{5,3}}, {Dresser,{0,5},3},
        {Bed,{7,0}}, {Nightstand,{6,0}}, {Wardrobe,{6,6}}, {FloorLight,{1,6}}};
    // A night owl's observatory and listening corner.
    static const FTownFurnishing Nari[]={
        {ShellSeat,{5,3}}, {MoonBed,{2,0}}, {StarLantern,{4,0}}, {Telescope,{6,1},2},
        {Rocket,{7,0}}, {Shelf,{0,2},3}, {Table,{6,4}}, {Gramophone,{7,3},1},
        {Keyboard,{1,6}}, {Stool,{1,5}}, {FloorLight,{5,6}}, {FloorLight,{7,6}}};
    // A lazy afternoon with apple pie and a choice of places to doze.
    static const FTownFurnishing Bomi[]={
        {Deckchair,{2,3}}, {Table,{1,4}}, {MoonBed,{5,0}}, {PlushApple,{4,0}},
        {Nightstand,{7,0}}, {Oven,{1,0}}, {Fridge,{2,0}}, {AppleBasket,{0,2}},
        {Sofa,{6,4},1}, {PlushWhale,{0,6}}, {Citrus,{7,3}}, {StarLantern,{6,7}}};
    // A quiet spot to paint the flowers and watch the fish.
    static const FTownFurnishing Lumi[]={
        {Stool,{5,3}}, {Easel,{6,3},1}, {Planter,{3,0}}, {Planter,{4,0}}, {Citrus,{7,0}},
        {Bed,{1,0}}, {TulipLight,{2,0}}, {Shelf,{5,0}}, {TeaShelf,{0,3},3},
        {ShellSeat,{1,4},3}, {Table,{2,5}}, {Planter,{0,6}}, {FishBowl,{6,5}}, {Planter,{7,5}}};
    if (Address==TEXT("Miso")) return Miso;
    if (Address==TEXT("Toto")) return Toto;
    if (Address==TEXT("Nari")) return Nari;
    if (Address==TEXT("Bomi")) return Bomi;
    if (Address==TEXT("Lumi")) return Lumi;
    return {};
}
}
