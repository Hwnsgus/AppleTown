#include "Town/Museum/TownMuseumSubsystem.h"
#include "Core/Character/TownCharacterBase.h"
#include "Core/Inventory/TownInventoryComponent.h"
#include "Town/Museum/TownExhibit.h"
#include "Engine/Level.h"

const FName UTownMuseumSubsystem::Hall(TEXT("Museum"));

TArray<FName> UTownMuseumSubsystem::Wanted(FName Section)
{
    TArray<FName> Items;
    for (const auto& Spec : TownItems::Catalog())
        if (Spec.bCollectible && (Section.IsNone() || SectionOf(Spec.Id)==Section)) Items.Add(Spec.Id);
    return Items;
}

TConstArrayView<FName> UTownMuseumSubsystem::Sections()
{
    // In the order of the rooms: left, right, back and the hall itself.
    static const FName All[]={TEXT("Fruit"),TEXT("Fish"),TEXT("Fossil"),TEXT("Material"),TEXT("Season"),TEXT("Insect")};
    return MakeArrayView(All);
}

FName UTownMuseumSubsystem::SectionOf(FName Item)
{
    FString Kind;
    return Item.ToString().Split(TEXT("."),&Kind,nullptr) ? FName(*Kind) : NAME_None;
}

FText UTownMuseumSubsystem::SectionName(FName Section)
{
    if (Section==TEXT("Fruit")) return NSLOCTEXT("TownMuseum","Fruit","과일");
    if (Section==TEXT("Fish")) return NSLOCTEXT("TownMuseum","Fish","물고기");
    if (Section==TEXT("Fossil")) return NSLOCTEXT("TownMuseum","Fossil","화석");
    if (Section==TEXT("Season")) return NSLOCTEXT("TownMuseum","Season","계절");
    if (Section==TEXT("Insect")) return NSLOCTEXT("TownMuseum","Insect","갑충");
    return NSLOCTEXT("TownMuseum","Nature","자연 재료");
}

int32 UTownMuseumSubsystem::Count(FName Section) const
{
    int32 Found=0;
    for (const FName Item : Donated) Found+=SectionOf(Item)==Section;
    return Found;
}

bool UTownMuseumSubsystem::IsComplete(FName Section) const
{
    const int32 All=Wanted(Section).Num();
    return All>0 && Count(Section)==All;
}

bool UTownMuseumSubsystem::IsOpen(const ATownExhibit& Stand) const
{
    return Stand.Section.IsNone() ? Has(Stand.Item) : IsComplete(Stand.Section);
}

ETownDonation UTownMuseumSubsystem::Check(const ATownCharacterBase* User,FName Item) const
{
    using E=ETownDonation;
    const auto* Spec=TownItems::Find(Item);
    if (!Spec || !Spec->bCollectible) return E::NotCollectible;
    if (Has(Item)) return E::Already;
    return IsValid(User) && User->IsPlayerControlled() && !User->IsVisitor() && User->Inventory->Count(Item)>0 ? E::Ok : E::Missing;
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
    // Assign only vacant plinths in the streamed instance. Never change a hand-edited level.
    if (Stand->Item.IsNone() && Stand->Section.IsNone() && !Stand->Display)
    {
        const auto Room=Stand->GetLevel()->GetOutermost()->GetName();
        const bool bOrchard=Room.Contains(TEXT("L_MuseumFruit"));
        if (bOrchard || Room.Contains(TEXT("L_MuseumFossil")))
        {
            TArray<ATownExhibit*> Empty;
            for (AActor* Actor : Stand->GetLevel()->Actors)
                if (auto* Slot=Cast<ATownExhibit>(Actor); Slot && Slot->Item.IsNone() && Slot->Section.IsNone() && !Slot->Display)
                    Empty.Add(Slot);
            Empty.Sort([](const ATownExhibit& A,const ATownExhibit& B)
            {
                const auto L=A.GetActorLocation(),R=B.GetActorLocation();
                return L.X!=R.X ? L.X>R.X : L.Y<R.Y;
            });
            auto Items=Wanted(bOrchard ? TEXT("Season") : TEXT("Insect"));
            if (bOrchard) Items.Add(TownItems::FlowerBeetle);
            else Items.Remove(TownItems::FlowerBeetle);
            for (int32 I=0;I<Empty.Num() && I<Items.Num();++I) Empty[I]->Item=Items[I];
        }
    }
    Stands.Add(Stand);
    Stand->Show(IsOpen(*Stand));
}

void UTownMuseumSubsystem::Leave(ATownExhibit* Stand)
{
    Stands.Remove(Stand);
}

void UTownMuseumSubsystem::Arrange()
{
    for (const auto& Weak : Stands)
        if (auto* Stand=Weak.Get()) Stand->Show(IsOpen(*Stand));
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
