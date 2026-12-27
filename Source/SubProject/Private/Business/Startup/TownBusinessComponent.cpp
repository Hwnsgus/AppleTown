#include "Business/Startup/TownBusinessComponent.h"
#include "Business/Startup/TownTrades.h"

FString UTownBusinessComponent::CleanName(const FString& Name)
{
    FString Clean;
    for (const TCHAR C : Name) if (C>=TEXT(' ') && C!=0x7f) Clean.AppendChar(C);
    Clean.TrimStartAndEndInline();
    return Clean.Left(NameLimit).TrimEnd();
}

bool UTownBusinessComponent::Found(FName Trade,const FString& Name)
{
    const auto* Kind=TownTrades::Find(Trade);
    const FString Clean=CleanName(Name);
    if (!Kind || Clean.IsEmpty()) return false;
    if (Plan.Trade!=Trade)
    {
        Plan.Trade=Trade;
        Plan.Menu.Reset();
        for (const auto& Good : Kind->Goods) Plan.Menu.Add(Good.Id);
    }
    Plan.Name=Clean;
    OnChanged.Broadcast();
    return true;
}

bool UTownBusinessComponent::Toggle(FName Good)
{
    if (!TownTrades::FindGood(Plan.Trade,Good)) return false;
    if (Plan.Menu.Contains(Good))
    {
        if (Plan.Menu.Num()<=1) return false;
        Plan.Menu.Remove(Good);
    }
    else Plan.Menu.Add(Good);
    OnChanged.Broadcast();
    return true;
}

bool UTownBusinessComponent::IsValidSnapshot(const FTownBusinessPlan& Saved)
{
    if (Saved.Trade.IsNone()) return Saved.Name.IsEmpty() && Saved.Menu.IsEmpty();
    if (!TownTrades::Find(Saved.Trade) || Saved.Name.IsEmpty() || CleanName(Saved.Name)!=Saved.Name || Saved.Menu.IsEmpty()) return false;
    TSet<FName> Seen;
    for (const FName Good : Saved.Menu)
    {
        if (!TownTrades::FindGood(Saved.Trade,Good) || Seen.Contains(Good)) return false;
        Seen.Add(Good);
    }
    return true;
}

bool UTownBusinessComponent::Restore(const FTownBusinessPlan& Saved)
{
    if (!IsValidSnapshot(Saved)) return false;
    Plan=Saved;
    return true;
}
