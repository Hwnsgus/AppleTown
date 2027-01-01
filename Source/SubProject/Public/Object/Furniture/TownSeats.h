#pragma once

#include "CoreMinimal.h"

// How a body fits each piece of furniture, in centimetres from its centre. +X is the front of every piece.
namespace TownSeats
{
struct FUse
{
    FName Item;
    bool bLie;
    float Height;
    float Forward;
    TArray<float,TInlineAllocator<2>> Seats;
};

// Null for furniture nobody sits or lies on.
SUBPROJECT_API const FUse* Find(FName Item);

// The middle of a capsule of this height for somebody on a seat.
SUBPROJECT_API FVector Place(const FUse& Use,int32 Seat,const FTransform& Furniture,double HalfHeight,float Scale);
}
