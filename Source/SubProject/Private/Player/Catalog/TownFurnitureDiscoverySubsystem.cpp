#include "Player/Catalog/TownFurnitureDiscoverySubsystem.h"
#include "Core/Character/TownCharacterBase.h"
#include "Core/Inventory/TownInventoryComponent.h"
#include "Player/Catalog/TownFurnitureBookComponent.h"

void UTownFurnitureDiscoverySubsystem::Register(ATownCharacterBase* Player)
{
    if (!IsValid(Player) || Player->GetWorld()!=GetWorld()) return;
    auto* Book=Player->FindComponentByClass<UTownFurnitureBookComponent>();
    if (!Book) return;
    Unregister(Player);
    Player->Inventory->OnReceived.AddUObject(this,&ThisClass::Received,MakeWeakObjectPtr(Book));
    for (const auto& Stack : Player->Inventory->Snapshot())
        if (!Stack.IsEmpty()) Book->Discover(Stack.Item);
}

void UTownFurnitureDiscoverySubsystem::Unregister(ATownCharacterBase* Player)
{
    if (Player && Player->Inventory) Player->Inventory->OnReceived.RemoveAll(this);
}

void UTownFurnitureDiscoverySubsystem::Received(FName Item,TWeakObjectPtr<UTownFurnitureBookComponent> Book)
{
    if (Book.IsValid()) Book->Discover(Item);
}
