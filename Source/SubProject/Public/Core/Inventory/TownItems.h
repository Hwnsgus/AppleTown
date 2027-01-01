#pragma once

#include "CoreMinimal.h"
#include "TownItems.generated.h"

// Empty slots always have NAME_None and quantity 0. These IDs also identify world pickups.
USTRUCT(BlueprintType)
struct SUBPROJECT_API FTownStack
{
    GENERATED_BODY()

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, SaveGame, Category="Item")
    FName Item;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, SaveGame, Category="Item")
    int32 Quantity = 0;

    bool IsEmpty() const { return Item.IsNone(); }
    bool operator==(const FTownStack& Other) const = default;
};

// Catalog sections never restrict where the furniture can be placed.
enum class ETownFurnitureGroup : uint8
{
    All,
    Seat,
    Table,
    Storage,
    Lighting,
    Kitchen,
    Bath,
    Hobby,
    Garden,
    Exhibit,
    Count
};

struct SUBPROJECT_API FTownItemSpec
{
    FName Id;
    int32 StackLimit;
    FText Name;
    FText Description;
    FName Art;
    // Nonzero only for furniture. Width and depth are measured in unrotated grid cells.
    FIntPoint Footprint = FIntPoint::ZeroValue;
    // What a shop asks for one. Zero is never traded.
    int32 Price = 0;
    // Found out in nature, so the museum would like one.
    bool bCollectible = false;
    ETownFurnitureGroup Group = ETownFurnitureGroup::All;
    // How often this fish bites compared with the others in the same water. Zero is not a fish.
    int32 Bites = 0;
    // Lives along the beach instead of in the pond.
    bool bSea = false;
    bool IsFurniture() const { return Footprint.GetMin()>0; }
    int32 SalePrice() const { return Price/2; }
};

namespace TownItems
{
    inline const FName Rod(TEXT("Tool.FishingRod"));
    inline const FName Apple(TEXT("Fruit.Apple"));
    inline const FName Pear(TEXT("Fruit.Pear"));
    inline const FName Peach(TEXT("Fruit.Peach"));
    inline const FName Orange(TEXT("Fruit.Orange"));
    inline const FName Cherry(TEXT("Fruit.Cherry"));
    inline const FName Persimmon(TEXT("Fruit.Persimmon"));
    inline const FName Carp(TEXT("Fish.Carp"));
    inline const FName Koi(TEXT("Fish.Koi"));
    inline const FName Minnow(TEXT("Fish.Minnow"));
    inline const FName Trout(TEXT("Fish.Trout"));
    inline const FName Salmon(TEXT("Fish.Salmon"));
    inline const FName Bass(TEXT("Fish.Bass"));
    inline const FName Mandarin(TEXT("Fish.Mandarin"));
    inline const FName Pike(TEXT("Fish.Pike"));
    inline const FName Bluegill(TEXT("Fish.Bluegill"));
    inline const FName Goldfish(TEXT("Fish.Goldfish"));
    inline const FName Guppy(TEXT("Fish.Guppy"));
    inline const FName Loach(TEXT("Fish.Loach"));
    inline const FName Catfish(TEXT("Fish.Catfish"));
    inline const FName Eel(TEXT("Fish.Eel"));
    inline const FName Clown(TEXT("Fish.Clown"));
    inline const FName Angel(TEXT("Fish.Angel"));
    inline const FName Tang(TEXT("Fish.Tang"));
    inline const FName Puffer(TEXT("Fish.Puffer"));
    inline const FName Bream(TEXT("Fish.Bream"));
    inline const FName Flounder(TEXT("Fish.Flounder"));
    inline const FName Fence(TEXT("Furniture.Picket"));
    inline const FName Chair(TEXT("Furniture.Chair"));
    inline const FName Lamp(TEXT("Furniture.Lamp"));
    inline const FName Bench(TEXT("Furniture.Bench"));
    inline const FName Sign(TEXT("Furniture.Sign"));
    inline const FName Bed(TEXT("Furniture.Bed"));
    inline const FName Desk(TEXT("Furniture.Desk"));
    inline const FName Sofa(TEXT("Furniture.Sofa"));
    inline const FName Workbench(TEXT("Furniture.Workbench"));
    inline const FName Table(TEXT("Furniture.Table"));
    inline const FName Planter(TEXT("Furniture.Planter"));
    inline const FName Shelf(TEXT("Furniture.Shelf"));
    inline const FName Campfire(TEXT("Furniture.Campfire"));
    inline const FName Stool(TEXT("Furniture.Stool"));
    inline const FName Deckchair(TEXT("Furniture.Deckchair"));
    inline const FName ShellSeat(TEXT("Furniture.ShellSeat"));
    inline const FName MoonBed(TEXT("Furniture.MoonBed"));
    inline const FName Picnic(TEXT("Furniture.Picnic"));
    inline const FName Nightstand(TEXT("Furniture.Nightstand"));
    inline const FName Dresser(TEXT("Furniture.Dresser"));
    inline const FName Wardrobe(TEXT("Furniture.Wardrobe"));
    inline const FName Cubby(TEXT("Furniture.Cubby"));
    inline const FName Sewing(TEXT("Furniture.Sewing"));
    inline const FName TulipLight(TEXT("Furniture.TulipLight"));
    inline const FName FloorLight(TEXT("Furniture.FloorLight"));
    inline const FName StarLantern(TEXT("Furniture.StarLantern"));
    inline const FName Rocket(TEXT("Furniture.Rocket"));
    inline const FName Oven(TEXT("Furniture.Oven"));
    inline const FName Fridge(TEXT("Furniture.Fridge"));
    inline const FName CoffeeCart(TEXT("Furniture.CoffeeCart"));
    inline const FName BakeryCase(TEXT("Furniture.BakeryCase"));
    inline const FName TeaShelf(TEXT("Furniture.TeaShelf"));
    inline const FName Gelato(TEXT("Furniture.Gelato"));
    inline const FName Washstand(TEXT("Furniture.Washstand"));
    inline const FName Bathtub(TEXT("Furniture.Bathtub"));
    inline const FName Washer(TEXT("Furniture.Washer"));
    inline const FName Laundry(TEXT("Furniture.Laundry"));
    inline const FName Mirror(TEXT("Furniture.Mirror"));
    inline const FName Hamper(TEXT("Furniture.Hamper"));
    inline const FName Keyboard(TEXT("Furniture.Keyboard"));
    inline const FName Gramophone(TEXT("Furniture.Gramophone"));
    inline const FName Telescope(TEXT("Furniture.Telescope"));
    inline const FName Easel(TEXT("Furniture.Easel"));
    inline const FName Surfboard(TEXT("Furniture.Surfboard"));
    inline const FName Barbell(TEXT("Furniture.Barbell"));
    inline const FName Fountain(TEXT("Furniture.Fountain"));
    inline const FName Birdhouse(TEXT("Furniture.Birdhouse"));
    inline const FName Citrus(TEXT("Furniture.Citrus"));
    inline const FName Branch(TEXT("Material.Branch"));
    inline const FName Stone(TEXT("Material.Stone"));
    inline const FName Flower(TEXT("Material.Flower"));
    inline const FName Shell(TEXT("Material.Shell"));
    inline const FName Plank(TEXT("Material.Plank"));
    inline const FName Cloth(TEXT("Material.Cloth"));
    inline const FName FossilAmmonite(TEXT("Fossil.Ammonite"));
    inline const FName FossilTrilobite(TEXT("Fossil.Trilobite"));
    inline const FName FossilFish(TEXT("Fossil.Fish"));
    inline const FName FossilLeaf(TEXT("Fossil.Leaf"));
    inline const FName FossilTooth(TEXT("Fossil.Tooth"));
    inline const FName FossilFootprint(TEXT("Fossil.Footprint"));
    inline const FName FossilEgg(TEXT("Fossil.Egg"));
    inline const FName FossilAmber(TEXT("Fossil.Amber"));
    inline const FName FossilSkullRex(TEXT("Fossil.SkullRex"));
    inline const FName FossilSkullBaryonyx(TEXT("Fossil.SkullBaryonyx"));
    inline const FName FossilSkullRaptor(TEXT("Fossil.SkullRaptor"));
    inline const FName FossilSkullTricera(TEXT("Fossil.SkullTricera"));
    inline const FName FossilSkullPachy(TEXT("Fossil.SkullPachy"));
    inline const FName FossilSkullPara(TEXT("Fossil.SkullPara"));
    inline const FName FossilSkullAnkylo(TEXT("Fossil.SkullAnkylo"));
    inline const FName FossilSkullBrachio(TEXT("Fossil.SkullBrachio"));
    inline const FName PlushApple(TEXT("Furniture.PlushApple"));
    inline const FName AppleBasket(TEXT("Furniture.AppleBasket"));
    inline const FName AppleCart(TEXT("Furniture.AppleCart"));
    inline const FName PlushKoi(TEXT("Furniture.PlushKoi"));
    inline const FName PlushWhale(TEXT("Furniture.PlushWhale"));
    inline const FName FishBowl(TEXT("Furniture.FishBowl"));
    inline const FName PlushRex(TEXT("Furniture.PlushRex"));
    inline const FName PlushLongneck(TEXT("Furniture.PlushLongneck"));
    inline const FName HornSkull(TEXT("Furniture.HornSkull"));
    inline const FName BonesBrachio(TEXT("Furniture.BonesBrachio"));
    inline const FName BonesRex(TEXT("Furniture.BonesRex"));
    inline const FName BonesMammoth(TEXT("Furniture.BonesMammoth"));
    inline const FName BonesTricera(TEXT("Furniture.BonesTricera"));
    inline const FName BonesStego(TEXT("Furniture.BonesStego"));
    inline const FName BonesRaptor(TEXT("Furniture.BonesRaptor"));
    inline const FName RiverTrout(TEXT("Furniture.RiverTrout"));
    inline const FName RiverCatfish(TEXT("Furniture.RiverCatfish"));
    inline const FName RiverPerch(TEXT("Furniture.RiverPerch"));
    inline const FName RiverPike(TEXT("Furniture.RiverPike"));
    inline const FName RiverGoldfish(TEXT("Furniture.RiverGoldfish"));
    inline const FName RiverGuppy(TEXT("Furniture.RiverGuppy"));
    inline const FName RiverBluegill(TEXT("Furniture.RiverBluegill"));
    inline const FName RiverLoach(TEXT("Furniture.RiverLoach"));
    inline const FName DollRabbit(TEXT("Furniture.DollRabbit"));
    inline const FName DollMiso(TEXT("Furniture.DollMiso"));
    inline const FName DollNari(TEXT("Furniture.DollNari"));
    inline const FName DollToto(TEXT("Furniture.DollToto"));
    inline const FName DollBomi(TEXT("Furniture.DollBomi"));
    inline const FName DollLumi(TEXT("Furniture.DollLumi"));
    inline const FName DollDuri(TEXT("Furniture.DollDuri"));
    inline const FName DollBeodeul(TEXT("Furniture.DollBeodeul"));
    inline const FName DollBogeul(TEXT("Furniture.DollBogeul"));
    inline const FName DollSyami(TEXT("Furniture.DollSyami"));
    inline const FName CuratorDesk(TEXT("Furniture.CuratorDesk"));
    inline const FName RockCase(TEXT("Furniture.RockCase"));
    inline const FName ReadingSeat(TEXT("Furniture.ReadingSeat"));
    inline const FName SpecimenRack(TEXT("Furniture.SpecimenRack"));
    inline const FName BonesSpino(TEXT("Furniture.BonesSpino"));
    inline const FName BonesAnkylo(TEXT("Furniture.BonesAnkylo"));
    inline const FName BonesPara(TEXT("Furniture.BonesPara"));
    inline const FName BonesPachy(TEXT("Furniture.BonesPachy"));
    inline const FName BonesPtera(TEXT("Furniture.BonesPtera"));
    inline const FName BonesPlesio(TEXT("Furniture.BonesPlesio"));

    inline const FName Snowflake(TEXT("Season.Snowflake"));
    inline const FName Petal(TEXT("Season.Petal"));
    inline const FName Ember(TEXT("Season.Ember"));
    inline const FName MapleLeaf(TEXT("Season.MapleLeaf"));
    inline const FName GinkgoLeaf(TEXT("Season.GinkgoLeaf"));
    inline const FName RhinoBeetle(TEXT("Insect.RhinoBeetle"));
    inline const FName StagBeetle(TEXT("Insect.StagBeetle"));
    inline const FName LonghornBeetle(TEXT("Insect.LonghornBeetle"));
    inline const FName JewelBeetle(TEXT("Insect.JewelBeetle"));
    inline const FName FlowerBeetle(TEXT("Insect.FlowerBeetle"));

    SUBPROJECT_API TConstArrayView<FTownItemSpec> Catalog();
    SUBPROJECT_API const FTownItemSpec* Find(FName Item);
    // Stable item order for both the catalog and the decorator. Never sort by discovery date.
    SUBPROJECT_API TConstArrayView<FName> Furniture(ETownFurnitureGroup Group=ETownFurnitureGroup::All);
    SUBPROJECT_API FText GroupName(ETownFurnitureGroup Group);
    SUBPROJECT_API bool IsPickup(FName Item);
    // Grows on a tree.
    SUBPROJECT_API bool IsFruit(FName Item);
    // Every fossil looks like the same lump until the museum has cleaned it.
    SUBPROJECT_API bool IsFossil(FName Item);
    // The fish for a random number. The same number always gives the same fish.
    SUBPROJECT_API FName Bite(bool bSea,uint32 Roll);
}
