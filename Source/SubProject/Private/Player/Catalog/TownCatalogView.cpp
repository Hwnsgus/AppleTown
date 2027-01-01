#include "Player/Catalog/TownCatalogView.h"
#include "Core/Audio/TownFeedback.h"
#include "Core/Character/TownCharacterBase.h"
#include "Core/Interaction/TownInteractionSubsystem.h"
#include "Core/Inventory/TownInventoryComponent.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "Player/Catalog/TownFurnitureBookComponent.h"
#include "Player/Decoration/TownDecorator.h"
#include "Player/Input/TownController.h"
#include "Player/Owning/TownOwnerDesk.h"
#include "Town/Decoration/TownDecorationSubsystem.h"
#include "Town/Museum/TownMuseumSubsystem.h"
#include "Town/Save/TownOrchardSave.h"
#include "Town/Shop/TownShopSubsystem.h"

bool UTownCatalogView::Open(ATownController* PC)
{
    if (IsOpen() || !IsValid(PC) || PC->GetLocalPlayer()!=GetLocalPlayer()) return false;
    auto* User=PC->GetPawn<ATownCharacterBase>();
    if (!User || !User->FindComponentByClass<UTownFurnitureBookComponent>() ||
        GetWorld()->GetSubsystem<UTownInteractionSubsystem>()->ActivePoint(User) ||
        GetLocalPlayer()->GetSubsystem<UTownOwnerDesk>()->Page()!=ETownDeskPage::Closed) return false;
    if (PC->IsDecorating())
    {
        PC->Decorator()->StopStroke();
        PC->Decorator()->HidePointer();
    }
    PC->bMovingStack=false;
    Reader=PC;
    Pick(Picked);
    GetWorld()->GetSubsystem<UTownFeedback>()->Play(TEXT("Bag"));
    return true;
}

void UTownCatalogView::Close()
{
    Reader.Reset();
    bConfirm=false;
    Until=0;
}

void UTownCatalogView::Deinitialize()
{
    Close();
    Super::Deinitialize();
}

TConstArrayView<FName> UTownCatalogView::Chapters()
{
    static const FName All[]={TEXT("Furniture"),TEXT("Fruit"),TEXT("Fish"),TEXT("Fossil"),TEXT("Material"),TEXT("Season"),TEXT("Insect")};
    return MakeArrayView(All);
}

FString UTownCatalogView::ChapterName(FName Id)
{
    if (Id==TEXT("Furniture")) return TEXT("가구");
    if (Id==TEXT("Material")) return TEXT("재료");
    return UTownMuseumSubsystem::SectionName(Id).ToString();
}

TArray<FName> UTownCatalogView::List() const
{
    return ShowsFurniture() ? TArray<FName>(TownItems::Furniture(Section)) : UTownFurnitureBookComponent::Finds(Chapter());
}

int32 UTownCatalogView::Pages() const
{
    return FMath::Max(1,FMath::DivideAndRoundUp(List().Num(),PageSize()));
}

FName UTownCatalogView::Selected() const
{
    const auto Items=List();
    return Items.IsValidIndex(Picked) ? Items[Picked] : NAME_None;
}

void UTownCatalogView::Pick(int32 Index)
{
    Picked=Index;
    Current=Index/PageSize();
    bConfirm=false;
    Until=0;
}

void UTownCatalogView::Next(int32 Direction)
{
    if (IsOpen() && Pages()>1) Pick(((Current+Pages()+FMath::Sign(Direction))%Pages())*PageSize());
}

void UTownCatalogView::Say(const FString& Text)
{
    Message=Text;
    Until=GetWorld()->GetTimeSeconds()+2.6;
}

FString UTownCatalogView::Notice() const
{
    return GetWorld()->GetTimeSeconds()<Until ? Message : FString();
}

bool UTownCatalogView::CanClaim(const ATownController* PC) const
{
    return IsValid(PC) && PC->GetLocalPlayer()==GetLocalPlayer() &&
        GetWorld()->GetSubsystem<UTownDecorationSubsystem>()->IsAvailable() &&
        GetWorld()->GetSubsystem<UTownOrchardSaveSubsystem>()->PendingGifts()>0;
}

void UTownCatalogView::Claim(ATownController* PC)
{
    if (!CanClaim(PC) || (!IsOpen() && !PC->bBagOpen && !PC->IsOnPhone() && !PC->IsDecorating())) return;
    auto* User=PC->GetPawn<ATownCharacterBase>();
    if (!User || GetWorld()->GetSubsystem<UTownInteractionSubsystem>()->ActivePoint(User)) return;
    auto* Saves=GetWorld()->GetSubsystem<UTownOrchardSaveSubsystem>();
    const int32 Before=Saves->PendingGifts();
    Saves->OfferFurniture(User);
    const int32 Added=Before-Saves->PendingGifts();
    bConfirm=false;
    GetWorld()->GetSubsystem<UTownFeedback>()->Play(Added>0 ? TEXT("Sort") : TEXT("Full"));
    Say(Added>0 ? FString::Printf(TEXT("이사 선물 %d종을 받았어요!"),Added) : TEXT("가방에 빈칸을 만들어 주세요."));
}

void UTownCatalogView::Click(FName Button)
{
    auto* PC=Reader.Get();
    if (!PC) return;
    if (Button==TEXT("CatalogClose")) { Close(); return; }
    if (Button==TEXT("CatalogGifts")) { Claim(PC); return; }
    if (Button==TEXT("CatalogNext")) { Next(1); return; }
    if (Button==TEXT("CatalogPrev")) { Next(-1); return; }
    const int32 Index=Button.GetNumber()-1;
    const auto Is=[&](const TCHAR* Name){ return Button.GetComparisonIndex()==FName(Name).GetComparisonIndex(); };
    if (Is(TEXT("CatalogChapter")) && Chapters().IsValidIndex(Index))
    {
        Leaf=Index;
        Pick(0);
        return;
    }
    if (Is(TEXT("CatalogFind")))
    {
        const auto Finds=UTownFurnitureBookComponent::Finds();
        const int32 Local=!ShowsFurniture() && Finds.IsValidIndex(Index) ? List().Find(Finds[Index]) : INDEX_NONE;
        if (Local!=INDEX_NONE && Local/PageSize()==Current) Pick(Local);
        return;
    }
    // Everything below belongs to the furniture chapter.
    if (!ShowsFurniture()) return;
    if (Is(TEXT("CatalogGroup")) && Index>=0 && Index<int32(ETownFurnitureGroup::Count))
    {
        Section=ETownFurnitureGroup(Index);
        Pick(0);
        return;
    }
    // Hit boxes carry the stable global number, so a click from the previous page cannot act on a new item.
    const auto All=TownItems::Furniture();
    if (Is(TEXT("CatalogCard")) && All.IsValidIndex(Index))
    {
        const int32 Local=TownItems::Furniture(Section).Find(All[Index]);
        if (Local!=INDEX_NONE && Local/PerPage==Current) Pick(Local);
        return;
    }
    if (Button==TEXT("CatalogCancel")) { bConfirm=false; return; }
    auto* User=PC->GetPawn<ATownCharacterBase>();
    const auto* Book=User ? User->FindComponentByClass<UTownFurnitureBookComponent>() : nullptr;
    if (Is(TEXT("CatalogRecent")))
    {
        if (!Book || !All.IsValidIndex(Index) || Book->LatestDiscovery()!=All[Index]) return;
        const auto Group=TownItems::Find(All[Index])->Group;
        const int32 Local=TownItems::Furniture(Group).Find(All[Index]);
        if (Local==INDEX_NONE) return;
        Section=Group;
        Pick(Local);
        return;
    }
    const FName Id=Selected();
    if (!Book || !Book->Knows(Id) || !All.IsValidIndex(Index) || All[Index]!=Id) return;
    if (Is(TEXT("CatalogPlace")) && !bConfirm)
    {
        const int32 Slot=User->Inventory->FindSlot(Id);
        if (!GetWorld()->GetSubsystem<UTownDecorationSubsystem>()->Available(User,Id)) return;
        auto* Mode=PC->Decorator();
        // Indoors the last copies may lie in the storage, without a slot in the bag.
        if (Mode && (Mode->Active() ? Mode->UseFurniture(Id) : Mode->Begin(PC,Slot) && (Slot!=INDEX_NONE || Mode->UseFurniture(Id)))) Close();
        else Say(TEXT("지금은 배치할 수 없어요."));
        return;
    }
    auto* Shop=GetWorld()->GetSubsystem<UTownShopSubsystem>();
    if (Is(TEXT("CatalogOrder")) && !bConfirm)
    {
        bConfirm=Shop->CheckOrder(User,Id)==ETownTradeResult::Ok;
        Until=0;
    }
    else if (Is(TEXT("CatalogConfirm")) && bConfirm)
    {
        bConfirm=false;
        const auto Result=Shop->Order(User,Id);
        Say(Result==ETownTradeResult::Ok ? TEXT("가방에 한 개 담았어요.") : TEXT("가방과 잔액을 확인해 주세요."));
    }
}
