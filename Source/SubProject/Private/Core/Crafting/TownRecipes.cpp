#include "Core/Crafting/TownRecipes.h"

namespace
{
using FBoard=TStaticArray<FName,FTownRecipe::Cells>;

FName Ingredient(TCHAR Letter)
{
    switch (Letter)
    {
    case 'B': return TownItems::Branch;
    case 'P': return TownItems::Plank;
    case 'S': return TownItems::Stone;
    case 'F': return TownItems::Flower;
    case 'H': return TownItems::Shell;
    case 'C': return TownItems::Cloth;
    default: return NAME_None;
    }
}

FTownRecipe Make(FName Result,int32 Yield,const TCHAR* Rows,bool bBasic=false)
{
    check(FCString::Strlen(Rows)==FTownRecipe::Cells);
    FTownRecipe Recipe;
    Recipe.Result=Result;
    Recipe.Yield=Yield;
    Recipe.bBasic=bBasic;
    for (int32 I=0;I<FTownRecipe::Cells;++I) Recipe.Shape[I]=Ingredient(Rows[I]);
    return Recipe;
}

// Slides the used cells to the top left corner.
bool Settle(TConstArrayView<FName> Board,bool bMirror,FBoard& Out)
{
    constexpr int32 N=FTownRecipe::Side;
    for (auto& Cell : Out) Cell=NAME_None;
    if (Board.Num()!=FTownRecipe::Cells) return false;
    FIntPoint Low(N,N);
    const auto At=[&](int32 X,int32 Y){ return Board[Y*N+(bMirror ? N-1-X : X)]; };
    for (int32 Y=0;Y<N;++Y)
        for (int32 X=0;X<N;++X)
            if (!At(X,Y).IsNone()) Low=Low.ComponentMin({X,Y});
    if (Low.X==N) return false;
    for (int32 Y=Low.Y;Y<N;++Y)
        for (int32 X=Low.X;X<N;++X) Out[(Y-Low.Y)*N+X-Low.X]=At(X,Y);
    return true;
}
}

TArray<FTownStack> FTownRecipe::Cost() const
{
    TArray<FTownStack> Parts;
    for (const FName Item : Shape)
    {
        if (Item.IsNone()) continue;
        if (auto* Known=Parts.FindByPredicate([&](const FTownStack& S){ return S.Item==Item; })) ++Known->Quantity;
        else Parts.Add({Item,1});
    }
    return Parts;
}

TConstArrayView<FTownRecipe> TownRecipes::All()
{
    // B branch, P plank, S stone, F wildflower, H shell, C cloth. Three letters make a row.
    static const FTownRecipe Recipes[]={
        Make(TownItems::Plank,3,    TEXT("BB......."),true),
        Make(TownItems::Workbench,1,TEXT("PP.PP...."),true),
        Make(TownItems::Fence,4,    TEXT("PBPPBP..."),true),
        Make(TownItems::Stool,1,    TEXT("PPPB.B..."),true),
        Make(TownItems::Sign,1,     TEXT("PPP.B..B.")),
        Make(TownItems::Campfire,1, TEXT(".B.BBBSSS")),
        Make(TownItems::Table,1,    TEXT("PPP.P..P.")),
        Make(TownItems::Bench,1,    TEXT("PPPPPPS.S")),
        Make(TownItems::Desk,1,     TEXT("PPPP.PP.P")),
        Make(TownItems::Lamp,1,     TEXT("SHS.S..S.")),
        Make(TownItems::Planter,1,  TEXT("FFFS.SSSS")),
        Make(TownItems::Chair,1,    TEXT("PF.PCPP.P")),
        Make(TownItems::Bed,1,      TEXT("CCCPPPP.P")),
        Make(TownItems::Shelf,1,    TEXT("PPPCCCPPP")),
        Make(TownItems::Sofa,1,     TEXT("C.CCCCPPP")),
        Make(TownItems::Deckchair,1,    TEXT("C..C.PP.P")),
        Make(TownItems::ShellSeat,1,    TEXT("HHHHCHPHP")),
        Make(TownItems::MoonBed,1,      TEXT("CHCCCCPCP")),
        Make(TownItems::Picnic,1,       TEXT("CCPPPPP.P")),
        Make(TownItems::Nightstand,1,   TEXT("PPP.H.P.P")),
        Make(TownItems::Dresser,1,      TEXT("PCPPCPPPP")),
        Make(TownItems::Wardrobe,1,     TEXT("CCCPHPPPP")),
        Make(TownItems::Cubby,1,        TEXT("PPPHCHPPP")),
        Make(TownItems::Sewing,1,       TEXT("CCHPHPP.P")),
        Make(TownItems::TulipLight,1,   TEXT("FFF.H.SSS")),
        Make(TownItems::FloorLight,1,   TEXT("HH.SS....")),
        Make(TownItems::StarLantern,1,  TEXT("HHHH.HSSS")),
        Make(TownItems::Rocket,1,       TEXT(".H.HCHCPC")),
        Make(TownItems::Oven,1,         TEXT("SCSHHHCSC")),
        Make(TownItems::Fridge,1,       TEXT("CCHSHSCSC")),
        Make(TownItems::CoffeeCart,1,   TEXT("CHCCSCPPP")),
        Make(TownItems::BakeryCase,1,   TEXT("PPPCCCHCH")),
        Make(TownItems::TeaShelf,1,     TEXT("PHPHFHPPP")),
        Make(TownItems::Gelato,1,       TEXT("CFCCFCPHP")),
        Make(TownItems::Washstand,1,    TEXT("HHHSHSP.P")),
        Make(TownItems::Bathtub,1,      TEXT("CHCHHHSSS")),
        Make(TownItems::Washer,1,       TEXT("CSCHHHSCS")),
        Make(TownItems::Laundry,1,      TEXT("BBBCBCB.B")),
        Make(TownItems::Mirror,1,       TEXT("HHH.H.P.P")),
        Make(TownItems::Hamper,1,       TEXT("B.BBCBPPP")),
        Make(TownItems::Keyboard,1,     TEXT("CHCPCPP.P")),
        Make(TownItems::Gramophone,1,   TEXT("HHH.HCPCP")),
        Make(TownItems::Telescope,1,    TEXT("CHH.H.P.P")),
        Make(TownItems::Easel,1,        TEXT("FFFPCHP.P")),
        Make(TownItems::Surfboard,1,    TEXT("CFCHFH.P.")),
        Make(TownItems::Barbell,1,      TEXT("SCSPSPSCS")),
        Make(TownItems::Fountain,1,     TEXT("FHFHCHCSC")),
        Make(TownItems::Birdhouse,1,    TEXT("PHPBPB.B.")),
        Make(TownItems::Citrus,1,       TEXT("FFFBBBSSS")),
        Make(TownItems::PlushApple,1,       TEXT("F..CC.CC.")),
        Make(TownItems::AppleBasket,1,      TEXT("B.BBFBPPP")),
        Make(TownItems::AppleCart,1,        TEXT("PPPFFFS.S")),
        Make(TownItems::PlushKoi,1,         TEXT(".C.CHC.F.")),
        Make(TownItems::PlushWhale,1,       TEXT("CCCCCC.H.")),
        Make(TownItems::FishBowl,1,         TEXT("H.HHFHHHH")),
        Make(TownItems::PlushRex,1,         TEXT("CC.CC.CS.")),
        Make(TownItems::PlushLongneck,1,    TEXT("C..C..CCC")),
        Make(TownItems::HornSkull,1,        TEXT("SHSSCSHCH")),
        Make(TownItems::BonesBrachio,1, TEXT("SHSBPSCBS")),
        Make(TownItems::BonesRex,1, TEXT("SHSBPSFBS")),
        Make(TownItems::BonesMammoth,1, TEXT("SHSBPSHBS")),
        Make(TownItems::BonesTricera,1, TEXT("SHSBPSSBS")),
        Make(TownItems::BonesStego,1, TEXT("SHSBPSCBP")),
        Make(TownItems::BonesRaptor,1, TEXT("SHSBPSFBP")),
        Make(TownItems::RiverTrout,1, TEXT("HSHBPSHBS")),
        Make(TownItems::RiverCatfish,1, TEXT("HSHBPSSBS")),
        Make(TownItems::RiverPerch,1, TEXT("HSHBPSCBS")),
        Make(TownItems::RiverPike,1, TEXT("HSHBPSFBS")),
        Make(TownItems::RiverGoldfish,1, TEXT("HSHBPSHBP")),
        Make(TownItems::RiverGuppy,1, TEXT("HSHBPSSBP")),
        Make(TownItems::RiverBluegill,1, TEXT("HSHBPSCBP")),
        Make(TownItems::RiverLoach,1, TEXT("HSHBPSFBP")),
        Make(TownItems::DollRabbit,1, TEXT("CFCBPSHBS")),
        Make(TownItems::DollMiso,1, TEXT("CFCBPSSBS")),
        Make(TownItems::DollNari,1, TEXT("CFCBPSCBS")),
        Make(TownItems::DollToto,1, TEXT("CFCBPSFBS")),
        Make(TownItems::DollBomi,1, TEXT("CFCBPSHBP")),
        Make(TownItems::DollLumi,1, TEXT("CFCBPSSBP")),
        Make(TownItems::DollDuri,1, TEXT("CFCBPSCBP")),
        Make(TownItems::DollBeodeul,1, TEXT("CFCBPSFBP")),
        Make(TownItems::DollBogeul,1, TEXT("CFCBPSHBC")),
        Make(TownItems::DollSyami,1, TEXT("CFCBPSSBC")),
        Make(TownItems::CuratorDesk,1, TEXT("PBPBPSCBS")),
        Make(TownItems::RockCase,1, TEXT("PBPBPSFBS")),
        Make(TownItems::ReadingSeat,1, TEXT("PBPBPSHBS")),
        Make(TownItems::SpecimenRack,1, TEXT("PBPBPSSBS")),
        Make(TownItems::BonesSpino,1, TEXT("SHSBPSHBP")),
        Make(TownItems::BonesAnkylo,1, TEXT("SHSBPSSBP")),
        Make(TownItems::BonesPara,1, TEXT("SHSBPSHBC")),
        Make(TownItems::BonesPachy,1, TEXT("SHSBPSSBC")),
        Make(TownItems::BonesPtera,1, TEXT("SHSBPSCBC")),
        Make(TownItems::BonesPlesio,1, TEXT("SHSBPSFBC"))};
    return MakeArrayView(Recipes);
}

const FTownRecipe* TownRecipes::Find(FName Result)
{
    return All().FindByPredicate([&](const FTownRecipe& R){ return R.Result==Result; });
}

const FTownRecipe* TownRecipes::Match(TConstArrayView<FName> Board)
{
    FBoard Placed,Mirrored,Wanted;
    if (!Settle(Board,false,Placed)) return nullptr;
    Settle(Board,true,Mirrored);
    for (const auto& Recipe : All())
    {
        Settle(MakeArrayView(Recipe.Shape),false,Wanted);
        if (Wanted==Placed || Wanted==Mirrored) return &Recipe;
    }
    return nullptr;
}
