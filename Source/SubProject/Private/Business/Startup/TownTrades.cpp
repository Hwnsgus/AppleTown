#include "Business/Startup/TownTrades.h"
#include "Business/Cafe/TownCafeMenu.h"
#include "Core/Inventory/TownItems.h"

#define LOCTEXT_NAMESPACE "TownTrades"

TConstArrayView<FTownTrade> TownTrades::All()
{
    static const TArray<FTownTrade> Trades=[]
    {
        FTownTrade Cafe{TEXT("Cafe"),LOCTEXT("Cafe","카페"),LOCTEXT("CafeHint","따뜻한 잔과 시원한 잔"),TEXT("DrinkLatte"),{},
            {TEXT("구름 한 잔"),TEXT("사과나무 카페"),TEXT("햇살 다방"),TEXT("쉬어 가는 잔")}};
        for (const auto& Drink : TownCafe::Menu()) Cafe.Goods.Add({Drink.Id,Drink.Name,TownCafe::Art(Drink.Mix),Drink.Price});
        const FTownTrade Bakery{TEXT("Bakery"),LOCTEXT("Bakery","빵집"),LOCTEXT("BakeryHint","아침부터 고소한 냄새"),TEXT("BreadCream"),{
            {TEXT("Loaf"),LOCTEXT("Loaf","폭신 식빵"),TEXT("BreadLoaf"),55},
            {TEXT("Pie"),LOCTEXT("Pie","사과 파이"),TEXT("BreadPie"),90},
            {TEXT("Cream"),LOCTEXT("Cream","크림빵"),TEXT("BreadCream"),70},
            {TEXT("Salt"),LOCTEXT("Salt","소금빵"),TEXT("BreadSalt"),60},
            {TEXT("Donut"),LOCTEXT("Donut","딸기 도넛"),TEXT("BreadDonut"),65},
            {TEXT("Muffin"),LOCTEXT("Muffin","블루베리 머핀"),TEXT("BreadMuffin"),75}},
            {TEXT("몽실 빵집"),TEXT("노릇노릇"),TEXT("새벽 오븐"),TEXT("사과 파이집")}};
        const FTownTrade Sundries{TEXT("Sundries"),LOCTEXT("Sundries","잡화점"),LOCTEXT("SundriesHint","작고 예쁜 살림살이"),TownItems::Planter,{
            {TEXT("Posy"),LOCTEXT("Posy","들꽃 다발"),TownItems::Flower,45},
            {TEXT("Chime"),LOCTEXT("Chime","조가비 풍경"),TownItems::Shell,70},
            {TEXT("Apron"),LOCTEXT("Apron","포근 앞치마"),TownItems::Cloth,95},
            {TEXT("Pot"),LOCTEXT("Pot","작은 화분"),TownItems::Planter,85},
            {TEXT("Lantern"),LOCTEXT("Lantern","꼬마 등불"),TownItems::Lamp,90},
            {TEXT("Seat"),LOCTEXT("Seat","미니 그루터기"),TownItems::Stool,80}},
            {TEXT("작은 서랍"),TEXT("도토리 상회"),TEXT("반짝 잡화점"),TEXT("주머니 가게")}};
        return TArray<FTownTrade>{Cafe,Bakery,Sundries};
    }();
    return Trades;
}

const FTownTrade* TownTrades::Find(FName Trade)
{
    return All().FindByPredicate([&](const FTownTrade& T){ return T.Id==Trade; });
}

const FTownGood* TownTrades::FindGood(FName Trade,FName Good)
{
    const auto* Found=Find(Trade);
    return Found ? Found->Goods.FindByPredicate([&](const FTownGood& G){ return G.Id==Good; }) : nullptr;
}
#undef LOCTEXT_NAMESPACE
