#pragma once

#include "Core/Inventory/TownItems.h"

namespace TownUI
{
// Design coordinates at 1280 × 720. Furniture is shown eight kinds at a time.
struct FFurnitureTray
{
    const int32 Paths;
    static constexpr int32 PerPage=8;
    static constexpr float MoreWidth=40.f;
    int32 Total=0;
    int32 Furniture=0;
    float Left,Top,Width,Pitch;

    FFurnitureTray(float Center,float Height,bool bRoom) : Paths(bRoom ? 0 : 4)
    {
        Total=TownItems::Furniture().Num();
        Furniture=FMath::Min(Total,PerPage);
        Width=bRoom ? 1066.f : 1192.f;
        Left=Center-Width*.5f;
        Top=Height-129.f;
        Pitch=(Width-26.f-(Paths ? 28.f : 14.f)-More())/(Furniture+Paths+2);
    }

    float ButtonWidth() const { return Pitch-6.f; }

    int32 Pages() const { return FMath::Max(1,FMath::DivideAndRoundUp(Total,PerPage)); }
    float More() const { return Total>PerPage ? MoreWidth+6.f : 0.f; }
    float MoreX() const { return Left+16.f+Furniture*Pitch; }

    float X(int32 Index) const
    {
        return Left+16.f+Index*Pitch+(Index>=Furniture ? 14.f+More() : 0.f)+
            (Paths && Index>=Furniture+Paths ? 14.f : 0.f);
    }
};
}
