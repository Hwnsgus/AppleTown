#pragma once

#include "CoreMinimal.h"

// Takes turns with a service that allows one room at a time and answers late.
// Whatever is still on its way when the player changes their mind is given up as soon as it arrives.
class FTownOneRoom
{
public:
    // Whether there is a room, also one that is still being made or left. And how to leave it, answered by Gone.
    FTownOneRoom(TFunction<bool()> InExists,TFunction<void()> InDrop) : Exists(MoveTemp(InExists)),Drop(MoveTemp(InDrop)) {}

    // Makes or enters a room once the old one is gone. Replaces a step that has not begun.
    void Begin(TFunction<void()> Step)
    {
        if (bBusy || bLeaving || Exists()) { Next=MoveTemp(Step); Release(); }
        else Run(MoveTemp(Step));
    }

    void Depart()
    {
        Next=nullptr;
        Release();
    }

    // A room was made or entered, or not. False when nobody wants to know any more.
    bool Answer()
    {
        const bool bWanted=!bUnwanted;
        bBusy=bUnwanted=false;
        if (bWanted) return true;
        if (Exists()) Release();
        else Continue();
        return false;
    }

    void Gone()
    {
        bLeaving=false;
        Continue();
    }

private:
    TFunction<bool()> Exists;
    TFunction<void()> Drop;
    TFunction<void()> Next;
    bool bBusy=false;
    bool bUnwanted=false;
    bool bLeaving=false;

    void Run(TFunction<void()> Step)
    {
        // Before the step, which may already answer.
        bBusy=true;
        Step();
    }

    void Continue()
    {
        if (!Next) return;
        auto Step=MoveTemp(Next);
        Next=nullptr;
        Run(MoveTemp(Step));
    }

    void Release()
    {
        if (bBusy) { bUnwanted=true; return; }
        if (bLeaving || !Exists()) return;
        bLeaving=true;
        Drop();
    }
};
