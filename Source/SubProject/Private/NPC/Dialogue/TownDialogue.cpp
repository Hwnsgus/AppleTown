#include "NPC/Dialogue/TownDialogue.h"

FName TownDialogue::Pick(const UDataTable* Table, const FQuery& Query, FRandomStream& Random)
{
    if (!Table || !Query.Resident || Table->GetRowStruct()!=FTownLine::StaticStruct()) return NAME_None;
    TArray<TPair<FName,int32>> Pool;
    int32 Total=0;
    for (const auto& Row : Table->GetRowMap())
    {
        const auto& Line=*reinterpret_cast<const FTownLine*>(Row.Value);
        if (Line.Topic!=Query.Topic || Line.MinTier>Query.Tier || Line.Text.IsEmpty()) continue;
        if (Line.Personality!=ETownPersonality::Any && Line.Personality!=Query.Resident->Personality) continue;
        if (!Line.Resident.IsNone() && Line.Resident!=Query.Resident->Id) continue;
        if (Line.Phase!=ETownPhase::Any && Line.Phase!=Query.Phase) continue;
        const int32 Weight=(1+2*Line.MinTier)*(Line.Phase==ETownPhase::Any ? 1 : 2)*(Line.Resident.IsNone() ? 1 : 2);
        Pool.Emplace(Row.Key,Weight);
        Total+=Weight;
    }
    if (Pool.Num()>1)
    {
        const int32 Repeat=Pool.IndexOfByPredicate([&](const auto& Entry){ return Entry.Key==Query.Previous; });
        if (Repeat!=INDEX_NONE)
        {
            Total-=Pool[Repeat].Value;
            Pool.RemoveAt(Repeat);
        }
    }
    if (Pool.IsEmpty()) return NAME_None;
    int32 Roll=Random.RandRange(0,Total-1);
    for (const auto& Entry : Pool)
    {
        if (Roll<Entry.Value) return Entry.Key;
        Roll-=Entry.Value;
    }
    return Pool.Last().Key;
}
