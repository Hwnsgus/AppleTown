#include "Object/Furniture/TownSeats.h"
#include "Core/Inventory/TownItems.h"

const TownSeats::FUse* TownSeats::Find(FName Item)
{
    static const FUse Uses[]={
        {TownItems::Chair,false,55.f,8.f,{0.f}},
        {TownItems::Bench,false,50.f,9.f,{-38.f,38.f}},
        {TownItems::Stool,false,49.f,2.f,{0.f}},
        {TownItems::Sofa,false,55.f,13.f,{-34.f,34.f}},
        {TownItems::ShellSeat,false,48.f,10.f,{0.f}},
        {TownItems::Deckchair,false,39.f,14.f,{0.f}},
        {TownItems::MoonBed,true,72.f,0.f,{-39.f,39.f}},
        {TownItems::Bed,true,66.f,0.f,{0.f}}};
    for (const auto& Use : Uses) if (Use.Item==Item) return &Use;
    return nullptr;
}

FVector TownSeats::Place(const FUse& Use,int32 Seat,const FTransform& Furniture,double HalfHeight,float Scale)
{
    FVector Result=Furniture.TransformPosition(FVector(Use.Forward,Use.Seats[Seat],0));
    Result.Z+=HalfHeight+(Use.bLie ? Use.Height+17. : Use.Height-35.*Scale);
    return Result;
}
