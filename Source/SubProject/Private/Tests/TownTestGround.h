#pragma once

#include "Core/Inventory/TownItems.h"
#include "EngineUtils.h"
#include "Object/Collectible/TownPickup.h"
#include "Town/Harvest/TownForageSubsystem.h"

// Fixed furniture spots need clear ground. Scattered materials land somewhere else on every run.
inline void ClearMaterials(UWorld* World)
{
    TArray<ATownPickup*> Found;
    for (TActorIterator<ATownPickup> It(World);It;++It)
        if (UTownForageSubsystem::Limit(It->ItemId())>0) Found.Add(*It);
    for (auto* Pickup : Found) Pickup->Destroy();
}
