#include "Town/Housing/TownStorageSubsystem.h"
#include "Core/Character/TownCharacterBase.h"
#include "Core/Inventory/TownInventoryComponent.h"
#include "Core/Inventory/TownStorageComponent.h"
#include "Engine/World.h"
#include "Town/Housing/TownRoomSubsystem.h"

const FName UTownStorageSubsystem::Home(TEXT("Player"));

bool UTownStorageSubsystem::IsHome() const
{
    const auto* Rooms=GetWorld()->GetSubsystem<UTownRoomSubsystem>();
    return Rooms && !Rooms->IsChangingRooms() && Rooms->CurrentAddress()==Home;
}

ETownStoreResult UTownStorageSubsystem::Store(ATownCharacterBase* User,int32 Slot,int32 Quantity)
{
    using E=ETownStoreResult;
    auto* Storage=IsValid(User) ? User->FindComponentByClass<UTownStorageComponent>() : nullptr;
    if (!Storage) return E::Missing;
    if (!IsHome() || User->IsVisitor()) return E::NotHome;
    const auto Stack=User->Inventory->GetSlot(Slot);
    if (Stack.IsEmpty() || Quantity<=0 || Quantity>Stack.Quantity) return E::Missing;
    if (!UTownStorageComponent::Accepts(Stack.Item)) return E::Refused;
    if (!Storage->TryAdd(Stack.Item,Quantity)) return E::StorageFull;
    verify(User->Inventory->RemoveAt(Slot,Quantity));
    return E::Ok;
}

ETownStoreResult UTownStorageSubsystem::Fetch(ATownCharacterBase* User,FName Item,int32 Quantity)
{
    using E=ETownStoreResult;
    auto* Storage=IsValid(User) ? User->FindComponentByClass<UTownStorageComponent>() : nullptr;
    if (!Storage) return E::Missing;
    if (!IsHome() || User->IsVisitor()) return E::NotHome;
    if (Quantity<=0 || Storage->Count(Item)<Quantity) return E::Missing;
    if (!User->Inventory->TryAdd(Item,Quantity)) return E::BagFull;
    verify(Storage->TryRemove(Item,Quantity));
    return E::Ok;
}

int32 UTownStorageSubsystem::StoreFurniture(ATownCharacterBase* User)
{
    int32 Moved=0;
    if (!IsValid(User)) return Moved;
    for (int32 I=0;I<UTownInventoryComponent::Capacity;++I)
    {
        const auto Stack=User->Inventory->GetSlot(I);
        const auto* Spec=TownItems::Find(Stack.Item);
        if (Spec && Spec->IsFurniture() && Store(User,I,Stack.Quantity)==ETownStoreResult::Ok) Moved+=Stack.Quantity;
    }
    return Moved;
}

FText UTownStorageSubsystem::Explain(ETownStoreResult Result)
{
    switch (Result)
    {
    case ETownStoreResult::NotHome: return NSLOCTEXT("TownStorage","NotHome","우리 집에서만 넣고 꺼낼 수 있어요.");
    case ETownStoreResult::Refused: return NSLOCTEXT("TownStorage","Refused","낚싯대는 늘 가지고 다녀요.");
    case ETownStoreResult::BagFull: return NSLOCTEXT("TownStorage","BagFull","가방에 빈칸이 모자라요.");
    case ETownStoreResult::StorageFull: return NSLOCTEXT("TownStorage","StorageFull","창고가 꽉 찼어요.");
    case ETownStoreResult::Missing: return NSLOCTEXT("TownStorage","Missing","옮길 물건을 골라 주세요.");
    default: return FText::GetEmpty();
    }
}