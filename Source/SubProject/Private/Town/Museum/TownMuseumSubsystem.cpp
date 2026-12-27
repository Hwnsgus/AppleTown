#include "Town/Museum/TownMuseumSubsystem.h"
#include "Core/Character/TownCharacterBase.h"
#include "Core/Inventory/TownInventoryComponent.h"
#include "Town/Museum/TownExhibit.h"

const FName UTownMuseumSubsystem::Hall(TEXT("Museum"));

TArray<FName> UTownMuseumSubsystem::Wanted()
{
    TArray<FName> Items;
    for (const auto& Spec : TownItems::Catalog()) if (Spec.bCollectible) Items.Add(Spec.Id);
    return Items;
}

ETownDonation UTownMuseumSubsystem::Check(const ATownCharacterBase* User,FName Item) const
{
    using E=ETownDonation;
    const auto* Spec=TownItems::Find(Item);
    if (!Spec || !Spec->bCollectible) return E::NotCollectible;
    if (Has(Item)) return E::Already;
    return IsValid(User) && User->Inventory->Count(Item)>0 ? E::Ok : E::Missing;
}

ETownDonation UTownMuseumSubsystem::Donate(ATownCharacterBase* User,FName Item)
{
    const auto Result=Check(User,Item);
    if (Result!=ETownDonation::Ok) return Result;
    // Recorded first. The bag announces its change, which may write a save.
    Donated.Add(Item);
    verify(User->Inventory->RemoveAt(User->Inventory->FindSlot(Item)));
    Arrange();
    OnChanged.Broadcast();
    return ETownDonation::Ok;
}

void UTownMuseumSubsystem::Join(ATownExhibit* Stand)
{
    Stands.Add(Stand);
    Stand->Show(Has(Stand->Item));
}

void UTownMuseumSubsystem::Leave(ATownExhibit* Stand)
{
    Stands.Remove(Stand);
}

void UTownMuseumSubsystem::Arrange()
{
    for (const auto& Weak : Stands)
        if (auto* Stand=Weak.Get()) Stand->Show(Has(Stand->Item));
}

bool UTownMuseumSubsystem::IsValidSnapshot(const TArray<FName>& Saved)
{
    TSet<FName> Seen;
    for (const FName Item : Saved)
    {
        const auto* Spec=TownItems::Find(Item);
        if (!Spec || !Spec->bCollectible || Seen.Contains(Item)) return false;
        Seen.Add(Item);
    }
    return true;
}

bool UTownMuseumSubsystem::Restore(const TArray<FName>& Saved)
{
    if (!IsValidSnapshot(Saved)) return false;
    Donated=TSet<FName>(Saved);
    Arrange();
    return true;
}
