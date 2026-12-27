#include "Business/Cafe/TownCafeMenu.h"

#define LOCTEXT_NAMESPACE "TownCafeMenu"

TConstArrayView<FTownDrink> TownCafe::Menu()
{
    using C=ETownCup;
    using B=ETownBrew;
    using T=ETownTopping;
    static const FTownDrink Drinks[]={
        {TEXT("Coffee"),LOCTEXT("Coffee","마을 커피"),{C::Mug,B::Coffee,T::None},50},
        {TEXT("Latte"),LOCTEXT("Latte","몽글 라테"),{C::Mug,B::Coffee,T::Milk},70},
        {TEXT("HoneyTea"),LOCTEXT("HoneyTea","꿀 홍차"),{C::Mug,B::Tea,T::Honey},70},
        {TEXT("FlowerTea"),LOCTEXT("FlowerTea","꽃잎 냉차"),{C::Glass,B::Tea,T::Petal},75},
        {TEXT("AppleAde"),LOCTEXT("AppleAde","사과 에이드"),{C::Glass,B::Apple,T::Honey},80},
        {TEXT("HoneyMilk"),LOCTEXT("HoneyMilk","꿀우유"),{C::Mug,B::Milk,T::Honey},65}};
    return MakeArrayView(Drinks);
}

const FTownDrink* TownCafe::Find(FName Id)
{
    return Menu().FindByPredicate([&](const FTownDrink& Drink){ return Drink.Id==Id; });
}

const FTownDrink* TownCafe::Match(const FTownMix& Mix)
{
    return Menu().FindByPredicate([&](const FTownDrink& Drink){ return Drink.Mix==Mix; });
}

FName TownCafe::Art(const FTownMix& Mix)
{
    const auto* Drink=Match(Mix);
    return FName(TEXT("Drink")+(Drink ? Drink->Id.ToString() : FString(TEXT("Odd"))));
}

int32 TownCafe::Pay(const FTownDrink& Ordered,const FTownMix& Made,float Fill)
{
    const int32 Base=Made==Ordered.Mix ? Ordered.Price : Ordered.Price/2;
    return Base+(IsNeat(Fill) ? Tip : 0);
}
#undef LOCTEXT_NAMESPACE
